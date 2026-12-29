/* setup.c: service (setup) menu and options
   Hand-maintained from here on: started from tools/group_modules.py output (2026-10-05). */
#include "piu32.h"
#include "game_tables.h"

/* ---- variables of this module (address in PIU32.EXE) ---- */
static char g_str_ABCDEFGHIJKLMNOPQRSTUVWXYZ012345[40] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";  /* 0x00440a30 string */
static char g_str_EXIT[5] = "EXIT";  /* 0x00440ab8 char[5] */
static char g_str_KR_EXIT[7] = "\xb3\xaa\xb0\xa1\xb1\xe2";  /* 0x00440ac0 char[7] */
static char g_str_highscore_name_smiley[5] = "^_^/";  /* 0x00440af0 char[5] */
static char g_str_KURA[5] = "KURA";  /* 0x00440af8 char[5] */
static char g_str_SMEP[5] = "SMEP";  /* 0x00440b00 char[5] */
static char g_str_MOON[5] = "MOON";  /* 0x00440b08 char[5] */
static char g_str_YAPP[5] = "YAPP";  /* 0x00440b10 char[5] */
static char g_str_KANN[5] = "KANN";  /* 0x00440b18 char[5] */
static char g_str_CATY[5] = "CATY";  /* 0x00440b20 char[5] */
static char g_str_PIAH[5] = "PIAH";  /* 0x00440b28 char[5] */
static char g_str_SS[5] = "SS  ";  /* 0x00440b30 char[5] */
static char g_str_RANG[5] = "RANG";  /* 0x00440b38 char[5] */
static char g_str_HWAO[5] = "HWAO";  /* 0x00440b40 char[5] */
static char g_str_HALO[5] = "HALO";  /* 0x00440b48 char[5] */
static char g_str_GUN[5] = "GUN ";  /* 0x00440b50 char[5] */
static char g_str_BAE[5] = "BAE ";  /* 0x00440b58 char[5] */
static char g_str_HOON[5] = "HOON";  /* 0x00440b60 char[5] */
static char g_str_SUN[5] = "SUN ";  /* 0x00440b68 char[5] */
static char g_str_NEXT[5] = "NEXT";  /* 0x00440b70 char[5] */
static char g_str_BOSS[5] = "BOSS";  /* 0x00440b78 char[5] */
static char g_str_MIRO[5] = "MIRO";  /* 0x00440b80 char[5] */
static char g_str_ANDA[5] = "ANDA";  /* 0x00440b88 char[5] */
static char g_str_Warning___EEPROM_chksum_err[28] = "Warning - EEPROM chksum err";  /* 0x00440b90 string */
static char g_str_Warning___ident_mismatch[25] = "Warning - ident mismatch";  /* 0x00440bac string */
static char g_str_sizeof_struct_option_____d[28] = "sizeof(struct option) = %d\n";  /* 0x00440bc8 string */
static char g_str_EXIT___SERVICE_BUTTON_00440be4[27] = "EXIT      - SERVICE BUTTON";  /* 0x00440be4 string */
static char g_str_MOVE_PAGE___TEST_BUTTON[27] = "MOVE PAGE - TEST    BUTTON";  /* 0x00440c00 string */
static char g_str_EXIT___SERVICE_BUTTON_00440c1c[24] = "EXIT   - SERVICE BUTTON";  /* 0x00440c1c string */
static char g_str_SELECT___SERVICE_BUTTON[24] = "SELECT - SERVICE BUTTON";  /* 0x00440c34 string */
static char g_str_MOVE___TEST_BUTTON[24] = "MOVE   - TEST    BUTTON";  /* 0x00440c4c string */
static char g_str_1999_2003_ANDAMIRO_CO___LTD_[29] = "1999-2003 ANDAMIRO CO., LTD.";  /* 0x00440c64 string */
static char g_str_PUMP_IT_UP__PREX_3____d_[25] = "PUMP IT UP (PREX 3 / %d)";  /* 0x00440c84 string */
static char g_str_Lock_OK____d_Err____d[22] = "Lock OK = %d Err = %d";  /* 0x00440ca0 string */
static char g_str_SETUP_MENU[11] = "SETUP MENU";  /* 0x00440cb8 string */
static char g_str_KR_SETUP_MENU[10] = "\xc8\xaf\xb0\xe6 \xbc\xb3\xc1\xa4";  /* 0x00440cc4 char[10] */
static char g_str_STATISTICS[11] = "STATISTICS";  /* 0x00440cd0 string */
static char g_str_KR_STATISTICS[10] = "\xb0\xee \xbc\xb1\xc8\xa3\xb5\xb5";  /* 0x00440cdc char[10] */
static char g_str_BOOKEEPING[11] = "BOOKEEPING";  /* 0x00440ce8 string */
static char g_str_KR_BOOKEEPING[10] = "\xbc\xf6\xc0\xd4 \xc5\xeb\xb0\xe8";  /* 0x00440cf4 char[10] */
static char g_str_SOUND_TEST[11] = "SOUND TEST";  /* 0x00440d00 string */
static char g_str_KR_SOUND_TEST[14] = "\xbb\xe7\xbf\xee\xb5\xe5 \xc5\xd7\xbd\xba\xc6\xae";  /* 0x00440d0c char[14] */
static char g_str_COIN_OPTION[12] = "COIN OPTION";  /* 0x00440d1c string */
static char g_str_KR_COIN_OPTION[10] = "\xc4\xda\xc0\xce \xbc\xb3\xc1\xa4";  /* 0x00440d28 char[10] */
static char g_str_GAME_OPTION[12] = "GAME OPTION";  /* 0x00440d34 string */
static char g_str_KR_GAME_OPTION[10] = "\xb0\xd4\xc0\xd3 \xbc\xb3\xc1\xa4";  /* 0x00440d40 char[10] */
static char g_str_SCREEN_TEST[12] = "SCREEN TEST";  /* 0x00440d4c string */
static char g_str_KR_SCREEN_TEST[14] = "\xbd\xba\xc5\xa9\xb8\xb0 \xc5\xd7\xbd\xba\xc6\xae";  /* 0x00440d58 char[14] */
static char g_str_EEPROM_TEST[12] = "EEPROM TEST";  /* 0x00440d68 string */
static char g_str_EEPROM[14] = "EEPROM \xc5\xd7\xbd\xba\xc6\xae";  /* 0x00440d74 char[14] */
static char g_str_I_O_TEST[9] = "I/O TEST";  /* 0x00440d84 string */
static char g_str_I_O[11] = "I/O \xc5\xd7\xbd\xba\xc6\xae";  /* 0x00440d90 char[11] */
static char g_str_5__COIN2____s[15] = "5. COIN2  : %s";  /* 0x00440d9c string */
static char g_str_4__COIN1____s[15] = "4. COIN1  : %s";  /* 0x00440dac string */
static char g_str_3__CLEAR_BUTTON____s[21] = "3. CLEAR BUTTON : %s";  /* 0x00440dbc string */
static char g_str_2__SERVICE_BUTTON____s[23] = "2. SERVICE BUTTON : %s";  /* 0x00440dd4 string */
static char g_str_ON[3] = "ON";  /* 0x00440dec char[3] */
static char g_str_1__TEST_BUTTON____s[20] = "1. TEST BUTTON : %s";  /* 0x00440df0 string */
static char g_str_OFF[4] = "OFF";  /* 0x00440e04 char[4] */
static char g_str_I_O_TEST_MENU[14] = "I/O TEST MENU";  /* 0x00440e08 string */
static char g_str_SUCCESS[8] = "SUCCESS";  /* 0x00440e18 string */
static char g_str_FAIL[5] = "FAIL";  /* 0x00440e20 char[5] */
static char g_str_RESULT____[11] = "RESULT ...";  /* 0x00440e28 string */
static char g_str_READ____[11] = "READ   ...";  /* 0x00440e34 string */
static char g_str_WRITE____[11] = "WRITE  ...";  /* 0x00440e40 string */
static char g_str_KR_SCREEN_TEST_COLOR_HINT[56] = "\xbb\xf6\xbb\xf3\xc0\xcc \xbf\xc3\xb9\xd9\xb8\xa3\xb0\xd4 \xb3\xaa\xbf\xc0\xb5\xb5\xb7\xcf \xc8\xad\xb8\xe9\xc0\xbb \xbc\xb3\xc1\xa4\xc7\xd8 \xc1\xd6\xbd\xc3\xb1\xe2 \xb9\xd9\xb6\xf8\xb4\xcf\xb4\xd9.";  /* 0x00440e4c char[56] */
static char g_str_KR_SCREEN_TEST_BORDER_HINT[65] = "\xc5\xd7\xb5\xce\xb8\xae\xc0\xc7 \xb1\xbd\xc0\xba \xbc\xb1\xc0\xbb \xb8\xf0\xb4\xcf\xc5\xcd\xc0\xc7 \xb0\xa1\xc0\xe5\xc0\xda\xb8\xae\xbf\xa1 \xb8\xc2\xc3\xdf\xbe\xee \xbc\xb3\xc1\xa4\xc7\xcf\xbf\xa9 \xc1\xd6\xbd\xca\xbd\xc3\xbf\xc0.";  /* 0x00440e88 char[65] */
static char g_str__d_STAGE[9] = "%d STAGE";  /* 0x00440ecc string */
static char g_str_EVENT[6] = "EVENT";  /* 0x00440ed8 string */
static char g_str_NORMAL[7] = "NORMAL";  /* 0x00440ee0 string */
static char g_str_KR_ON[5] = "\xc4\xd1\xc1\xfc";  /* 0x00440ee8 char[5] */
static char g_str_KR_OFF[5] = "\xb2\xa8\xc1\xfc";  /* 0x00440ef0 char[5] */
static char g_str_SPANISH[8] = "SPANISH";  /* 0x00440ef8 string */
static char g_str_KR_SPANISH[9] = "\xbd\xba\xc6\xe4\xc0\xce\xbe\xee";  /* 0x00440f00 char[9] */
static char g_str_PORTUGUESE[11] = "PORTUGUESE";  /* 0x00440f0c string */
static char g_str_KR_PORTUGUESE[11] = "\xc6\xf7\xb8\xa3\xc5\xf5\xb0\xa5\xbe\xee";  /* 0x00440f18 char[11] */
static char g_str_ENGLISH[8] = "ENGLISH";  /* 0x00440f24 string */
static char g_str_KR_ENGLISH[5] = "\xbf\xb5\xbe\xee";  /* 0x00440f2c char[5] */
static char g_str_KOREAN[7] = "KOREAN";  /* 0x00440f34 string */
static char g_str_KR_KOREAN[5] = "\xc7\xd1\xb1\xdb";  /* 0x00440f3c char[5] */
static char g_str_3__HARD[8] = "3. HARD";  /* 0x00440f44 string */
static char g_str_KR_3_HARD[10] = "3. \xbe\xee\xb7\xc1\xbf\xf2";  /* 0x00440f4c char[10] */
static char g_str_2__NORMAL[10] = "2. NORMAL";  /* 0x00440f58 string */
static char g_str_KR_2_NORMAL[8] = "2. \xba\xb8\xc5\xeb";  /* 0x00440f64 char[8] */
static char g_str_1__EASY[8] = "1. EASY";  /* 0x00440f6c string */
static char g_str_KR_1_EASY[8] = "1. \xbd\xac\xbf\xf2";  /* 0x00440f74 char[8] */
static char g_str_SAVE_AND_EXIT[14] = "SAVE AND EXIT";  /* 0x00440f7c string */
static char g_str_KR_SAVE_AND_EXIT[15] = "\xc0\xfa\xc0\xe5 \xc8\xc4 \xb3\xaa\xb0\xa1\xb1\xe2";  /* 0x00440f8c char[15] */
static char g_str_DEFAULT_SETTING[16] = "DEFAULT SETTING";  /* 0x00440f9c string */
static char g_str_KR_DEFAULT_SETTING[10] = "\xb1\xe2\xba\xbb \xbc\xb3\xc1\xa4";  /* 0x00440fac char[10] */
static char g_str_SHOW_HELP[10] = "SHOW HELP";  /* 0x00440fb8 string */
static char g_str_KR_SHOW_HELP[14] = "\xb0\xd4\xc0\xd3\xb9\xe6\xb9\xfd \xc7\xa5\xbd\xc3";  /* 0x00440fc4 char[14] */
static char g_str_DEMO_SOUND[11] = "DEMO SOUND";  /* 0x00440fd4 string */
static char g_str_KR_DEMO_SOUND[12] = "\xb5\xa5\xb8\xf0 \xbb\xe7\xbf\xee\xb5\xe5";  /* 0x00440fe0 char[12] */
static char g_str_LANGUAGE[9] = "LANGUAGE";  /* 0x00440fec string */
static char g_str_KR_LANGUAGE[5] = "\xbe\xf0\xbe\xee";  /* 0x00440ff8 char[5] */
static char g_str_STAGE_BREAK[12] = "STAGE BREAK";  /* 0x00441000 string */
static char g_str_KR_STAGE_BREAK[10] = "\xb0\xd4\xc0\xd3 \xbf\xc0\xb9\xf6";  /* 0x0044100c char[10] */
static char g_str_LEVEL[6] = "LEVEL";  /* 0x00441018 string */
static char g_str_KR_LEVEL[5] = "\xb7\xb9\xba\xa7";  /* 0x00441020 char[5] */
static char g_str_GAME_MODE[10] = "GAME MODE";  /* 0x00441028 string */
static char g_str_KR_GAME_MODE[10] = "\xb0\xd4\xc0\xd3 \xb8\xf0\xb5\xe5";  /* 0x00441034 char[10] */
static char g_str_1_CREDITS____d_COIN[20] = "1 CREDITS / %d COIN";  /* 0x00441040 string */
static char g_str__d_CREDITS___1_COIN[20] = "%d CREDITS / 1 COIN";  /* 0x00441054 string */
static char g_str_FREE_PLAY[10] = "FREE PLAY";  /* 0x00441068 string */
static char g_str_COIN2_SETTING[14] = "COIN2 SETTING";  /* 0x00441074 string */
static char g_str_COIN1_SETTING[14] = "COIN1 SETTING";  /* 0x00441084 string */
static char g_str___02d[6] = "#%02d";  /* 0x004410a4 string */
static char g_str_hash_dashes[4] = "#--";  /* 0x004410ac char[4] */
static char g_str_CLEAR_BOOKKEEPING_DATA__[25] = "CLEAR BOOKKEEPING DATA ?";  /* 0x004410b0 string */
static char g_str_KR_CLEAR_BOOKKEEPING_PROMPT[26] = "\xc5\xeb\xb0\xe8\xc0\xda\xb7\xe1\xb8\xa6 \xc3\xca\xb1\xe2\xc8\xad \xc7\xd2\xb1\xee\xbf\xe4?";  /* 0x004410cc char[26] */
static char g_str_BOOKKEEPING_MENU[17] = "BOOKKEEPING MENU";  /* 0x004410e8 string */
static char g_str_KR_CLEAR_BOOKKEEPING_TITLE[17] = "\xc5\xeb\xb0\xe8 \xc0\xda\xb7\xe1 \xc3\xca\xb1\xe2\xc8\xad";  /* 0x004410fc char[17] */
static char g_str_COIN_2____d[13] = "COIN 2  : %d";  /* 0x00441110 string */
static char g_str_COIN_1____d[13] = "COIN 1  : %d";  /* 0x00441120 string */
static char g_str_SERVICE____d[13] = "SERVICE : %d";  /* 0x00441130 string */
static char g_str_KR_BOOKKEEPING_TITLE[5] = "\xc5\xeb\xb0\xe8";  /* 0x00441140 char[5] */
static char g_str__02d____24s___04d_[19] = "%02d. %-24s [%04d]";  /* 0x00441148 string */
static char g_str_STATISTICS_MENU[16] = "STATISTICS MENU";  /* 0x0044115c string */
static int g_setup_clear_cursor;
static char g_statistics_order[80];
static int g_setup_text_english;
static char g_eeprom_test_readback[64];
static int g_setup_lock_ok_count;
static int g_setup_lock_err_count;
static int g_setup_eeprom_test_done;
static uint g_setup_io_test_frame;
/* used by other files too: declared in piu32.h */
SongEntry g_song_table[150];  /* 0x00ed6fb0 */
int g_song_count;  /* 0x00edabb0 */
int g_setup_main_cursor;  /* 0x00edabd4 */
int g_setup_cursor;  /* 0x00edabdc */
int g_setup_page;  /* 0x00edac30 */
EepromImage g_eeprom_image;  /* 0x00edac78 */

