/* music.c: music playback
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* 0x0041d330 */
int __cdecl create_media_player(void)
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
int __cdecl open_music_via_temp_file(char *path)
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
int __cdecl open_music_via_temp_file(char *path)
{
  uint count;

  g_music_sync_tick = 0;
  count = decode_file(path,g_scratch_buffer);
  media_open_memory(g_media_player,g_scratch_buffer,count);
  return 1;
}
#endif

/* 0x0041d440 */
int __cdecl music_play(void)
{
  (g_media_player)->media_run();
  return 1;
}

/* 0x0041d460 */
int __cdecl music_stop(void)
{
  (g_media_player)->media_stop_and_rewind();
  return 1;
}

/* 0x0041d480 */
int __cdecl sync_media_tick_from_position(void)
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
int __cdecl open_audio_aud(int number)
{
  sprintf(g_audio_aud_path,g_str_AUDIO__03d_AUD,number);
  open_music_via_temp_file(g_audio_aud_path);
  return 1;
}

/* 0x0041d510 */
int __cdecl open_audio_d_aud(int number)
{
  sprintf(g_audio_d_aud_path,g_str_AUDIO_D_03d_AUD,number);
  open_music_via_temp_file(g_audio_d_aud_path);
  return 1;
}

/* 0x0041d540 */
int __cdecl music_poll_complete(void)
{
  int complete;
  
  complete = (g_media_player)->media_poll_complete_event();
  return (complete != 0) + 1;
}
