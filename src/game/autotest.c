/* autotest.c: scripted input driver for automated tests (rebuild only).

   PIU_SCRIPT=<file> runs a script against the game, one step per game frame
   (called from idle_frame_update just before the buffer swap). Inputs go
   through the emulated I/O board (io_emu.c), so the game reads them exactly as
   it reads the cabinet. Results go to the PIU_LOG file and to autotest.result
   ("PASS" or "FAIL <line>: <reason>") in the game directory.

   One command per line; '#' starts a comment. Numbers are decimal or 0x hex.
   Inputs: p1.ul p1.ur p1.cn p1.dl p1.dr (and p2.*), test service clear coin1
   coin2.

     wait N                   let N frames pass
     press INPUT [N]          hold INPUT for N frames (default 6), then release
     key KEY [N]              key down, key up N frames later (default 6),
                              queued as keyboard events (plat_inject_key); KEY is a letter or
                              digit, home pgup clear end pgdn, f1-f12, or a
                              virtual-key number
     hold INPUT               press and keep holding
     release INPUT|all        release
     sensors P PANEL MASK     set a panel's 4 sensors (bit n = scan phase n)
     coin [1|2] [COUNT]       insert coins (press 6 frames, release 20)
     wait_scene S [N]         wait until the scene state is S (fail after N frames, default 3600)
     wait_scene_not S [N]     wait until the scene state is not S
     expect VAR OP VALUE      fail unless true; VAR: scene frame coins credits credit_count
                              p1_lamps p2_lamps p1_sensor p2_sensor input_held
                              setup_page setup_cursor setup_main_cursor
                              sound_song sound_wave stage autoplay channel
                              list_mode song_cursor song_count song_number
                              scene_timer p1_gauge p1_combo p1_miss_combo
                              p1_perfect p1_miss p1_score game_flags
                              mode_flags p2_mode_flags p2_gauge p2_combo
                              p2_perfect p2_miss p2_score p1_high_speed
                              p2_high_speed;
                              OP: == != < <= > >=, & (any bit of VALUE set),
                              !& (no bit of VALUE set); VALUE may be hex
     wait_until VAR OP VALUE [N]  wait until the comparison holds (fail after N frames, default 3600)
     capture NAME             screenshot to cap/NAME.TGA
     dump                     log the state variables
     log TEXT                 write TEXT to the log
     console TEXT             run a debug console command, as if typed into the
                              game's console (console_execute_command), e.g.
                              "console /autoplay"
     timeout N                fail if the script is still running after frame N
     quit                     end the test (PASS unless something failed)

   The variables are read from the game's globals: scene = g_scene_state,
   frame = g_frame_count, coins = g_coin_units, credits = get_coin_units_or_free()
   (99 in free play), credit_count = get_credit_count(),
   lamps = last word written to 0x2a0 / 0x2a2. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "piu32.h"
#include "debug_hooks.h"
#include "io_emu.h"
#include "plat.h"
#include "vfs.h"
#include "autotest.h"

#define MAX_LINES 2048

static char **g_lines;
static int g_line_count;
static int g_pc;               /* next line to run */
static int g_wait_frames;      /* frames left in a wait or press */
static int g_press_input = -1; /* input to release when the press ends */
static int g_press_key = -1;   /* virtual key to post WM_KEYUP for when the press ends */

static int parse_key(const char *name)
{
  static const struct { const char *name; int vk; } names[] = {
    {"home",0x24}, {"pgup",0x21}, {"clear",0x0c}, {"end",0x23}, {"pgdn",0x22},
    {"esc",0x1b}, {"space",0x20}, {"enter",0x0d}};
  size_t i;
  char *end;
  long v;

  if (name[0] != '\0' && name[1] == '\0' && isalnum((unsigned char)name[0])) {
    return toupper((unsigned char)name[0]);
  }
  if ((name[0] == 'f' || name[0] == 'F') && isdigit((unsigned char)name[1])) {
    v = strtol(name + 1,&end,10);
    if (*end == '\0' && v >= 1 && v <= 12) return 0x70 + (int)v - 1;
  }
  for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
    if (strcmp(name,names[i].name) == 0) return names[i].vk;
  }
  v = strtol(name,&end,0);
  return (*end == '\0' && v > 0 && v < 256) ? (int)v : -1;
}
static int g_wait_scene = -1;  /* wait_scene target */
static int g_wait_scene_not;
static int g_wait_limit;       /* frames left before a wait_scene fails */
static long g_timeout_frame = -1;
static int g_state;            /* 0 not loaded, 1 running, 2 done */
static int g_coin_phase;       /* remaining coin presses * 2 */
static int g_coin_player;