/* 0x004170d0 */
void sort_songs_by_play_count(void)
{
  int i, j, n; char song_i; int song_j;
  n = g_song_count;
  for (i = 0; i < n; i++) {
    g_statistics_order[i] = (char)i;
    if (g_eeprom_image.song_play_counts[i] == 0xffff) g_eeprom_image.song_play_counts[i] = 0;
  }
  for (i = 0; i < n; i++) {
    for (j = i; j < n; j++) {
      song_j = g_statistics_order[j]; song_i = g_statistics_order[i];
      if (g_eeprom_image.song_play_counts[song_i] < g_eeprom_image.song_play_counts[song_j]) {
        g_statistics_order[j] = song_i;
        g_statistics_order[i] = song_j;
      }
    }
  }
}

/* 0x00417150 */
void draw_screen_test_gradient_bars(void)
{
  int i;

  glShadeModel(0x1d01);
  glDisable(0xde1);
  glPushMatrix();
  glTranslatef(64.0,384.0,0.0);
  for (i = 0; i < 7; i++) {
    glBegin(7);
    glColor3fv(&g_screen_test_colors[21]);
    glVertex2i(0,0);
    glVertex2i(0,0x20);
    glColor3fv(&g_screen_test_colors[i * 3]);
    glVertex2i(0x100,0x20);
    glVertex2i(0x100,0);
    glEnd();
    glTranslatef(0.0,-32.0,0.0);
  }
  glPopMatrix();
  glEnable(0xde1);
  glShadeModel(0x1d00);
  return;
}

