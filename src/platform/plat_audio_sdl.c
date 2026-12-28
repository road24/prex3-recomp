/* plat_audio_sdl.c: audio for the platform layer (plat.h) on SDL2: a mixer
   for the sound effects (what the game used DirectSound buffers for) and an
   MP3 music stream decoded with dr_mp3 (what it used DirectShow for).

   Everything is converted to the device format once (sound effects at
   creation, music as it is decoded) and mixed in the audio callback with
   16-bit saturation. */
#include <string.h>

#include <SDL.h>

#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#include "dr_mp3.h"

#include "plat.h"

#define MAX_SOUNDS 64

typedef struct {
  Sint16 *frames;       /* device format: channels interleaved, device rate */
  Uint32 count;         /* frames */
  Uint32 pos;
  int playing;
  int loop;
  unsigned src_block;   /* bytes per frame of the original data */
  int src_rate;
} Sound;

static SDL_AudioDeviceID g_device;
static SDL_AudioSpec g_have;
static Sound g_sounds[MAX_SOUNDS + 1];   /* id 0 unused */

static struct {
  void *data;
  drmp3 mp3;
  int open;
  SDL_AudioStream *stream;   /* decoded MP3 -> device format */
  int playing;
  int decoder_done;
  int drained;               /* every frame was handed to the device (playing is 0) */
  Uint64 frames_out;         /* device frames handed to the device since the start */
  /* The position is a clock that tracks the song offset of the samples
     played. Each callback compares the clock with the song offset that starts
     to be heard then (the frames handed before it, heard one device buffer
     later): a small difference (callbacks come in bursts) is corrected over
     about half a second, so the arrows never jump; a large one (a stall, an
     underrun) re-anchors the clock at once. The clock never runs past the
     last frame handed to the device, so when the music stops being consumed
     the position stops too. Between callbacks it advances with the
     performance counter: deriving it from the callbacks alone made it stall
     and jump by up to 9 ms per frame (PIU_AUDIO_TRACE). */
  int clock_started;
  Uint64 clock_anchor;       /* performance counter when frame clock_frame is heard */
  double clock_frame;
  double clock_error_avg;    /* average error, frames */
  /* Completion is in game time: after the last frame was handed to the
     device, the clock keeps running until the game position (clock plus the
     offset) reaches the end of the song; only then is the music complete and
     the position stops there. With the calibrated negative offset the game
     is 117 ms behind the data handed over, which is the sound still in the
     output pipeline; reporting completion when the data ran out ended stages
     before their last notes (3 misses on autoplay). */
  double total;              /* song length in device frames, once drained */
  int ended;                 /* the game position reached total */
  int complete;              /* completion not yet taken (plat_music_take_complete) */
  double last_position;
  /* PIU_AUDIO_STALL_TEST=1: every 30 s of song the music is not consumed
     for 3 s (silence), to check that the position follows the song */
  int stall_test;
  Uint64 stall_next;         /* frames_out at which the next stall starts */
  int stall_left;            /* device frames of the stall still to go */
} g_music;

/* Guards the clock fields only (clock_*, total, ended, complete, last_position). The game reads
   the position from its 240 Hz timer thread; taking the audio device lock
   there blocked it whenever a callback was decoding MP3, which made the media
   tick arrive late and then catch up (seen with PIU_AUDIO_TRACE). */
static SDL_SpinLock g_clock_lock;
/* Audio offset (plat_music_set_offset_ms), default calibrated by playing
   (PIU_CALIBRATE) Beethoven Virus (505, 162 BPM) on the user's machine with a
   keyboard. It covers the audio output latency beyond the SDL buffer the
   clock already counts, plus input and display latency, so each platform
   needs its own value.
   - Windows build, measured under Wine (2026-10-07): no offset left the steps
     105 ms late (median), 11% perfect; at -117.2 ms three plays gave medians
     of 0, 0 and -6 ms and 94-95% perfect. Not yet measured on real Windows.
   - Native Linux (SDL to PulseAudio/PipeWire, 2026-10-07): -117.2 ms left the
     steps 25 ms early (median), 58% perfect; at -92.5 ms two plays gave
     medians of 0 and 0 ms and 85% and 92% perfect.
   - Nintendo Switch (console in handheld mode, controller buttons, 2026-10-07): three plays at
     0, -12.3 and -18.5 ms gave medians of -12.3, -6.2 and -6.2 ms (6.2 ms is
     one row-timer unit at 162 BPM) and 82%, 87% and 79% perfect; -12.3 ms had
     the most perfects, the fewest misses (4) and felt best to the user.
     Docked mode (TV latency) is not measured. */