/* ---- inputs ---- */

static const char *const g_panel_names[IO_PANEL_COUNT] = {"ul","ur","cn","dl","dr"};
static const char *const g_button_names[IO_BUTTON_COUNT] = {"test","service","clear","coin1","coin2"};

/* input id: 0-9 panels (player * 5 + panel), 10+ buttons */
static int parse_input(const char *name)
{
  int i;

  if ((name[0] == 'p') && (name[1] == '1' || name[1] == '2') && (name[2] == '.')) {
    for (i = 0; i < IO_PANEL_COUNT; i++) {
      if (strcmp(name + 3,g_panel_names[i]) == 0) {
        return (name[1] - '1') * IO_PANEL_COUNT + i;
      }
    }
  }
  for (i = 0; i < IO_BUTTON_COUNT; i++) {
    if (strcmp(name,g_button_names[i]) == 0) {
      return 10 + i;
    }
  }
  return -1;
}

static void set_input(int input,int down)
{
  if (input < 10) {
    io_emu_set_panel(input / IO_PANEL_COUNT,input % IO_PANEL_COUNT,down ? 0xf : 0);
  }
  else {
    io_emu_set_button(input - 10,down);
  }
}

/* ---- results ---- */

static void finish(int failed,const char *reason)
{
  VfsFile *f;   /* the result goes to the VFS user mount */

  io_emu_release_all();
  g_state = 2;
  f = vfs_open("/dev/autotest.result","w");
  if (f != NULL) {
    if (failed) {
      vfs_printf(f,"FAIL line %d: %s\n",g_pc,reason);
    }
    else {
      vfs_printf(f,"PASS\n");
    }
    vfs_close(f);
  }
  debug_log_printf("AUTOTEST %s%s%s (frame %u)\n",failed ? "FAIL: " : "PASS",
                   failed ? reason : "","",(unsigned)g_frame_count);
  exit(failed ? 1 : 0);
}

static void fail(const char *fmt,...)
{
  char reason[256];
  va_list args;

  va_start(args,fmt);
  vsnprintf(reason,sizeof(reason),fmt,args);
  va_end(args);
  finish(1,reason);
}

/* ---- variables ---- */

static int g_until_active;
static char g_until_var[32];
static char g_until_op[4];
static long g_until_value;
static int g_until_limit;


static int compare(long a,const char *op,long b)
{
  if (strcmp(op,"==") == 0) return a == b;
  if (strcmp(op,"!=") == 0) return a != b;
  if (strcmp(op,"&") == 0) return (a & b) != 0;
  if (strcmp(op,"!&") == 0) return (a & b) == 0;
  if (strcmp(op,"<") == 0) return a < b;
  if (strcmp(op,"<=") == 0) return a <= b;
  if (strcmp(op,">") == 0) return a > b;
  if (strcmp(op,">=") == 0) return a >= b;
  fail("bad operator '%s'",op);
  return 0;
}