/* 0x00417210 */
void draw_screen_test_color_hexagon(void)
{
  glShadeModel(0x1d01);
  glDisable(0xde1);
  glPushMatrix();
  glTranslatef(480.0,304.0,0.0);
  glBegin(6);
  glColor3fv(g_screen_test_colors + 0x12);
  glVertex2i(0,0);
  glColor3fv(g_screen_test_colors);
  glVertex2i(0,0x70);
  glColor3fv(g_screen_test_colors + 3);
  glVertex2i(0x60,0x30);
  glColor3fv(g_screen_test_colors + 6);
  glVertex2i(0x60,-0x30);
  glColor3fv(g_screen_test_colors + 9);
  glVertex2i(0,-0x70);
  glColor3fv(g_screen_test_colors + 0xc);
  glVertex2i(-0x60,-0x30);
  glColor3fv(g_screen_test_colors + 0xf);
  glVertex2i(-0x60,0x30);
  glColor3fv(g_screen_test_colors);
  glVertex2i(0,0x70);
  glEnd();
  glPopMatrix();
  glEnable(0xde1);
  glShadeModel(0x1d00);
  return;
}

/* 0x004172f0 */
void enter_setup_menu(void)
{
  music_stop();
  unload_vsl_scene();
  tm_free_textures_by_tag(2);
  tm_set_load_tag(2);
  g_setup_page = 0;
  g_setup_text_english = 1;
  g_setup_main_cursor = 0;
  g_setup_cursor = 0;
  g_setup_clear_cursor = 0;
  g_scene_state = 0x12;
  return;
}

/* 0x00417340 */
void exit_setup_menu(void)
{
  g_scene_state = 4;
  return;
}

/* 0x00417350 */
void setup_menu_frame(void)
{
  glColor3fv(g_screen_test_colors + 0x12);
  g_setup_text_english = 1;
  switch(g_setup_page) {
  case 0:
    setup_main_menu();
    draw_setup_button_help();
    return;
  case 1:
    setup_io_test_menu();
    draw_setup_button_help();
    return;
  case 2:
    setup_eeprom_test();
    draw_setup_button_help();
    return;
  case 3:
    setup_screen_test();
    draw_setup_button_help();
    return;
  case 4:
    setup_game_option_menu();
    draw_setup_button_help();
    return;
  case 5:
    setup_coin_option_menu();
    draw_setup_button_help();
    return;
  case 6:
    setup_sound_test();
    draw_setup_button_help();
    return;
  case 7:
    setup_bookkeeping_menu();
    draw_setup_button_help();
    return;
  case 10:
    setup_clear_bookkeeping();
    draw_setup_button_help();
    return;
  case 8:
    setup_statistics_menu();
    draw_setup_button_help();
    return;
  case 9:
    exit_setup_menu_wrapper();
    break;
  }
  draw_setup_button_help();
  return;
}

/* 0x00417410 */
void set_default_game_options(void)
{
  g_eeprom_image.ident = 0x312e3358;
  g_eeprom_image.event_mode = 0;
  g_eeprom_image.game_level = 1;
  g_eeprom_image.stage_break = 2;
  g_eeprom_image.demo_sound = 0;
  g_eeprom_image.show_help = 0;
  g_eeprom_image.unread_7f8[0] = 0;
  g_eeprom_image.unread_7f8[1] = 0;
  g_eeprom_image.unread_7f8[2] = 0;
  g_eeprom_image.unread_7f8[3] = 0;
  g_eeprom_image.language = 1;
  g_eeprom_image.checksum = adler32_buffer(&g_eeprom_image.event_mode,8);
  return;
}

