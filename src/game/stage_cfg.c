/* stage_cfg.c: STAGE.CFG parsing
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"
#include "vfs.h"   /* rebuild: file access through the VFS */

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_delims_space_lf_cr_tab[5] = " \n\r\t";  /* 0x00440334 char[5] */
static char *g_stage_cfg_token;  /* strtok result, stored only: stage_cfg_parse_slot 0x41334d, stage_cfg_parse_song, load_stage_cfg 0x4134e4 */
static char g_stage_cfg_line[256];  /* load_stage_cfg: the line buffer (fgets of 0xfa bytes, then strtok); no other reference */
static int g_song_mode_list_count;
/* used by other files too: declared in piu32.h */
int g_stage_slot_count;  /* 0x00edabb4 */

/* 0x00413340 */
void stage_cfg_parse_slot(void)
{
  int difficulty_icons;
  int slot;
  int song_number;
  
  g_stage_cfg_token = strtok(NULL,g_str_delims_space_lf_cr_tab);
  difficulty_icons = atoi(g_stage_cfg_token);
  slot = g_stage_slot_count;
  g_stage_slots[g_stage_slot_count].difficulty_icons = (signed char)difficulty_icons;
  if ((byte)difficulty_icons != 0) {
    g_stage_slots[slot].enabled = 1;
    g_stage_cfg_token = strtok(NULL,g_str_delims_space_lf_cr_tab);
    song_number = atoi(g_stage_cfg_token);
    g_stage_slots[g_stage_slot_count].song_number = (short)song_number;
    g_stage_slot_count = g_stage_slot_count + 1;
    return;
  }
  g_stage_slots[slot].enabled = 0;
  g_stage_slots[slot].song_number = 0;
  g_stage_slot_count = slot + 1;
  return;
}

/* 0x004133c0 */
void stage_cfg_parse_song(void)
{
  g_stage_cfg_token = strtok(NULL,g_stage_cfg_delimiters);
  g_song_table[g_song_count].number = atoi(g_stage_cfg_token);
  g_stage_cfg_token = strtok(NULL,g_stage_cfg_delimiters);
                    /* STAGE.CFG "T id:bpm:name" record: the bpm field is song metadata only. No
                       code reads SongEntry.bpm; gameplay timing uses each STX block's own BPM. 0.0
                       means a song with no fixed BPM, or one the developers did not fill in. */
  g_song_table[g_song_count].bpm = (float)atof(g_stage_cfg_token);
  g_stage_cfg_token = strtok(NULL,g_stage_cfg_delimiters);
  strncpy(g_song_table[g_song_count].name,g_stage_cfg_token,0x3c);
  g_song_count = g_song_count + 1;
  return;
}

/* 0x00413460 */
void stage_cfg_parse_mode(void)
{
  int list_count;
  
  list_count = g_song_mode_list_count;
  g_song_mode_lists[g_song_mode_list_count].first_slot = (short)g_stage_slot_count;
  if (list_count < 10) {
    g_song_mode_list_count = list_count + 1;
  }
  return;
}

/* 0x00413480 */
int load_stage_cfg(char *path)
{
  void *stream;
  char *line;
  int i;
  int last;

  g_song_count = 0;
  g_stage_slot_count = 0;
  g_song_mode_list_count = 0;
  stream = vfs_open(path,g_str_rt);
  if (stream == NULL) {
    return 0;
  }
  while (1) {
    line = vfs_gets(g_stage_cfg_line,0xfa,stream);
    if (line == NULL) {
      vfs_close(stream);
      i = 0;
      last = g_song_mode_list_count + -1;
      for (; i < last; i++) {
        g_song_mode_lists[i].slot_count =
             g_song_mode_lists[i + 1].first_slot - g_song_mode_lists[i].first_slot;
      }
      return 1;
    }
    g_stage_cfg_token = strtok(g_stage_cfg_line,g_str_delims_space_lf_cr_tab);
    if (g_stage_cfg_token == NULL) {
      continue;
    }
    if (strcmp(g_stage_cfg_token,"S") == 0) {
      stage_cfg_parse_slot();
    }
    else if (strcmp(g_stage_cfg_token,"T") == 0) {
      stage_cfg_parse_song();
    }
    else if (strcmp(g_stage_cfg_token,"MODE") == 0) {
      stage_cfg_parse_mode();
    }
  }
}

/* 0x00413580 */
int channel6_list_for_stage(void)
{
  switch(g_stage_number) {
  case 2:
  case 3:
    return 5;
  case 0:
  case 1:
    return 1;
  default:
    return 0;
  }
}