static int read_var(const char *name,long *value)
{
  if (strcmp(name,"scene") == 0) *value = g_scene_state;
  else if (strcmp(name,"frame") == 0) *value = (long)g_frame_count;
  else if (strcmp(name,"coins") == 0) *value = g_coin_units;
  else if (strcmp(name,"credits") == 0) *value = get_coin_units_or_free();
  else if (strcmp(name,"credit_count") == 0) *value = get_credit_count();
  else if (strcmp(name,"p1_lamps") == 0) *value = io_emu_port_latch(0x2a0);
  else if (strcmp(name,"p2_lamps") == 0) *value = io_emu_port_latch(0x2a2);
  else if (strcmp(name,"p1_sensor") == 0) *value = (long)g_p1_sensor.all;
  else if (strcmp(name,"p2_sensor") == 0) *value = (long)g_p2_sensor.all;
  else if (strcmp(name,"input_held") == 0) *value = (long)g_input_held;
  else if (strcmp(name,"setup_page") == 0) *value = g_setup_page;
  else if (strcmp(name,"setup_cursor") == 0) *value = g_setup_cursor;
  else if (strcmp(name,"setup_main_cursor") == 0) *value = g_setup_main_cursor;
  else if (strcmp(name,"sound_song") == 0) *value = g_sound_test_song;
  else if (strcmp(name,"stage") == 0) *value = g_stage_number;
  else if (strcmp(name,"autoplay") == 0) *value = g_autoplay;
  else if (strcmp(name,"channel") == 0) *value = g_select_channel;
  else if (strcmp(name,"list_mode") == 0) *value = g_song_list_mode;
  else if (strcmp(name,"song_cursor") == 0) *value = g_song_list_cursor[g_song_list_mode];
  else if (strcmp(name,"song_count") == 0) *value = g_song_list_count;
  else if (strcmp(name,"song_number") == 0)
    *value = g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode])].song_number;
  else if (strcmp(name,"scene_timer") == 0) *value = get_scene_timer_ticks();
  else if (strcmp(name,"p1_gauge") == 0) *value = g_players[0].gauge;
  else if (strcmp(name,"p1_combo") == 0) *value = g_players[0].combo;
  else if (strcmp(name,"p1_miss_combo") == 0) *value = g_players[0].miss_combo;
  else if (strcmp(name,"p1_perfect") == 0) *value = g_players[0].perfect;
  else if (strcmp(name,"p1_miss") == 0) *value = g_players[0].miss;
  else if (strcmp(name,"p1_score") == 0) *value = (long)g_players[0].total_score;
  else if (strcmp(name,"sound_wave") == 0) *value = g_sound_test_wave;
  else if (strcmp(name,"p1_high_speed") == 0) *value = g_p1_high_speed;
  else if (strcmp(name,"p2_high_speed") == 0) *value = g_p2_high_speed;
  else if (strcmp(name,"game_flags") == 0) *value = (long)g_game_flags;
  else if (strcmp(name,"mode_flags") == 0) *value = (long)g_mode_flags;
  else if (strcmp(name,"p2_mode_flags") == 0) *value = (long)g_p2_mode_flags;
  else if (strcmp(name,"p2_gauge") == 0) *value = g_players[1].gauge;
  else if (strcmp(name,"p2_combo") == 0) *value = g_players[1].combo;
  else if (strcmp(name,"p2_perfect") == 0) *value = g_players[1].perfect;
  else if (strcmp(name,"p2_miss") == 0) *value = g_players[1].miss;
  else if (strcmp(name,"p2_score") == 0) *value = (long)g_players[1].total_score;
  else return 0;
  return 1;
}