/* 0x004174b0 */
void set_default_coin_options(void)
{
  int n;
  int i;

#if defined(PIU_ORIGINAL) && defined(PIU_NULLPACK)
  /* PIU_NULLPACK: free play, as the patched bin/PIU32.EXE (0 and 0 instead of 5 and 1). */
  g_eeprom_image.coin1_coins_per_credit = 0;
  g_eeprom_image.coin2_credits_per_coin = 0;
#else
  g_eeprom_image.coin1_coins_per_credit = 5;
  g_eeprom_image.coin2_credits_per_coin = 1;
#endif
  g_eeprom_image.checksum = adler32_buffer(&g_eeprom_image.event_mode,8);
  n = g_song_count + 1;
  for (i = 0; i < g_song_count + 1; i++) {
    g_eeprom_image.song_play_counts[i] = 0;
  }
  return;
}

/* 0x00417500 */
void set_default_highscores(void)
{
  set_highscore_entry(0,1000000,g_str_ANDA);
  set_highscore_entry(1,900000,g_str_MIRO);
  set_highscore_entry(2,800000,g_str_BOSS);
  set_highscore_entry(3,700000,g_str_NEXT);
  set_highscore_entry(4,600000,g_str_SUN);
  set_highscore_entry(5,500000,g_str_HOON);
  set_highscore_entry(6,400000,g_str_BAE);
  set_highscore_entry(7,300000,g_str_GUN);
  set_highscore_entry(8,200000,g_str_HALO);
  set_highscore_entry(9,100000,g_str_HWAO);
  set_highscore_entry(10,90000,g_str_RANG);
  set_highscore_entry(0xb,80000,g_str_SS);
  set_highscore_entry(0xc,70000,g_str_PIAH);
  set_highscore_entry(0xd,60000,g_str_CATY);
  set_highscore_entry(0xe,50000,g_str_KANN);
  set_highscore_entry(0xf,40000,g_str_YAPP);
  set_highscore_entry(0x10,30000,g_str_MOON);
  set_highscore_entry(0x11,20000,g_str_SMEP);
  set_highscore_entry(0x12,10000,g_str_KURA);
  set_highscore_entry(0x13,9000,g_str_highscore_name_smiley);
  return;
}

/* 0x00417670 */
void reset_eeprom_options(void)
{
  memset(&g_eeprom_image,0xff,0x800);
  set_default_game_options();
  set_default_coin_options();
  g_eeprom_image.bookkeeping_coin1_count = 0;
  g_eeprom_image.bookkeeping_coin2_count = 0;
  g_eeprom_image.bookkeeping_service_count = 0;
  set_default_highscores();
  return;
}

/* 0x004176b0 */
int load_eeprom_options(void)
{
  uint checksum;
  
  log_printf_noop(&g_log_object,g_str_sizeof_struct_option_____d,0x800);
  eeprom_read_block((ushort *)&g_eeprom_image,0x800);
  if (g_eeprom_image.ident != 0x312e3358) {
    log_printf_noop(&g_log_object,g_str_Warning___ident_mismatch);
    reset_eeprom_options();
    save_eeprom_options();
  }
  checksum = adler32_buffer(&g_eeprom_image.event_mode,8);
  if (g_eeprom_image.checksum != checksum) {
    log_printf_noop(&g_log_object,g_str_Warning___EEPROM_chksum_err);
    reset_eeprom_options();
  }
  return 1;
}

/* 0x00417740 */
void save_eeprom_options(void)
{
  g_eeprom_image.ident = 0x312e3358;
  g_eeprom_image.checksum = adler32_buffer(&g_eeprom_image.event_mode,8);
  eeprom_write_block((ushort *)&g_eeprom_image,0x800);
  return;
}

/* 0x00417770 */
void draw_setup_button_help(void)
{
  int build_number;

  glColor3fv(g_screen_test_colors + 0x12);
  build_number = get_build_number();
  draw_text_printf(g_han,0.0,16.0,g_str_PUMP_IT_UP__PREX_3____d_,build_number);
  draw_text_printf(g_han,0.0,0.0,g_str_1999_2003_ANDAMIRO_CO___LTD_);
  switch(g_setup_page) {
  case 0:
  case 4:
  case 5:
  case 6:
  case 7:
  case 10:
    draw_text_printf(g_han,236.0,36.0,g_str_MOVE___TEST_BUTTON);
    draw_text_printf(g_han,236.0,16.0,g_str_SELECT___SERVICE_BUTTON);
    return;
  case 1:
  case 3:
    draw_text_printf(g_han,236.0,16.0,g_str_EXIT___SERVICE_BUTTON_00440c1c);
    return;
  case 8:
    draw_text_printf(g_han,236.0,36.0,g_str_MOVE_PAGE___TEST_BUTTON);
    draw_text_printf(g_han,236.0,16.0,g_str_EXIT___SERVICE_BUTTON_00440be4);
    return;
  default:
    break;
  }
  return;
}

/* 0x00417870 */
void setup_main_menu(void)
{
  int item;
  int y;
  char *item_text [18];  /* was [4] plus 14 separate locals */
  
  item_text[0] = g_str_I_O;
  item_text[1] = g_str_I_O_TEST;
  item_text[2] = g_str_EEPROM;
  item_text[3] = g_str_EEPROM_TEST;
  item_text[4] = g_str_KR_SCREEN_TEST;
  item_text[5] = g_str_SCREEN_TEST;
  item_text[6] = g_str_KR_GAME_OPTION;
  item_text[7] = g_str_GAME_OPTION;
  item_text[8] = g_str_KR_COIN_OPTION;
  item_text[9] = g_str_COIN_OPTION;
  item_text[10] = g_str_KR_SOUND_TEST;
  item_text[11] = g_str_SOUND_TEST;
  item_text[12] = g_str_KR_BOOKEEPING;
  item_text[13] = g_str_BOOKEEPING;
  item_text[14] = g_str_KR_STATISTICS;
  item_text[15] = g_str_STATISTICS;
  item_text[16] = g_str_KR_EXIT;
  item_text[17] = g_str_EXIT;
  glColor3fv(g_screen_test_colors + 0x12);
  if (g_setup_text_english == 0) {
    draw_text_printf(g_han,276.0,432.0,g_str_KR_SETUP_MENU);
  }
  else {
    draw_text_printf(g_han,276.0,432.0,g_str_SETUP_MENU);
  }
  item = 0;
  y = 0x160;
  do {
    if (g_setup_main_cursor == item) {
      glColor3fv(g_screen_test_colors);
    }
    else {
      glColor3fv(g_screen_test_colors + 0x12);
    }
    draw_text_printf(g_han,276.0,(float)y,item_text[g_setup_text_english + item * 2]);
    y = y + -0x14;
    item = item + 1;
  } while (0xac < y);
  if (((g_game_input & 0x10000) != 0) &&
     (g_setup_main_cursor = g_setup_main_cursor + 1, 9 <= g_setup_main_cursor)) {
    g_setup_main_cursor = 0;
  }
  if ((g_game_input & 0x20000) != 0) {
    g_setup_cursor = 0;
    g_setup_page = g_setup_main_cursor + 1;
    g_setup_eeprom_test_done = 0;
    if (g_setup_page == 8) {
      sort_songs_by_play_count();
    }
  }
  /* The PC-hack binary replaces this self-test call with MOV EAX,1 (file
     offset 0x17a06), so only OK ever counted; restored from the original. */
#if defined(PIU_ORIGINAL) && defined(PIU_NULLPACK)
  /* PIU_NULLPACK: the patched bin/PIU32.EXE counts every frame as OK (self-test result replaced by 1). */
  g_setup_lock_ok_count = g_setup_lock_ok_count + 1;
#else
  if (lockchip_self_test() != 0) {
    g_setup_lock_ok_count = g_setup_lock_ok_count + 1;
  }
  else {
    g_setup_lock_err_count = g_setup_lock_err_count + 1;
  }
#endif
  glColor3fv(g_screen_test_colors + 0x12);
  draw_text_printf(g_han,276.0,152.0,g_str_Lock_OK____d_Err____d,g_setup_lock_ok_count,
                   g_setup_lock_err_count);
  return;
}

