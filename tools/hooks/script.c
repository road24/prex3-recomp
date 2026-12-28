/* script.c: scenario scripts and screenshots for automated runs.

   PIU_SCRIPT=<file> runs a script against the game, one step per frame (per SwapBuffers
   call of the EXE). The format is the port's (src/game/autotest.c, the .piu files in tests/); inputs go
   through the emulated I/O board, so the game reads them as it reads the cabinet.

   One command per line; '#' starts a comment. Numbers are decimal or 0x hex.
   Inputs: p1.ul p1.ur p1.cn p1.dl p1.dr (and p2.*), test service clear coin1 coin2.

     wait N                   let N frames pass
     wait_ms N                let N milliseconds pass                       (hook only)
     press INPUT [N]          hold INPUT for N frames (default 6), then release
     hold INPUT               press and keep holding
     release INPUT|all        release
     sensors P PANEL MASK     set a panel's 4 sensors (bit n = scan phase n)
     coin [1|2] [COUNT]       insert coins (press 6 frames, release 20)
     key KEY [N]              key down, key up N frames later (default 6): WM_KEYDOWN and
                              WM_KEYUP are posted to the game window, and the key presses
                              the pad or switch it is mapped to (keys.c); KEY is a letter or
                              digit, home pgup clear end pgdn esc space enter, f1-f12, or a
                              virtual-key number
     wait_scene S [N]         wait until variable "scene" is S (fail after N frames, default 3600)
     wait_scene_not S [N]     wait until it is not S
     expect VAR OP VALUE      fail unless true; OP: == != < <= > >= & !&
     wait_until VAR OP VALUE [N]  wait until the comparison holds (fail after N frames)
     capture NAME             screenshot of the frame about to be shown, to cap\NAME.TGA
     dump                     log every known variable
     log TEXT                 write TEXT to the hook log
     timeout N                fail if the script is still running after frame N
     quit                     end the run: PASS unless something failed

   console: only "console /autoplay" (toggles the 'autoplay' symbol, like cmd_autoplay).

   Variables. The hook knows no address of the EXE, so only these are built in:
     frame (SwapBuffers calls), ms, p1_lamps / p2_lamps (last word written to 0x2a0 /
     0x2a2), post (last POST code)
   Game variables (scene, coins, stage, ...) come from a symbol file, PIU_SYMBOLS=<file>,
   with lines "name = 0xADDRESS [u8|u16|u32|i8|i16|i32]" (default i32). symbols/original.sym
   has the addresses of the original PIU32.EXE; a relinked EXE needs its own, from its map
   file. A variable without a symbol makes the command fail, it is never guessed.

   The result goes to the hook log and to autotest.result next to the EXE ("PASS" or
   "FAIL line N: reason"), and the process exits with code 0 or 1.

   PIU_AUTOCAPTURE=N also saves cap\auto_NNNNNN.TGA every N frames (with or without a
   script). */
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hook.h"

#define MAX_LINES 2048

static char **g_lines;
static int g_line_count;
static int g_pc;               /* next line to run */
static int g_wait_frames;      /* frames left in a wait or press */
static DWORD g_wait_until_ms;  /* wait_ms deadline (hook_ms), 0 when none */
static int g_press_input = -1; /* input to release when the press ends */
static int g_press_key = -1;   /* virtual key to post WM_KEYUP for when the press ends */
static int g_wait_scene = -1;  /* wait_scene target */
static int g_wait_scene_not;
static int g_wait_limit;       /* frames left before a wait_scene fails */
static long g_timeout_frame = -1;
static int g_state;            /* 0 no script, 1 running, 2 done */
static int g_coin_phase;       /* remaining coin presses * 2 */
static int g_coin_player;
static int g_autocapture;
static HDC g_dc;

static int g_until_active;
static char g_until_var[40];
static char g_until_op[4];
static long g_until_value;
static int g_until_limit;

/* ---- symbols ---- */

#define MAX_SYMBOLS 128
static struct { char name[40]; uintptr_t address; int size; int is_signed; } g_symbols[MAX_SYMBOLS];
static int g_symbol_count;