static void dump(void)
{
  debug_log_printf("AUTOTEST stage %d channel %d list %d song #%d (cursor %d of %d) autoplay %d "
                   "p1 gauge %d combo %d miss_combo %d perfect %d miss %d score %u\n",
                   g_stage_number,g_select_channel,g_song_list_mode,
                   g_song_list[wrap_song_list_index(g_song_list_cursor[g_song_list_mode])].song_number,
                   g_song_list_cursor[g_song_list_mode],g_song_list_count,g_autoplay,
                   g_players[0].gauge,g_players[0].combo,g_players[0].miss_combo,
                   g_players[0].perfect,g_players[0].miss,(unsigned)g_players[0].total_score);
  debug_log_printf("AUTOTEST frame %u scene 0x%02x coins %d credits %d lamps %04x %04x "
                   "sensors %05x %05x held %06x\n",
                   (unsigned)g_frame_count,g_scene_state,g_coin_units,get_coin_units_or_free(),
                   io_emu_port_latch(0x2a0),io_emu_port_latch(0x2a2),(unsigned)g_p1_sensor.all,
                   (unsigned)g_p2_sensor.all,(unsigned)g_input_held);
  debug_log_printf("AUTOTEST game_flags %08x mode_flags %08x p2_mode_flags %08x "
                   "p2 gauge %d combo %d perfect %d miss %d score %u\n",
                   (unsigned)g_game_flags,(unsigned)g_mode_flags,(unsigned)g_p2_mode_flags,
                   g_players[1].gauge,g_players[1].combo,g_players[1].perfect,
                   g_players[1].miss,(unsigned)g_players[1].total_score);
}

/* ---- script ---- */

static void load(void)
{
  const char *path = plat_getenv("PIU_SCRIPT");
  char buf[512];
  char *text, *line, *next;
  FILE *f = NULL;

  g_state = 2;
  if (path == NULL) {
    return;
  }
  /* a VFS path (/dev/tests/x.piu); on desktop builds also a native path */
  text = vfs_load(path,NULL);
  if (text == NULL) {
    f = fopen(path,"r");
    if (f == NULL) {
      debug_log_printf("AUTOTEST cannot open %s\n",path);
      finish(1,"cannot open script");
      return;
    }
  }
  g_lines = calloc(MAX_LINES,sizeof(char *));
  for (line = text; ; line = next) {
    if (text != NULL) {
      if (line == NULL || g_line_count >= MAX_LINES) break;
      next = strchr(line,'\n');
      if (next != NULL) *next++ = '\0';
      snprintf(buf,sizeof(buf),"%s",line);
    }
    else if (g_line_count >= MAX_LINES || fgets(buf,sizeof(buf),f) == NULL) {
      break;
    }
    char *hash = strchr(buf,'#');
    if (hash != NULL) *hash = '\0';
    g_lines[g_line_count++] = _strdup(buf);
  }
  if (text != NULL) free(text);
  if (f != NULL) fclose(f);
  g_state = 1;
  debug_log_printf("AUTOTEST running %s (%d lines)\n",path,g_line_count);
}

static long number(const char *s,int *ok)
{
  char *end;
  long v = strtol(s,&end,0);
  *ok = (s[0] != '\0') && (*end == '\0');
  return v;
}

static void capture(const char *name)
{
  char from[32];
  char to[128];
  int n = g_screenshot_index % 1000;

  vfs_mkdir("/dev/cap");
  save_screenshot_tga();
  sprintf(from,"/dev/cap/pr_%03d.TGA",n);
  snprintf(to,sizeof(to),"/dev/cap/%s.TGA",name);
  vfs_remove(to);   /* captures are on the VFS user mount */
  vfs_rename(from,to);
  debug_log_printf("AUTOTEST capture %s (frame %u)\n",to,(unsigned)g_frame_count);
}