/* 0x00417a60 */
void draw_io_test_sensors(void)
{
  glDisable(0xde1);
  draw_pad_sensor_groups(0x3c,0x50,&g_p1_sensor.all);
  draw_pad_sensor_groups(0x154,0x50,&g_p2_sensor.all);
  glEnable(0xde1);
  return;
}

/* 0x00417aa0 */
void draw_pad_sensor_groups(int x,int y,uint *sensor_bits)
{
  glPushMatrix();
  glTranslatef((float)x,(float)y,0.0f);
  glColor3f(0.4f,0.4f,0.5f);
  draw_rect_xywh(-10,-10,0x104,0x104);
  draw_sensor_group_bars(0,0,(*sensor_bits >> 0xc) & 0xf);
  draw_sensor_group_bars(0xa0,0,(*sensor_bits >> 0x10) & 0xf);
  draw_sensor_group_bars(0x50,0x50,(*sensor_bits >> 8) & 0xf);
  draw_sensor_group_bars(0,0xa0,*sensor_bits & 0xf);
  draw_sensor_group_bars(0xa0,0xa0,(*sensor_bits >> 4) & 0xf);
  glPopMatrix();
  return;
}

/* 0x00417b60 */
void draw_rect_xywh(int x,int y,int w,int h)
{
  glBegin(7);
  glVertex2i(x,y);
  glVertex2i(x + w,y);
  glVertex2i(x + w,y + h);
  glVertex2i(x,y + h);
                    /* WARNING: Could not recover jumptable at 0x00417b9b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  glEnd();
  return;
}

/* 0x00417bb0 */
void draw_sensor_group_bars(int x,int y,int sensor_bits)
{
  glPushMatrix();
  glTranslatef((float)x,(float)y,0.0);
  if ((sensor_bits & 1) != 0) {
    glColor3fv(g_screen_test_colors + 3);
  }
  else {
    glColor3fv(g_screen_test_colors + 0x15);
  }
  draw_rect_xywh(10,0x46,0x3c,10);
  if ((sensor_bits & 2) != 0) {
    glColor3fv(g_screen_test_colors + 3);
  }
  else {
    glColor3fv(g_screen_test_colors + 0x15);
  }
  draw_rect_xywh(0x46,10,10,0x3c);
  if ((sensor_bits & 4) != 0) {
    glColor3fv(g_screen_test_colors + 3);
  }
  else {
    glColor3fv(g_screen_test_colors + 0x15);
  }
  draw_rect_xywh(0,10,10,0x3c);
  if ((sensor_bits & 8) != 0) {
    glColor3fv(g_screen_test_colors + 3);
  }
  else {
    glColor3fv(g_screen_test_colors + 0x15);
  }
  draw_rect_xywh(10,0,0x3c,10);
  glPopMatrix();
  return;
}

/* 0x00417c70 */
void setup_io_test_menu(void)
{
  int on;
  uint frame_in_cycle;
  
  glColor3fv(g_screen_test_colors + 0x12);
  draw_text_printf(g_han,276.0,432.0,g_str_I_O_TEST_MENU);
  if ((g_game_input_stat & 0x10000) || (g_game_input & 0x10000)) {
    glColor3fv(g_screen_test_colors);
    on = 1;
  }
  else {
    glColor3fv(g_screen_test_colors + 0x12);
    on = 0;
  }
  draw_text_printf(g_han,260.0,400.0,g_str_1__TEST_BUTTON____s,on ? g_str_ON : g_str_OFF);
  if ((g_game_input_stat & 0x20000) || (g_game_input & 0x20000)) {
    glColor3fv(g_screen_test_colors);
    on = 1;
  }
  else {
    glColor3fv(g_screen_test_colors + 0x12);
    on = 0;
  }
  draw_text_printf(g_han,260.0,384.0,g_str_2__SERVICE_BUTTON____s,on ? g_str_ON : g_str_OFF);
  if ((g_game_input_stat & 0x40000) || (g_game_input & 0x40000)) {
    glColor3fv(g_screen_test_colors);
    on = 1;
  }
  else {
    glColor3fv(g_screen_test_colors + 0x12);
    on = 0;
  }
  draw_text_printf(g_han,260.0,368.0,g_str_3__CLEAR_BUTTON____s,on ? g_str_ON : g_str_OFF);
  if ((g_game_input_stat & 0x100000) || (g_game_input & 0x100000)) {
    glColor3fv(g_screen_test_colors);
    on = 1;
  }
  else {
    glColor3fv(g_screen_test_colors + 0x12);
    on = 0;
  }
  draw_text_printf(g_han,260.0,352.0,g_str_4__COIN1____s,on ? g_str_ON : g_str_OFF);
  if ((g_game_input_stat & 0x200000) || (g_game_input & 0x200000)) {
    glColor3fv(g_screen_test_colors);
    on = 1;
  }
  else {
    glColor3fv(g_screen_test_colors + 0x12);
    on = 0;
  }
  draw_text_printf(g_han,260.0,336.0,g_str_5__COIN2____s,on ? g_str_ON : g_str_OFF);
  frame_in_cycle = g_setup_io_test_frame % 0xfa;
  g_setup_io_test_frame = g_setup_io_test_frame + 1;
  switch(frame_in_cycle) {
  case 0:
    light_neon(0);
    light_halogen(1,0x400);
    break;
  case 0x32:
    light_halogen(0,0x400);
    light_halogen(1,0x200);
    break;
  case 100:
    light_halogen(0,0x200);
    light_halogen(1,0x100);
    break;
  case 0x96:
    light_halogen(0,0x100);
    light_halogen(1,0x80);
    break;
  case 200:
    light_halogen(0,0x80);
    light_neon(1);
  }
  draw_io_test_sensors();
  if ((g_game_input & 0x20000) != 0) {
    g_setup_page = 0;
    light_all(0);
  }
  return;
}

/* 0x00417ff0 */
void setup_eeprom_test(void)
{
  int size_bytes;
  
  glColor3fv(g_screen_test_colors + 0x12);
  draw_text_printf(g_han,276.0,432.0,g_str_EEPROM_TEST);
  if (g_setup_eeprom_test_done == 0) {
    size_bytes = strlen(g_str_ABCDEFGHIJKLMNOPQRSTUVWXYZ012345) + 2;
    eeprom_write_block((ushort *)g_str_ABCDEFGHIJKLMNOPQRSTUVWXYZ012345,size_bytes);
    eeprom_read_block((ushort *)g_eeprom_test_readback,size_bytes);
    g_setup_eeprom_test_done = 1;
    g_eeprom_test_passed = memcmp(g_str_ABCDEFGHIJKLMNOPQRSTUVWXYZ012345,g_eeprom_test_readback,size_bytes) == 0;
  }
  draw_text_printf(g_han,120.0,340.0,g_str_WRITE____);
  draw_text_printf(g_han,120.0,300.0,g_str_READ____);
  draw_text_printf(g_han,120.0,260.0,g_str_RESULT____);
  glColor3fv(g_screen_test_colors + 3);
  draw_text_printf(g_han,220.0,340.0,g_str_ABCDEFGHIJKLMNOPQRSTUVWXYZ012345);
  draw_text_printf(g_han,220.0,300.0,g_eeprom_test_readback);
  if (g_eeprom_test_passed == 0) {
    glColor3fv(g_screen_test_colors);
    draw_text_printf(g_han,220.0,260.0,g_str_FAIL);
  }
  else {
    glColor3fv(g_screen_test_colors + 6);
    draw_text_printf(g_han,220.0,260.0,g_str_SUCCESS);
  }
  if ((g_game_input & 0x20000) != 0) {
    g_setup_page = 0;
  }
  return;
}

/* 0x00418170 */
void setup_screen_test(void)
{
  glColor3fv(g_screen_test_colors + 0x12);
  draw_screen_test_grid();
  glColor3fv(g_screen_test_colors + 0x12);
  draw_text_printf(g_han,276.0,432.0,g_str_SCREEN_TEST);
  draw_screen_test_gradient_bars();
  draw_screen_test_color_hexagon();
  if (g_setup_text_english == 0) {
    glColor3fv(g_screen_test_colors + 0x15);
    draw_solid_rect(49.0,81.0,592.0,144.0);
    glColor3fv(g_screen_test_colors + 0x12);
    draw_text_printf(g_han,64.0,112.0,g_str_KR_SCREEN_TEST_BORDER_HINT);
    draw_text_printf(g_han,64.0,96.0,g_str_KR_SCREEN_TEST_COLOR_HINT);
  }
  if ((g_game_input & 0x20000) != 0) {
    g_setup_page = 0;
  }
  return;
}

/* 0x00418240 */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void setup_game_option_menu(void)
{
  float y;
  int item;
  char *off_on_text [4];
  char *level_text [6];  /* was [4] plus 2 separate locals */
  char *language_text [8];  /* was [4] plus 4 separate locals */
  char *item_text [18];  /* was [4] plus 14 separate locals */
  
  item_text[0] = g_str_KR_GAME_MODE;
  item_text[1] = g_str_GAME_MODE;
  item_text[2] = g_str_KR_LEVEL;
  item_text[3] = g_str_LEVEL;
  item_text[4] = g_str_KR_STAGE_BREAK;
  item_text[5] = g_str_STAGE_BREAK;
  item_text[6] = g_str_KR_LANGUAGE;
  item_text[7] = g_str_LANGUAGE;
  item_text[8] = g_str_KR_DEMO_SOUND;
  item_text[9] = g_str_DEMO_SOUND;
  item_text[10] = g_str_KR_SHOW_HELP;
  item_text[11] = g_str_SHOW_HELP;
  item_text[12] = g_str_KR_DEFAULT_SETTING;
  item_text[13] = g_str_DEFAULT_SETTING;
  item_text[14] = g_str_KR_SAVE_AND_EXIT;
  item_text[15] = g_str_SAVE_AND_EXIT;
  item_text[16] = g_str_KR_EXIT;
  item_text[17] = g_str_EXIT;
  level_text[0] = g_str_KR_1_EASY;
  level_text[1] = g_str_1__EASY;
  level_text[2] = g_str_KR_2_NORMAL;
  level_text[3] = g_str_2__NORMAL;
  level_text[4] = g_str_KR_3_HARD;
  level_text[5] = g_str_3__HARD;
  language_text[0] = g_str_KR_KOREAN;
  language_text[1] = g_str_KOREAN;
  language_text[2] = g_str_KR_ENGLISH;
  language_text[3] = g_str_ENGLISH;
  language_text[4] = g_str_KR_PORTUGUESE;
  language_text[5] = g_str_PORTUGUESE;
  language_text[6] = g_str_KR_SPANISH;
  language_text[7] = g_str_SPANISH;
  off_on_text[0] = g_str_KR_OFF;
  off_on_text[1] = g_str_OFF;
  off_on_text[2] = g_str_KR_ON;
  off_on_text[3] = g_str_ON;
  if (g_setup_text_english == 0) {
    draw_text_printf(g_han,276.0,432.0,g_str_KR_GAME_OPTION);
  }
  else {
    draw_text_printf(g_han,276.0,432.0,g_str_GAME_OPTION);
  }
  item = 0;
  do {
    if (g_setup_cursor == item) {
      glColor3fv(g_screen_test_colors);
    }
    else {
      glColor3fv(g_screen_test_colors + 0x12);
    }
    y = (float)(item * -0x14 + 0x160);
    draw_text_printf(g_han,196.0,y,item_text[g_setup_text_english + item * 2]);
    switch(item) {
    case 0:
      if (g_eeprom_image.event_mode == 0) {
        glColor3fv(g_screen_test_colors + 6);
        draw_text_printf(g_han,404.0,y,g_str_NORMAL);
      }
      else {
        draw_text_printf(g_han,404.0,y,g_str_EVENT);
      }
      break;
    case 1:
      if (g_eeprom_image.game_level == 1) {
        glColor3fv(g_screen_test_colors + 6);
      }
      draw_text_printf(g_han,404.0,y,level_text[g_setup_text_english + (uint)g_eeprom_image.game_level * 2]);
      break;
    case 2:
      if (g_eeprom_image.stage_break == 2) {
        glColor3fv(g_screen_test_colors + 6);
      }
      if (g_eeprom_image.stage_break == 0) {
        draw_text_printf(g_han,404.0,y,off_on_text[g_setup_text_english]);
      }
      else {
        draw_text_printf(g_han,404.0,y,g_str__d_STAGE,(uint)g_eeprom_image.stage_break);
      }
      break;
    case 3:
      if (g_eeprom_image.language == 1) {
        glColor3fv(g_screen_test_colors + 6);
      }
      draw_text_printf(g_han,404.0,y,language_text[g_setup_text_english + (uint)g_eeprom_image.language * 2]);
      break;
    case 4:
      if (g_eeprom_image.demo_sound == 0) {
        glColor3fv(g_screen_test_colors + 6);
      }
      draw_text_printf(g_han,404.0,y,g_str__s,off_on_text[g_setup_text_english + g_eeprom_image.demo_sound * 2]);
      break;
    case 5:
      if (g_eeprom_image.show_help == 0) {
        glColor3fv(g_screen_test_colors + 6);
      }
      draw_text_printf(g_han,404.0,y,g_str__s,off_on_text[g_setup_text_english + g_eeprom_image.show_help * 2]);
      break;
    }
    item = item + 1;
  } while (item < 9);
  if ((g_game_input & 0x10000) != 0) {
    g_setup_cursor = g_setup_cursor + 1;
    if (g_setup_cursor >= 9) {
      g_setup_cursor = 0;
    }
  }
  if ((g_game_input & 0x20000) != 0) {
    switch(g_setup_cursor) {
    case 0:
      g_eeprom_image.event_mode = g_eeprom_image.event_mode == 0;
      break;
    case 1:
      g_eeprom_image.game_level = g_eeprom_image.game_level + 1;
      if (g_eeprom_image.game_level >= 3) {
        g_eeprom_image.game_level = 0;
      }
      break;
    case 2:
      g_eeprom_image.stage_break = g_eeprom_image.stage_break + 1;
      if (g_eeprom_image.stage_break >= 5) {
        g_eeprom_image.stage_break = 0;
      }
      break;
    case 3:
      g_eeprom_image.language = g_eeprom_image.language + 1;
      if (g_eeprom_image.language >= 4) {
        g_eeprom_image.language = 0;
      }
      break;
    case 4:
      g_eeprom_image.demo_sound = g_eeprom_image.demo_sound == 0;
      break;
    case 5:
      g_eeprom_image.show_help = g_eeprom_image.show_help == 0;
      break;
    case 6:
      set_default_game_options();
      break;
    case 7:
      save_eeprom_options();
    case 8:
      g_setup_page = 0;
    }
  }
  if (g_eeprom_image.language == 0) {
    g_eeprom_image.language = 1;
  }
  return;
}

/* 0x004186d0 */
void setup_coin_option_menu(void)
{
  int item;
  char *item_text [10];  /* was [4] plus 6 separate locals */
  
  item_text[0] = g_str_COIN1_SETTING;
  item_text[1] = g_str_COIN1_SETTING;
  item_text[2] = g_str_COIN2_SETTING;
  item_text[3] = g_str_COIN2_SETTING;
  item_text[4] = g_str_KR_DEFAULT_SETTING;
  item_text[5] = g_str_DEFAULT_SETTING;
  item_text[6] = g_str_KR_SAVE_AND_EXIT;
  item_text[7] = g_str_SAVE_AND_EXIT;
  item_text[8] = g_str_KR_EXIT;
  item_text[9] = g_str_EXIT;
  draw_text_printf(g_han,276.0,432.0,g_str_COIN_OPTION);
  for (item = 0; item < 5; item++) {
    if (g_setup_cursor == item) {
      glColor3fv(g_screen_test_colors);
    }
    else {
      glColor3fv(g_screen_test_colors + 0x12);
    }
    draw_text_printf(g_han,196.0,(float)(item * -0x14 + 0x160),
                     item_text[g_setup_text_english + item * 2]);
    switch (item) {
    case 0:
      if (g_eeprom_image.coin1_coins_per_credit == 0) {
        draw_text_printf(g_han,404.0,352.0,g_str_FREE_PLAY);
      }
      else {
        draw_text_printf(g_han,404.0,352.0,g_str_1_CREDITS____d_COIN,(uint)g_eeprom_image.coin1_coins_per_credit);
      }
      break;
    case 1:
      if (g_eeprom_image.coin2_credits_per_coin == 0) {
        draw_text_printf(g_han,404.0,332.0,g_str_FREE_PLAY);
      }
      else {
        draw_text_printf(g_han,404.0,332.0,g_str__d_CREDITS___1_COIN,(uint)g_eeprom_image.coin2_credits_per_coin);
      }
      break;
    }
  }
  if (((g_game_input & 0x10000) != 0) &&
     (g_setup_cursor = g_setup_cursor + 1, g_setup_cursor >= 5)) {
    g_setup_cursor = 0;
  }
  if ((g_game_input & 0x20000) != 0) {
    switch(g_setup_cursor) {
    /* Original: COIN1 cycles 0..10 (0 = free play), COIN2 1..9. The PC-hack
       binary this project analyzes writes 0 here (always free play; file
       offsets 0x18871, 0x1888c, 0x1889d in PIU32.dif). */
#if defined(PIU_ORIGINAL) && defined(PIU_NULLPACK)
    /* PIU_NULLPACK: the patched bin/PIU32.EXE cannot step either setting (always 0 = free play; its wrap value is
       0 too, and the wrap is never reached). */
    case 0:
      g_eeprom_image.coin1_coins_per_credit = 0;
      break;
    case 1:
      g_eeprom_image.coin2_credits_per_coin = 0;
      break;
#else
    case 0:
      g_eeprom_image.coin1_coins_per_credit = g_eeprom_image.coin1_coins_per_credit + 1;
      if (10 < g_eeprom_image.coin1_coins_per_credit) {
        g_eeprom_image.coin1_coins_per_credit = 0;
      }
      break;
    case 1:
      g_eeprom_image.coin2_credits_per_coin = g_eeprom_image.coin2_credits_per_coin + 1;
      if (9 < g_eeprom_image.coin2_credits_per_coin) {
        g_eeprom_image.coin2_credits_per_coin = 1;
      }
      break;
#endif
    case 2:
      set_default_coin_options();
      break;
    case 3:
      save_eeprom_options();
    case 4:
      g_setup_page = 0;
    }
  }
  return;
}

/* 0x004188e0 */
void sound_test_play_next_song(void)
{
  char audio_path[16];

  g_sound_test_song = g_sound_test_song + 1;
  if (g_sound_test_song >= g_song_count) {
    g_sound_test_song = 0;
  }
  music_stop();
  sprintf(audio_path,g_str_AUDIO__03d_AUD,g_song_table[g_sound_test_song].number);
  open_music_via_temp_file(audio_path);
  music_play();
}

/* 0x00418940 */
void sound_test_play_next_wave(void)
{
  int i;

  g_sound_test_wave = g_sound_test_wave + 1;
  if (g_sound_test_wave >= 0x23) {
    g_sound_test_wave = 0;
  }
  for (i = 0; i < 35; i++) {
    g_wave_sound_buffers[i]->lpVtbl->Stop(g_wave_sound_buffers[i]);
  }
  g_wave_sound_buffers[g_sound_test_wave]->lpVtbl->Play
            (g_wave_sound_buffers[g_sound_test_wave],0,0,DSBPLAY_LOOPING);
}

/* 0x00418990 */
void setup_sound_test(void)
{
  int i;
  
  if (g_setup_text_english == 0) {
    draw_text_printf(g_han,276.0,432.0,g_str_KR_SOUND_TEST);
  }
  else {
    draw_text_printf(g_han,276.0,432.0,g_str_SOUND_TEST);
  }
  for (i = 0; i < 3; i++) {
    if (g_setup_cursor == i) {
      glColor3fv(g_screen_test_colors);
    }
    else {
      glColor3fv(g_screen_test_colors + 0x12);
    }
    draw_text_printf(g_han,180.0,(float)(i * -0x14 + 0x160),
                     g_sound_test_menu_text[g_setup_text_english + i * 2]);
    if (i == 0) {
      if (g_sound_test_song == -1) {
        draw_text_printf(g_han,372.0,352.0,g_str_hash_dashes);
      }
      else {
        draw_text_printf(g_han,372.0,352.0,g_str___02d,g_sound_test_song);
      }
    }
    else if (i == 1) {
      if (g_sound_test_wave == -1) {
        draw_text_printf(g_han,372.0,332.0,g_str_hash_dashes);
      }
      else {
        draw_text_printf(g_han,372.0,332.0,g_str___02d,g_sound_test_wave);
      }
    }
  }
  if (g_game_input == 0x10000) {
    music_stop();
    for (i = 0; i < 35; i++) {
      g_wave_sound_buffers[i]->lpVtbl->Stop(g_wave_sound_buffers[i]);
    }
    g_setup_cursor = g_setup_cursor + 1;
    if (g_setup_cursor >= 3) {
      g_setup_cursor = 0;
    }
  }
  if (g_game_input == 0x20000) {
    switch (g_setup_cursor) {
    case 0:
      sound_test_play_next_song();
      break;
    case 1:
      sound_test_play_next_wave();
      break;
    case 2:
      for (i = 0; i < 35; i++) {
        g_wave_sound_buffers[i]->lpVtbl->Stop(g_wave_sound_buffers[i]);
      }
      g_setup_page = 0;
      break;
    }
  }
}

/* 0x00418b70 */
void setup_clear_bookkeeping(void)
{
  int item;
  int x;
  
  if (g_setup_text_english == 0) {
    draw_text_printf(g_han,276.0,432.0,g_str_KR_CLEAR_BOOKKEEPING_TITLE);
  }
  else {
    draw_text_printf(g_han,276.0,432.0,g_str_BOOKKEEPING_MENU);
  }
  if (g_setup_text_english == 0) {
    draw_text_printf(g_han,196.0,352.0,g_str_KR_CLEAR_BOOKKEEPING_PROMPT);
  }
  else {
    draw_text_printf(g_han,196.0,352.0,g_str_CLEAR_BOOKKEEPING_DATA__);
  }
  item = 0;
  x = 0xe4;
  do {
    if (g_setup_clear_cursor == item) {
      glColor3fv(g_screen_test_colors);
    }
    else {
      glColor3fv(g_screen_test_colors + 0x12);
    }
    draw_text_printf(g_han,(float)x,312.0,
                     g_clear_bookkeeping_text[g_setup_text_english + item * 2]);
    x = x + 0x60;
    item = item + 1;
  } while (x < 0x1a4);
  if (g_game_input == 0x10000) {
    g_setup_clear_cursor = g_setup_clear_cursor + 1;
    if (g_setup_clear_cursor >= 2) {
      g_setup_clear_cursor = 0;
      return;
    }
  }
  else if (g_game_input == 0x20000) {
    switch (g_setup_clear_cursor) {
    case 0:
      g_eeprom_image.bookkeeping_coin1_count = 0;
      g_eeprom_image.bookkeeping_coin2_count = 0;
      g_eeprom_image.bookkeeping_service_count = 0;
      g_setup_page = 7;
      break;
    case 1:
      g_setup_page = 7;
      return;
    }
  }
  return;
}

/* 0x00418cc0 */
void setup_bookkeeping_menu(void)
{
  int item;
  int y;
  
  if (g_setup_text_english == 0) {
    draw_text_printf(g_han,276.0,432.0,g_str_KR_BOOKKEEPING_TITLE);
  }
  else {
    draw_text_printf(g_han,276.0,432.0,g_str_BOOKKEEPING_MENU);
  }
  draw_text_printf(g_han,180.0,352.0,g_str_SERVICE____d,
                   g_eeprom_image.bookkeeping_service_count);
  draw_text_printf(g_han,180.0,332.0,g_str_COIN_1____d,g_eeprom_image.bookkeeping_coin1_count
                  );
  draw_text_printf(g_han,180.0,312.0,g_str_COIN_2____d,g_eeprom_image.bookkeeping_coin2_count
                  );
  item = 0;
  y = 0x120;
  do {
    if (g_setup_cursor == item) {
      glColor3fv(g_screen_test_colors);
    }
    else {
      glColor3fv(g_screen_test_colors + 0x12);
    }
    draw_text_printf(g_han,180.0,(float)y,
                     g_bookkeeping_menu_text[g_setup_text_english + item * 2]);
    y = y + -0x14;
    item = item + 1;
  } while (0xf8 < y);
  if (g_game_input == 0x10000) {
    g_setup_cursor = g_setup_cursor + 1;
    if (g_setup_cursor >= 2) {
      g_setup_cursor = 0;
      return;
    }
  }
  else if (g_game_input == 0x20000) {
    switch (g_setup_cursor) {
    case 0:
      g_setup_page = 10;
      g_setup_clear_cursor = 1;
      break;
    case 1:
      g_setup_page = 0;
      return;
    }
  }
  return;
}

/* 0x00418e30 */
void setup_statistics_menu(void)
{
  int limit;
  int rank;
  float green;
  int y;
  int base;
  
  if (g_setup_text_english == 0) {
    draw_text_printf(g_han,276.0,432.0,g_str_KR_STATISTICS);
  }
  else {
    draw_text_printf(g_han,276.0,432.0,g_str_STATISTICS_MENU);
  }
  base = g_setup_cursor * 0x1e;
  glColor3f(1.0,1.0,1.0);
  limit = base + 0xf;
  rank = base;
  if (rank < limit) {
    y = 0x160;
    do {
      if ((rank >= 0) && (rank <= 9)) {
        green = (float)rank * 0.1f;
        glColor3f(1.0,green,green);
      }
      else {
        glColor3f(1.0,1.0,1.0);
      }
      if (rank > g_song_count) break;
      draw_text_printf(g_han,16.0,(float)y,g_str__02d____24s___04d_,rank + 1,
                       g_song_table[g_statistics_order[rank]].name,
                       (uint)g_eeprom_image.song_play_counts[g_statistics_order[rank]]);
      rank = rank + 1;
      y = y + -0x14;
    } while (rank < limit);
  }
  rank = g_setup_cursor * 0x1e + 0xf;
  limit = rank + 0xf;
  if (rank < limit) {
    y = 0x160;
    do {
      if (rank >= g_song_count) break;
      draw_text_printf(g_han,336.0,(float)y,g_str__02d____24s___04d_,rank + 1,
                       g_song_table[g_statistics_order[rank]].name,
                       (uint)g_eeprom_image.song_play_counts[g_statistics_order[rank]]);
      rank = rank + 1;
      y = y + -0x14;
    } while (rank < limit);
  }
  if (g_game_input == 0x10000) {
    limit = g_song_count / 0x1e;
    if (g_song_count % 0x1e != 0) {
      limit = limit + 1;
    }
    g_setup_cursor = g_setup_cursor + 1;
    if (g_setup_cursor >= limit) {
      g_setup_cursor = 0;
    }
  }
  else if (g_game_input == 0x20000) {
    g_setup_page = 0;
  }
  return;
}

/* 0x00419040 */
void exit_setup_menu_wrapper(void)
{
  exit_setup_menu();
}