#if defined(_WIN32)
#define PLAT_AUDIO_OFFSET_MS_DEFAULT (-117.2)
#elif defined(__SWITCH__)
#define PLAT_AUDIO_OFFSET_MS_DEFAULT (-12.3)
#else
#define PLAT_AUDIO_OFFSET_MS_DEFAULT (-92.5)
#endif
static double g_offset_ms = PLAT_AUDIO_OFFSET_MS_DEFAULT;

/* ---- mixing ---- */

static void mix_into(Sint32 *acc,const Sint16 *src,int samples)
{
  int i;

  for (i = 0; i < samples; i++) {
    acc[i] += src[i];
  }
}

static void music_fill(Sint32 *acc,int frames)
{
  int channels = g_have.channels;
  Sint16 decoded[1152 * 2 * 4];
  Sint16 out[4096];
  int want, got, n;
  drmp3_uint64 dec;

  if (!g_music.open || !g_music.playing) {
    return;
  }
  want = frames;
  while (want > 0) {
    n = want * channels;
    if (n > (int)SDL_arraysize(out)) n = (int)SDL_arraysize(out);
    while (!g_music.decoder_done &&
           SDL_AudioStreamAvailable(g_music.stream) < n * (int)sizeof(Sint16)) {
      dec = drmp3_read_pcm_frames_s16(&g_music.mp3,SDL_arraysize(decoded) / g_music.mp3.channels,
                                      decoded);
      if (dec == 0) {
        g_music.decoder_done = 1;
        SDL_AudioStreamFlush(g_music.stream);
        break;
      }
      SDL_AudioStreamPut(g_music.stream,decoded,(int)(dec * g_music.mp3.channels * sizeof(Sint16)));
    }
    got = SDL_AudioStreamGet(g_music.stream,out,n * (int)sizeof(Sint16));
    if (got <= 0) {
      if (g_music.decoder_done) {
        g_music.playing = 0;
        g_music.drained = 1;
      }
      return;
    }
    got /= (int)sizeof(Sint16);
    mix_into(acc,out,got);
    acc += got;
    want -= got / channels;
    g_music.frames_out += (Uint64)(got / channels);
  }
}

static double clock_frames_at(Uint64 counter)
{
  return g_music.clock_frame + (double)(Sint64)(counter - g_music.clock_anchor) * g_have.freq /
                               (double)SDL_GetPerformanceFrequency();
}