/* Runs one line. Returns 1 when the script must wait for later frames. */
static int run_line(char *line)
{
  char *argv[8];
  int argc = 0;
  int ok, ok2, input;
  char *tok;

  for (tok = strtok(line," \t\r\n"); tok != NULL && argc < 8; tok = strtok(NULL," \t\r\n")) {
    argv[argc++] = tok;
  }
  if (argc == 0) {
    return 0;
  }
  if (strcmp(argv[0],"wait") == 0 && argc == 2) {
    g_wait_frames = (int)number(argv[1],&ok);
    if (!ok) fail("bad number '%s'",argv[1]);
    return g_wait_frames > 0;
  }
  if ((strcmp(argv[0],"press") == 0 || strcmp(argv[0],"hold") == 0) && argc >= 2) {
    input = parse_input(argv[1]);
    if (input < 0) fail("unknown input '%s'",argv[1]);
    set_input(input,1);
    if (argv[0][0] == 'h') {
      return 0;
    }
    g_press_input = input;
    g_wait_frames = (argc >= 3) ? (int)number(argv[2],&ok) : 6;
    return 1;
  }
  if (strcmp(argv[0],"key") == 0 && argc >= 2) {
    g_press_key = parse_key(argv[1]);
    if (g_press_key < 0) fail("unknown key '%s'",argv[1]);
    plat_inject_key((unsigned)g_press_key,1);
    g_wait_frames = (argc >= 3) ? (int)number(argv[2],&ok) : 6;
    return 1;
  }
  if (strcmp(argv[0],"release") == 0 && argc == 2) {
    if (strcmp(argv[1],"all") == 0) {
      io_emu_release_all();
      return 0;
    }
    input = parse_input(argv[1]);
    if (input < 0) fail("unknown input '%s'",argv[1]);
    set_input(input,0);
    return 0;
  }
  if (strcmp(argv[0],"sensors") == 0 && argc == 4) {
    if (argv[1][0] != 'p' || (argv[1][1] != '1' && argv[1][1] != '2')) fail("bad player '%s'",argv[1]);
    for (input = 0; input < IO_PANEL_COUNT; input++) {
      if (strcmp(argv[2],g_panel_names[input]) == 0) break;
    }
    if (input == IO_PANEL_COUNT) fail("unknown panel '%s'",argv[2]);
    io_emu_set_panel(argv[1][1] - '1',input,(unsigned)number(argv[3],&ok));
    return 0;
  }
  if (strcmp(argv[0],"coin") == 0) {
    g_coin_player = (argc >= 2 && strcmp(argv[1],"2") == 0) ? 1 : 0;
    g_coin_phase = 2 * ((argc >= 3) ? (int)number(argv[2],&ok) : 1);
    return 1;
  }
  if ((strcmp(argv[0],"wait_scene") == 0 || strcmp(argv[0],"wait_scene_not") == 0) && argc >= 2) {
    g_wait_scene = (int)number(argv[1],&ok);
    if (!ok) fail("bad scene '%s'",argv[1]);
    g_wait_scene_not = (argv[0][10] == '_');
    g_wait_limit = (argc >= 3) ? (int)number(argv[2],&ok2) : 3600;
    return 1;
  }
  if (strcmp(argv[0],"wait_until") == 0 && argc >= 4) {
    long a;
    if (!read_var(argv[1],&a)) fail("unknown variable '%s'",argv[1]);
    snprintf(g_until_var,sizeof(g_until_var),"%s",argv[1]);
    snprintf(g_until_op,sizeof(g_until_op),"%s",argv[2]);
    g_until_value = number(argv[3],&ok);
    if (!ok) fail("bad number '%s'",argv[3]);
    g_until_limit = (argc >= 5) ? (int)number(argv[4],&ok2) : 3600;
    g_until_active = 1;
    return 1;
  }
  if (strcmp(argv[0],"expect") == 0 && argc == 4) {
    long a, b;
    if (!read_var(argv[1],&a)) fail("unknown variable '%s'",argv[1]);
    b = number(argv[3],&ok);
    if (!ok) fail("bad number '%s'",argv[3]);
    if (!compare(a,argv[2],b)) fail("expected %s %s %s, got %ld",argv[1],argv[2],argv[3],a);
    debug_log_printf("AUTOTEST ok: %s %s %s\n",argv[1],argv[2],argv[3]);
    return 0;
  }
  if (strcmp(argv[0],"capture") == 0 && argc == 2) {
    capture(argv[1]);
    return 0;
  }
  if (strcmp(argv[0],"dump") == 0) {
    dump();
    return 0;
  }
  if (strcmp(argv[0],"console") == 0 && argc >= 2) {
    char text[256] = "";
    int i;
    for (i = 1; i < argc; i++) {
      strncat(text,argv[i],sizeof(text) - strlen(text) - 2);
      if (i + 1 < argc) strncat(text," ",sizeof(text) - strlen(text) - 1);
    }
    debug_log_printf("AUTOTEST console: %s\n",text);
    console_execute_command(text);
    return 0;
  }
  if (strcmp(argv[0],"log") == 0) {
    char text[512] = "";
    int i;
    for (i = 1; i < argc; i++) {
      strncat(text,argv[i],sizeof(text) - strlen(text) - 2);
      strncat(text," ",sizeof(text) - strlen(text) - 1);
    }
    debug_log_printf("AUTOTEST log: %s\n",text);
    return 0;
  }
  if (strcmp(argv[0],"timeout") == 0 && argc == 2) {
    g_timeout_frame = number(argv[1],&ok);
    return 0;
  }
  if (strcmp(argv[0],"quit") == 0) {
    finish(0,"");
    return 1;
  }
  fail("unknown command '%s'",argv[0]);
  return 1;
}