static void load_symbols(void)
{
  const char *path = cfg_get("PIU_SYMBOLS");
  char line[256], name[40], type[16];
  unsigned long address;
  FILE *f;

  if (path == NULL) {
    return;
  }
  f = fopen(path,"r");
  if (f == NULL) {
    hook_log("script: cannot open the symbol file %s\n",path);
    return;
  }
  while (g_symbol_count < MAX_SYMBOLS && fgets(line,sizeof(line),f) != NULL) {
    char *hash = strchr(line,'#');
    int n;

    if (hash != NULL) *hash = '\0';
    type[0] = '\0';
    n = sscanf(line," %39[A-Za-z0-9_.] = %li %15s",name,(long *)&address,type);
    if (n < 2) {
      continue;
    }
    lstrcpynA(g_symbols[g_symbol_count].name,name,sizeof(g_symbols[0].name));
    g_symbols[g_symbol_count].address = address;
    g_symbols[g_symbol_count].is_signed = (type[0] != 'u');
    g_symbols[g_symbol_count].size = (strstr(type,"8") != NULL) ? 1 : (strstr(type,"16") != NULL) ? 2 : 4;
    g_symbol_count++;
  }
  fclose(f);
  hook_log("script: %d symbols from %s\n",g_symbol_count,path);
}

static int read_symbol(int i,long *value)
{
  const void *p = (const void *)g_symbols[i].address;
  int s = g_symbols[i].is_signed;

  if (IsBadReadPtr(p,g_symbols[i].size)) {
    return 0;
  }
  switch (g_symbols[i].size) {
  case 1: *value = s ? (long)*(const int8_t *)p : (long)*(const uint8_t *)p; break;
  case 2: *value = s ? (long)*(const int16_t *)p : (long)*(const uint16_t *)p; break;
  default: *value = s ? (long)*(const int32_t *)p : (long)*(const uint32_t *)p; break;
  }
  return 1;
}

static int sym_addr(const char *name,long *address)
{
  int i;
  for (i = 0; i < g_symbol_count; i++) {
    if (strcmp(g_symbols[i].name,name) == 0) {
      *address = (long)g_symbols[i].address;
      return 1;
    }
  }
  return 0;
}

static int read_sym_raw(const char *name,long *value)
{
  int i;
  for (i = 0; i < g_symbol_count; i++) {
    if (strcmp(g_symbols[i].name,name) == 0) {
      return read_symbol(i,value);
    }
  }
  return 0;
}

static int read_var(const char *name,long *value)
{
  int i;

  /* a symbol wins, so "frame" can be the game's own counter when the file has it */
  for (i = 0; i < g_symbol_count; i++) {
    if (strcmp(g_symbols[i].name,name) == 0) {
      return read_symbol(i,value);
    }
  }
  if (strcmp(name,"credits") == 0 || strcmp(name,"credit_count") == 0) {
    /* get_coin_units_or_free / get_credit_count: free play (coins per credit 0, or event mode) reads 99 */
    long coin1,event,units;
    if (!read_sym_raw("_coin1",&coin1) || !read_sym_raw("_event",&event) || !read_sym_raw("_coin_units",&units)) return 0;
    if (coin1 == 0 || event == 1) *value = 99;
    else *value = (name[6] == 's') ? units : units / coin1;
    return 1;
  }
  if (strcmp(name,"song_cursor") == 0 || strcmp(name,"song_number") == 0) {
    /* g_song_list_cursor[g_song_list_mode]; the song number is StageSlot.song_number of the wrapped index */
    long mode,count,cur,base,list;
    if (!read_sym_raw("list_mode",&mode) || !sym_addr("_cursors",&base) || !read_sym_raw("song_count",&count)) return 0;
    if (mode < 0 || mode > 6 || IsBadReadPtr((const void *)(base + 4 * mode),4)) return 0;
    cur = *(const int32_t *)(base + 4 * mode);
    if (name[5] == 'c') { *value = cur; return 1; }
    if (!sym_addr("_list",&list)) return 0;
    if (cur < 0) cur += count;
    if (cur >= count) cur -= count;
    if (cur < 0 || IsBadReadPtr((const void *)(list + 4 * cur + 2),2)) return 0;
    *value = *(const int16_t *)(list + 4 * cur + 2);
    return 1;
  }
  if (strcmp(name,"frame") == 0) *value = (long)g_frames;
  else if (strcmp(name,"ms") == 0) *value = (long)hook_ms();
  else if (strcmp(name,"p1_lamps") == 0) *value = io_board_latch(0x2a0);
  else if (strcmp(name,"p2_lamps") == 0) *value = io_board_latch(0x2a2);
  else if (strcmp(name,"post") == 0) *value = io_board_latch(0x80) & 0xff;
  else return 0;
  return 1;
}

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
    io_board_set_panel(input / IO_PANEL_COUNT,input % IO_PANEL_COUNT,down ? 0xf : 0);
  }
  else {
    io_board_set_button(input - 10,down);
  }
}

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