/* Mixes the music into acc and keeps the music clock on the song offset. */
static void music_mix(Sint32 *acc,int frames)
{
  /* the frames of this callback start to be heard one device buffer from now */
  Uint64 heard = SDL_GetPerformanceCounter() +
                 (Uint64)g_have.samples * SDL_GetPerformanceFrequency() / (Uint64)g_have.freq;
  Uint64 before = g_music.frames_out;
  int was_playing = g_music.open && g_music.playing;
  double error;

  if (was_playing && g_music.stall_test) {
    if (g_music.stall_left > 0) {
      g_music.stall_left -= frames;
      return;   /* stalled: silence, nothing consumed */
    }
    if (g_music.frames_out >= g_music.stall_next) {
      g_music.stall_next += (Uint64)g_have.freq * 30;
      g_music.stall_left = g_have.freq * 3 - frames;
      return;
    }
  }
  music_fill(acc,frames);
  if (!was_playing) {
    return;
  }
  SDL_AtomicLock(&g_clock_lock);
  if (!g_music.clock_started) {
    g_music.clock_started = 1;
    g_music.clock_anchor = heard;
    g_music.clock_frame = (double)before;
    g_music.clock_error_avg = 0;
  }
  else {
    error = (double)before - clock_frames_at(heard);
    if (error > 2.0 * g_have.samples || error < -2.0 * g_have.samples) {
      g_music.clock_anchor = heard;   /* a real discontinuity: follow the song at once */
      g_music.clock_frame = (double)before;
      g_music.clock_error_avg = 0;
    }
    else {
      double limit = g_have.freq * 0.00005;   /* 0.05 ms */
      double margin = g_have.freq * 0.001;    /* 1 ms */
      double step;

      g_music.clock_error_avg += (error - g_music.clock_error_avg) / 64.0;
      if (g_music.clock_error_avg > margin || g_music.clock_error_avg < -margin) {
        step = g_music.clock_error_avg > 0 ? limit : -limit;
        g_music.clock_frame += step;
        g_music.clock_error_avg -= step;
      }
    }
  }
  if (g_music.drained) {
    g_music.total = (double)g_music.frames_out;
  }
  SDL_AtomicUnlock(&g_clock_lock);
}

static void SDLCALL audio_callback(void *unused,Uint8 *stream,int len)
{
  Sint32 acc[8192];
  Sint16 *out = (Sint16 *)stream;
  int channels = g_have.channels;
  int frames = len / (int)(sizeof(Sint16) * channels);
  int i, id, n;
  Sound *s;

  (void)unused;
  if (frames * channels > (int)SDL_arraysize(acc)) {
    frames = (int)SDL_arraysize(acc) / channels;
  }
  memset(acc,0,sizeof(Sint32) * (size_t)(frames * channels));
  music_mix(acc,frames);
  for (id = 1; id <= MAX_SOUNDS; id++) {
    s = &g_sounds[id];
    if (s->frames == NULL || !s->playing) {
      continue;
    }
    i = 0;
    while (i < frames) {
      if (s->pos >= s->count) {
        if (!s->loop) {
          s->playing = 0;
          break;
        }
        s->pos = 0;
      }
      n = frames - i;
      if ((Uint32)n > s->count - s->pos) n = (int)(s->count - s->pos);
      mix_into(acc + i * channels,s->frames + (size_t)s->pos * channels,n * channels);
      s->pos += (Uint32)n;
      i += n;
    }
  }
  for (i = 0; i < frames * channels; i++) {
    out[i] = (Sint16)(acc[i] > 32767 ? 32767 : acc[i] < -32768 ? -32768 : acc[i]);
  }
  if (frames * channels * (int)sizeof(Sint16) < len) {
    memset(stream + frames * channels * sizeof(Sint16),0,
           (size_t)len - (size_t)frames * channels * sizeof(Sint16));
  }
}

/* ---- device ---- */

int plat_audio_init(void)
{
  SDL_AudioSpec want;

  if (g_device != 0) {
    return 1;
  }
  if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
    return 0;
  }
  SDL_zero(want);
  want.freq = 44100;
  want.format = AUDIO_S16SYS;
  want.channels = 2;
  want.samples = 1024;
  want.callback = audio_callback;
  g_device = SDL_OpenAudioDevice(NULL,0,&want,&g_have,0);
  if (g_device == 0) {
    return 0;
  }
  SDL_PauseAudioDevice(g_device,0);
  return 1;
}

static void music_close_locked(void)
{
  if (g_music.open) {
    drmp3_uninit(&g_music.mp3);
  }
  if (g_music.stream != NULL) {
    SDL_FreeAudioStream(g_music.stream);
  }
  SDL_free(g_music.data);
  memset(&g_music,0,sizeof(g_music));
}

