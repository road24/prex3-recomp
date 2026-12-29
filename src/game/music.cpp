/* music.c: music playback
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_c__pmusic_l[12] = "c:\\pmusic.l";  /* 0x0044242c string */
static char g_str_c__pmusic_k[12] = "c:\\pmusic.k";  /* 0x00442438 string */
static char g_str_AUDIO_D_03d_AUD[16] = "AUDIO\\D%03d.AUD";  /* 0x00442444 string */
static int g_music_sync_tick;  /* open_music_via_temp_file stores 0 (0x41d39a); sync_media_tick_from_position stores position * 240 - 13 (or 0) and passes the same value to set_media_tick (0x41d4af, 0x41d4c5); never loaded back */
static char g_audio_aud_path[32];  /* open_audio_aud (0x41d4e0): sprintf("AUDIO\%03d.AUD") target; no other reference */
static char g_audio_d_aud_path[36];  /* open_audio_d_aud (0x41d510): sprintf("AUDIO\D%03d.AUD") target; no other reference */
/* used by other files too: declared in piu32.h */
MediaPlayer *g_media_player;  /* 0x012ff800 */

/* 0x0041d330 */
int create_media_player(void)
{
  g_media_player = new MediaPlayer;
  return 1;
}

/* 0x0041d390 */
/* rebuild: the decoded MP3 goes to the player from memory. The original
   deleted c:\pmusic.k and c:\pmusic.l, wrote the decoded data to c:\pmusic.k
   (or c:\pmusic.l when the first could not be opened) and opened that file
   with media_open_file. */
void media_open_memory(MediaPlayer *self_,const void *data,uint size);

#ifdef PIU_ORIGINAL
int open_music_via_temp_file(char *path)
{
  uint count;
  FILE *stream;
  int fallback_used;
  
  fallback_used = 0;
  g_music_sync_tick = 0;
  unlink(g_str_c__pmusic_k);   /* the original calls unlink (0x0043675a) by its old name: see tools/link/README.md, "Library order" */
  unlink(g_str_c__pmusic_l);
  count = decode_file(path,g_scratch_buffer);
  stream = fopen(g_str_c__pmusic_k,g_str_wb);
  if (stream == NULL) {
    stream = fopen(g_str_c__pmusic_l,g_str_wb);
    fallback_used = 1;
  }
  fwrite(g_scratch_buffer,1,count,stream);
  fclose(stream);
  if (fallback_used == 1) {
    g_media_player->media_open_file(g_str_c__pmusic_l);
    return 1;
  }
  g_media_player->media_open_file(g_str_c__pmusic_k);
  return 1;
}
#else
int open_music_via_temp_file(char *path)
{
  uint count;

  g_music_sync_tick = 0;
  count = decode_file(path,g_scratch_buffer);
  media_open_memory(g_media_player,g_scratch_buffer,count);
  return 1;
}
#endif

/* 0x0041d440 */
int music_play(void)
{
  (g_media_player)->media_run();
  return 1;
}

/* 0x0041d460 */
int music_stop(void)
{
  (g_media_player)->media_stop_and_rewind();
  return 1;
}

/* 0x0041d480 */
int sync_media_tick_from_position(void)
{
  int playing;
  uint tick;
  double position;
  
  playing = (g_media_player)->media_is_playing();
  if (playing == 1) {
    position = (g_media_player)->media_get_current_position();
    tick = (long)((float10)position * (float10)240.0);
    if (0xd < tick) {
      tick = tick - 0xd;
    }
    else {
      tick = 0;
    }
    g_music_sync_tick = tick;
    set_media_tick(g_music_sync_tick);
  }
  return 1;
}

/* 0x0041d4e0 */
int open_audio_aud(int number)
{
  sprintf(g_audio_aud_path,g_str_AUDIO__03d_AUD,number);
  open_music_via_temp_file(g_audio_aud_path);
  return 1;
}

/* 0x0041d510 */
int open_audio_d_aud(int number)
{
  sprintf(g_audio_d_aud_path,g_str_AUDIO_D_03d_AUD,number);
  open_music_via_temp_file(g_audio_d_aud_path);
  return 1;
}

/* 0x0041d540 */
int music_poll_complete(void)
{
  int complete;
  
  complete = (g_media_player)->media_poll_complete_event();
  return (complete != 0) + 1;
}