static void inject_key(int vk,int down)
{
  UINT scan = MapVirtualKeyA((UINT)vk,0);

  keys_script_set((unsigned)vk,down);
  if (g_game_hwnd != NULL) {
    PostMessageA(g_game_hwnd,down ? WM_KEYDOWN : WM_KEYUP,(WPARAM)vk,
                 (LPARAM)(1 | (scan << 16) | (down ? 0 : 0xc0000000u)));
  }
}

/* ---- screenshots ---- */

#define GL_VIEWPORT        0x0BA2
#define GL_PACK_ALIGNMENT  0x0D05
#define GL_BGR_EXT         0x80E0
#define GL_UNSIGNED_BYTE   0x1401
#define GL_BACK            0x0405
#define GL_READ_BUFFER     0x0C02

/* Reads the back buffer (called just before the swap, on the game's GL thread) into a
   24-bit TGA under cap\ next to the EXE. */
static int capture(const char *name)
{
  HMODULE gl = GetModuleHandleA("OPENGL32.dll");
  void (WINAPI *get_integerv)(unsigned,int *);
  void (WINAPI *pixel_storei)(unsigned,int);
  void (WINAPI *read_buffer)(unsigned);
  void (WINAPI *read_pixels)(int,int,int,int,unsigned,unsigned,void *);
  int viewport[4] = {0,0,0,0};
  int align = 4, old_read = GL_BACK;
  char path[MAX_PATH + 64];
  uint8_t header[18];
  uint8_t *pixels;
  RECT rc;
  FILE *f;
  int w, h;

  if (gl == NULL) {
    return 0;
  }
  get_integerv = (void *)GetProcAddress(gl,"glGetIntegerv");
  pixel_storei = (void *)GetProcAddress(gl,"glPixelStorei");
  read_buffer = (void *)GetProcAddress(gl,"glReadBuffer");
  read_pixels = (void *)GetProcAddress(gl,"glReadPixels");
  if (get_integerv == NULL || pixel_storei == NULL || read_pixels == NULL || read_buffer == NULL) {
    return 0;
  }
  /* the whole client area, not the game's current viewport */
  if (g_game_hwnd != NULL && GetClientRect(g_game_hwnd,&rc) && rc.right > 0 && rc.bottom > 0) {
    w = rc.right;
    h = rc.bottom;
  }
  else {
    get_integerv(GL_VIEWPORT,viewport);
    w = viewport[2];
    h = viewport[3];
  }
  if (w <= 0 || h <= 0 || w > 8192 || h > 8192) {
    return 0;
  }
  pixels = malloc((size_t)w * h * 3);
  if (pixels == NULL) {
    return 0;
  }
  get_integerv(GL_PACK_ALIGNMENT,&align);
  get_integerv(GL_READ_BUFFER,&old_read);
  pixel_storei(GL_PACK_ALIGNMENT,1);
  read_buffer(GL_BACK);
  read_pixels(0,0,w,h,GL_BGR_EXT,GL_UNSIGNED_BYTE,pixels);
  read_buffer((unsigned)old_read);
  pixel_storei(GL_PACK_ALIGNMENT,align);

  cfg_exe_path(path,sizeof(path),"cap");
  CreateDirectoryA(path,NULL);
  snprintf(path + strlen(path),sizeof(path) - strlen(path),"\\%s.TGA",name);
  f = fopen(path,"wb");
  if (f != NULL) {
    memset(header,0,sizeof(header));
    header[2] = 2;                       /* uncompressed true colour */
    header[12] = (uint8_t)w; header[13] = (uint8_t)(w >> 8);
    header[14] = (uint8_t)h; header[15] = (uint8_t)(h >> 8);
    header[16] = 24;                     /* bottom-up, like GL */
    fwrite(header,1,sizeof(header),f);
    fwrite(pixels,3,(size_t)w * h,f);
    fclose(f);
    hook_log("script: capture %s (%dx%d, frame %ld)\n",path,w,h,(long)g_frames);
  }
  else {
    hook_log("script: cannot write %s\n",path);
  }
  free(pixels);
  return f != NULL;
}

/* ---- results ---- */