void plat_audio_shutdown(void)
{
  int id;

  if (g_device == 0) {
    return;
  }
  SDL_CloseAudioDevice(g_device);
  g_device = 0;
  music_close_locked();
  for (id = 1; id <= MAX_SOUNDS; id++) {
    SDL_free(g_sounds[id].frames);
    memset(&g_sounds[id],0,sizeof(Sound));
  }
  SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

/* ---- sound effects ---- */

int plat_sound_create(int format_tag,int channels,int rate,int bits,const void *data,unsigned bytes)
{
  SDL_AudioStream *conv;
  Sound *s = NULL;
  int id, avail;

  if (g_device == 0 || format_tag != 1 || (bits != 8 && bits != 16) || channels < 1 || rate <= 0) {
    return 0;
  }
  for (id = 1; id <= MAX_SOUNDS; id++) {
    if (g_sounds[id].frames == NULL) {
      s = &g_sounds[id];
      break;
    }
  }
  if (s == NULL) {
    return 0;
  }
  conv = SDL_NewAudioStream(bits == 8 ? AUDIO_U8 : AUDIO_S16LSB,(Uint8)channels,rate,
                            AUDIO_S16SYS,g_have.channels,g_have.freq);
  if (conv == NULL) {
    return 0;
  }
  SDL_AudioStreamPut(conv,data,(int)bytes);
  SDL_AudioStreamFlush(conv);
  avail = SDL_AudioStreamAvailable(conv);
  SDL_LockAudioDevice(g_device);
  s->frames = SDL_malloc(avail > 0 ? (size_t)avail : 1);
  s->count = s->frames != NULL ? (Uint32)SDL_AudioStreamGet(conv,s->frames,avail) /
                                   (Uint32)(sizeof(Sint16) * g_have.channels) : 0;
  s->pos = 0;
  s->playing = 0;
  s->loop = 0;
  s->src_block = (unsigned)(channels * bits / 8);
  s->src_rate = rate;
  SDL_UnlockAudioDevice(g_device);
  SDL_FreeAudioStream(conv);
  return s->frames != NULL ? id : 0;
}

static Sound *sound(int id)
{
  return (id >= 1 && id <= MAX_SOUNDS && g_sounds[id].frames != NULL) ? &g_sounds[id] : NULL;
}

void plat_sound_destroy(int id)
{
  Sound *s = sound(id);

  if (s != NULL) {
    SDL_LockAudioDevice(g_device);
    SDL_free(s->frames);
    memset(s,0,sizeof(Sound));
    SDL_UnlockAudioDevice(g_device);
  }
}

void plat_sound_play(int id,int loop)
{
  Sound *s = sound(id);

  if (s != NULL) {
    SDL_LockAudioDevice(g_device);
    s->loop = loop;
    s->playing = 1;
    SDL_UnlockAudioDevice(g_device);
  }
}

void plat_sound_stop(int id)
{
  Sound *s = sound(id);

  if (s != NULL) {
    SDL_LockAudioDevice(g_device);
    s->playing = 0;
    SDL_UnlockAudioDevice(g_device);
  }
}

void plat_sound_set_position(int id,unsigned byte_offset)
{
  Sound *s = sound(id);
  Uint64 frame;

  if (s != NULL) {
    frame = (Uint64)(byte_offset / s->src_block) * (Uint64)g_have.freq / (Uint64)s->src_rate;
    SDL_LockAudioDevice(g_device);
    s->pos = frame < s->count ? (Uint32)frame : s->count;
    SDL_UnlockAudioDevice(g_device);
  }
}

/* ---- music ---- */

int plat_music_open(const void *mp3,unsigned bytes)
{
  int ok;

  if (g_device == 0) {
    return 0;
  }
  SDL_LockAudioDevice(g_device);
  music_close_locked();
  g_music.data = SDL_malloc(bytes > 0 ? bytes : 1);
  ok = g_music.data != NULL;
  if (ok) {
    memcpy(g_music.data,mp3,bytes);
    ok = drmp3_init_memory(&g_music.mp3,g_music.data,bytes,NULL);
  }
  if (ok) {
    g_music.open = 1;
    g_music.stall_test = plat_getenv("PIU_AUDIO_STALL_TEST") != NULL &&
                         SDL_atoi(plat_getenv("PIU_AUDIO_STALL_TEST")) != 0;
    g_music.stall_next = (Uint64)g_have.freq * 30;
    g_music.stream = SDL_NewAudioStream(AUDIO_S16SYS,(Uint8)g_music.mp3.channels,
                                        (int)g_music.mp3.sampleRate,AUDIO_S16SYS,
                                        g_have.channels,g_have.freq);
    ok = g_music.stream != NULL;
  }
  if (!ok) {
    music_close_locked();
  }
  SDL_UnlockAudioDevice(g_device);
  return ok;
}

void plat_music_play(void)
{
  if (g_device != 0 && g_music.open) {
    SDL_LockAudioDevice(g_device);
    g_music.playing = 1;
    SDL_UnlockAudioDevice(g_device);
  }
}

void plat_music_stop(void)
{
  if (g_device != 0 && g_music.open) {
    SDL_LockAudioDevice(g_device);
    g_music.playing = 0;
    drmp3_seek_to_pcm_frame(&g_music.mp3,0);
    SDL_AudioStreamClear(g_music.stream);
    g_music.decoder_done = 0;
    g_music.drained = 0;
    g_music.frames_out = 0;
    g_music.stall_next = (Uint64)g_have.freq * 30;
    g_music.stall_left = 0;
    SDL_AtomicLock(&g_clock_lock);
    g_music.clock_started = 0;
    g_music.total = 0;
    g_music.ended = 0;
    g_music.complete = 0;
    g_music.last_position = 0.0;
    SDL_AtomicUnlock(&g_clock_lock);
    SDL_UnlockAudioDevice(g_device);
  }
}

/* The game position in frames: the clock plus the offset, never past the end
   of the song. Marks the music complete when it reaches the end after the
   data ran out. Called with g_clock_lock held. */
static double music_game_frames_locked(void)
{
  double frames;

  if (!g_music.clock_started) {
    return 0;   /* playing, but nothing heard yet */
  }
  if (g_music.ended) {
    return g_music.total;
  }
  frames = clock_frames_at(SDL_GetPerformanceCounter());
  if (!g_music.drained) {
    /* nothing beyond what was handed to the device, with one buffer of slack:
       callbacks come late at times, and a clamp right at frames_out held the
       clock for a moment every time (the media tick then lagged a tick) */
    if (frames > (double)(g_music.frames_out + g_have.samples)) {
      frames = (double)(g_music.frames_out + g_have.samples);
    }
  }
  frames += g_offset_ms * g_have.freq / 1000.0;
  if (g_music.drained && g_music.total > 0 && frames >= g_music.total) {
    frames = g_music.total;
    g_music.ended = 1;
    g_music.complete = 1;
  }
  return frames > 0 ? frames : 0;
}

double plat_music_position(void)
{
  double seconds;

  if (g_device == 0 || !g_music.open) {
    return 0.0;
  }
  SDL_AtomicLock(&g_clock_lock);
  seconds = music_game_frames_locked() / g_have.freq;
  if (seconds < g_music.last_position) {
    seconds = g_music.last_position;   /* never backwards (the correction is slow anyway) */
  }
  g_music.last_position = seconds;
  SDL_AtomicUnlock(&g_clock_lock);
  return seconds;
}

int plat_music_take_complete(void)
{
  int complete;

  if (g_device == 0 || !g_music.open) {
    return 0;
  }
  SDL_AtomicLock(&g_clock_lock);
  music_game_frames_locked();
  complete = g_music.complete;
  g_music.complete = 0;
  SDL_AtomicUnlock(&g_clock_lock);
  return complete;
}

void plat_music_set_offset_ms(double ms)
{
  SDL_AtomicLock(&g_clock_lock);
  g_offset_ms = ms;
  SDL_AtomicUnlock(&g_clock_lock);
}

double plat_music_offset_ms(void)
{
  return g_offset_ms;
}