static int scene_matches(void)
{
  return g_wait_scene_not ? (g_scene_state != g_wait_scene) : (g_scene_state == g_wait_scene);
}

void autotest_frame(void)
{
  static int calls;

  if (g_state == 0) {
    load();
  }
  if (g_state == 1 && ++calls == 2) {
    /* the first frame's SwapBuffers returned; tools/run_test.sh watches for this */
    debug_log_printf("AUTOTEST started\n");
  }
  if (g_state == 1) {   /* every scene change goes to the log */
    static int last_scene = -1;
    if (g_scene_state != last_scene) {
      debug_log_printf("AUTOTEST - scene 0x%02x (frame %u, %lu ms)\n",g_scene_state,
                       (unsigned)g_frame_count,(unsigned long)plat_ticks_ms());
      last_scene = g_scene_state;
    }
  }
  if (g_state != 1) {
    return;
  }
  if (g_timeout_frame >= 0 && (long)g_frame_count > g_timeout_frame) {
    fail("timeout at frame %u",(unsigned)g_frame_count);
  }
  /* an operation in progress */
  if (g_coin_phase > 0) {
    /* even phase: coin down for 6 frames; odd: up for 20 (the debounce) */
    if (g_wait_frames == 0) {
      int down = (g_coin_phase % 2) == 0;
      io_emu_set_button(g_coin_player ? IO_BUTTON_COIN2 : IO_BUTTON_COIN1,down);
      g_wait_frames = down ? 6 : 20;
      g_coin_phase--;
    }
    g_wait_frames--;
    if (g_coin_phase > 0 || g_wait_frames > 0) {
      return;
    }
  }
  if (g_wait_scene >= 0) {
    if (!scene_matches()) {
      if (--g_wait_limit <= 0) {
        fail("scene still 0x%02x waiting for %s0x%02x",g_scene_state,
             g_wait_scene_not ? "not " : "",g_wait_scene);
      }
      return;
    }
    debug_log_printf("AUTOTEST scene 0x%02x at frame %u\n",g_scene_state,(unsigned)g_frame_count);
    g_wait_scene = -1;
  }
  if (g_until_active) {
    long a;
    read_var(g_until_var,&a);
    if (!compare(a,g_until_op,g_until_value)) {
      if (--g_until_limit <= 0) {
        fail("%s still %ld waiting for %s %ld",g_until_var,a,g_until_op,g_until_value);
      }
      return;
    }
    debug_log_printf("AUTOTEST %s %s %ld at frame %u\n",g_until_var,g_until_op,g_until_value,
                     (unsigned)g_frame_count);
    g_until_active = 0;
  }
  if (g_wait_frames > 0) {
    if (--g_wait_frames > 0) {
      return;
    }
    if (g_press_key >= 0) {
      plat_inject_key((unsigned)g_press_key,0);
      g_press_key = -1;
    }
    if (g_press_input >= 0) {
      set_input(g_press_input,0);
      g_press_input = -1;
    }
  }
  while (g_state == 1 && g_pc < g_line_count) {
    char *line = g_lines[g_pc++];
    if (run_line(line)) {
      return;
    }
  }
  if (g_state == 1 && g_pc >= g_line_count) {
    finish(0,"");
  }
}