static void finish(int failed,const char *reason)
{
  char path[MAX_PATH + 32];
  FILE *f;

  io_board_release_all();
  g_state = 2;
  cfg_exe_path(path,sizeof(path),"autotest.result");
  f = fopen(path,"w");
  if (f != NULL) {
    if (failed) {
      fprintf(f,"FAIL line %d: %s\n",g_pc,reason);
    }
    else {
      fprintf(f,"PASS\n");
    }
    fclose(f);
  }
  hook_log("AUTOTEST %s%s (line %d, frame %ld)\n",failed ? "FAIL: " : "PASS",failed ? reason : "",
           g_pc,(long)g_frames);
  io_board_log_stats("script end");
  ExitProcess(failed ? 1 : 0);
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

static void dump(void)
{
  char line[2048];
  long v;
  int i, n;

  n = snprintf(line,sizeof(line),"AUTOTEST dump: frame %ld ms %lu lamps %04x %04x post %02x",
               (long)g_frames,(unsigned long)hook_ms(),io_board_latch(0x2a0),io_board_latch(0x2a2),
               io_board_latch(0x80) & 0xff);
  for (i = 0; i < g_symbol_count && n < (int)sizeof(line) - 64; i++) {
    if (read_symbol(i,&v)) {
      n += snprintf(line + n,sizeof(line) - n," %s=%ld",g_symbols[i].name,v);
    }
  }
  hook_log("%s\n",line);
}

/* ---- script ---- */

static void load(const char *path)
{
  char buf[512];
  FILE *f = fopen(path,"r");

  if (f == NULL) {
    hook_log("script: cannot open %s\n",path);
    g_state = 1;
    finish(1,"cannot open script");
    return;
  }
  g_lines = calloc(MAX_LINES,sizeof(char *));
  while (g_line_count < MAX_LINES && fgets(buf,sizeof(buf),f) != NULL) {
    char *hash = strchr(buf,'#');
    if (hash != NULL) *hash = '\0';
    g_lines[g_line_count++] = _strdup(buf);
  }
  fclose(f);
  g_state = 1;
  hook_log("script: running %s (%d lines)\n",path,g_line_count);
}

static long number(const char *s,int *ok)
{
  char *end;
  long v = strtol(s,&end,0);
  *ok = (s[0] != '\0') && (*end == '\0');
  return v;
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
  if (strcmp(argv[0],"wait_ms") == 0 && argc == 2) {
    g_wait_until_ms = hook_ms() + (DWORD)number(argv[1],&ok);
    if (!ok) fail("bad number '%s'",argv[1]);
    if (g_wait_until_ms == 0) g_wait_until_ms = 1;
    return 1;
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
    inject_key(g_press_key,1);
    g_wait_frames = (argc >= 3) ? (int)number(argv[2],&ok) : 6;
    return 1;
  }
  if (strcmp(argv[0],"release") == 0 && argc == 2) {
    if (strcmp(argv[1],"all") == 0) {
      io_board_release_all();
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
    io_board_set_panel(argv[1][1] - '1',input,(unsigned)number(argv[3],&ok));
    return 0;
  }
  if (strcmp(argv[0],"coin") == 0) {
    g_coin_player = (argc >= 2 && strcmp(argv[1],"2") == 0) ? 1 : 0;
    g_coin_phase = 2 * ((argc >= 3) ? (int)number(argv[2],&ok) : 1);
    return 1;
  }
  if ((strcmp(argv[0],"wait_scene") == 0 || strcmp(argv[0],"wait_scene_not") == 0) && argc >= 2) {
    long scene;
    if (!read_var("scene",&scene)) {
      fail("%s needs the variable 'scene' (PIU_SYMBOLS)",argv[0]);
    }
    g_wait_scene = (int)number(argv[1],&ok);
    if (!ok) fail("bad scene '%s'",argv[1]);
    g_wait_scene_not = (argv[0][10] == '_');
    g_wait_limit = (argc >= 3) ? (int)number(argv[2],&ok2) : 3600;
    return 1;
  }
  if (strcmp(argv[0],"wait_until") == 0 && argc >= 4) {
    long a;
    if (!read_var(argv[1],&a)) fail("unknown variable '%s' (PIU_SYMBOLS)",argv[1]);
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
    if (!read_var(argv[1],&a)) fail("unknown variable '%s' (PIU_SYMBOLS)",argv[1]);
    b = number(argv[3],&ok);
    if (!ok) fail("bad number '%s'",argv[3]);
    if (!compare(a,argv[2],b)) fail("expected %s %s %s, got %ld",argv[1],argv[2],argv[3],a);
    hook_log("AUTOTEST ok: %s %s %s\n",argv[1],argv[2],argv[3]);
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
  if (strcmp(argv[0],"log") == 0) {
    char text[512] = "";
    int i;
    for (i = 1; i < argc; i++) {
      strncat(text,argv[i],sizeof(text) - strlen(text) - 2);
      strncat(text," ",sizeof(text) - strlen(text) - 1);
    }
    hook_log("AUTOTEST log: %s\n",text);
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
  if (strcmp(argv[0],"console") == 0) {
    /* the game's console_execute_command is not called (no addresses in the hook); the only command the scenarios use,
       /autoplay, is cmd_autoplay: g_autoplay = (g_autoplay == 0), done on the symbol "autoplay" */
    long addr;
    if (argc >= 2 && strcmp(argv[1],"/autoplay") == 0 && sym_addr("autoplay",&addr) && !IsBadWritePtr((void *)addr,1)) {
      *(uint8_t *)addr = (*(uint8_t *)addr == 0);
      return 0;
    }
    fail("'console %s' is not available in the hook (only /autoplay, through the 'autoplay' symbol)",argc >= 2 ? argv[1] : "");
  }
  fail("unknown command '%s'",argv[0]);
  return 1;
}

static int scene_now(void)
{
  long scene = -1;

  read_var("scene",&scene);
  return (int)scene;
}

int script_active(void)
{
  return g_state == 1;
}

void script_init(void)
{
  const char *path = cfg_get("PIU_SCRIPT");

  g_autocapture = cfg_int("PIU_AUTOCAPTURE",0);
  load_symbols();
  if (path != NULL) {
    load(path);
  }
}

void script_frame(HDC dc)
{
  static int last_scene = -2;
  long scene;

  g_dc = dc;
  if (g_autocapture > 0 && (g_frames % g_autocapture) == 0) {
    char name[32];
    snprintf(name,sizeof(name),"auto_%06ld",(long)g_frames);
    capture(name);
  }
  /* every scene change goes to the log, when the symbol file names the variable */
  if (g_symbol_count > 0 && read_var("scene",&scene) && (int)scene != last_scene) {
    hook_log("scene 0x%02x (frame %ld)\n",(int)scene,(long)g_frames);
    last_scene = (int)scene;
  }
  if (g_state != 1) {
    return;
  }
  if (g_timeout_frame >= 0 && (long)g_frames > g_timeout_frame) {
    fail("timeout at frame %ld",(long)g_frames);
  }
  /* an operation in progress */
  if (g_coin_phase > 0) {
    /* even phase: coin down for 6 frames; odd: up for 20 (the debounce) */
    if (g_wait_frames == 0) {
      int down = (g_coin_phase % 2) == 0;
      io_board_set_button(g_coin_player ? IO_BUTTON_COIN2 : IO_BUTTON_COIN1,down);
      g_wait_frames = down ? 6 : 20;
      g_coin_phase--;
    }
    g_wait_frames--;
    if (g_coin_phase > 0 || g_wait_frames > 0) {
      return;
    }
  }
  if (g_wait_until_ms != 0) {
    if ((LONG)(hook_ms() - g_wait_until_ms) < 0) {
      return;
    }
    g_wait_until_ms = 0;
  }
  if (g_wait_scene >= 0) {
    int now = scene_now();
    if (g_wait_scene_not ? (now == g_wait_scene) : (now != g_wait_scene)) {
      if (--g_wait_limit <= 0) {
        fail("scene still 0x%02x waiting for %s0x%02x",now,g_wait_scene_not ? "not " : "",g_wait_scene);
      }
      return;
    }
    hook_log("AUTOTEST scene 0x%02x at frame %ld\n",now,(long)g_frames);
    g_wait_scene = -1;
  }
  if (g_until_active) {
    long a = 0;
    read_var(g_until_var,&a);
    if (!compare(a,g_until_op,g_until_value)) {
      if (--g_until_limit <= 0) {
        fail("%s still %ld waiting for %s %ld",g_until_var,a,g_until_op,g_until_value);
      }
      return;
    }
    hook_log("AUTOTEST %s %s %ld at frame %ld\n",g_until_var,g_until_op,g_until_value,(long)g_frames);
    g_until_active = 0;
  }
  if (g_wait_frames > 0) {
    if (--g_wait_frames > 0) {
      return;
    }
    if (g_press_key >= 0) {
      inject_key(g_press_key,0);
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
