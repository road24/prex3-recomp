/* keys.c: keyboard play.

   The same keys as the port (src/game/io_emu.c, io_emu_key), which are the ones the
   original's window procedure already decodes into its unused keyboard arrays:
     P1  Q E S Z C                 = UL UR CN DL DR
     P2  numpad 7 9 5 1 3          = UL UR CN DL DR  (Home PgUp Clear End PgDn without NumLock)
     F5 / F6                       = coin 1 / coin 2
   and, added here because a cabinet has them on switches inside the coin door:
     F1 TEST, F2 SERVICE, F3 CLEAR
   (andamiro_mk5's keyboardio.c had a separate map, enabled by PIUIO_KEY, read by a busy
   thread; here the keys are sampled when the game reads the pad ports, at most once per
   millisecond, and only while a window of the game has the keyboard focus.)

   PIU_HOOK_KEYS=0 turns the keyboard off. */
#include <string.h>

#include "hook.h"

static const struct { uint8_t vk, player, panel; } g_key_map[] = {
  {'Q',0,IO_PANEL_UL}, {'E',0,IO_PANEL_UR}, {'S',0,IO_PANEL_CN},
  {'Z',0,IO_PANEL_DL}, {'C',0,IO_PANEL_DR},
  {0x24,1,IO_PANEL_UL}, {0x21,1,IO_PANEL_UR}, {0x0c,1,IO_PANEL_CN},   /* Home PgUp Clear */
  {0x23,1,IO_PANEL_DL}, {0x22,1,IO_PANEL_DR},                         /* End PgDn */
  {0x67,1,IO_PANEL_UL}, {0x69,1,IO_PANEL_UR}, {0x65,1,IO_PANEL_CN},   /* numpad 7 9 5 */
  {0x61,1,IO_PANEL_DL}, {0x63,1,IO_PANEL_DR},                         /* numpad 1 3 */
};

static const struct { uint8_t vk, button; } g_button_map[] = {
  {0x70,IO_BUTTON_TEST}, {0x71,IO_BUTTON_SERVICE}, {0x72,IO_BUTTON_CLEAR},   /* F1 F2 F3 */
  {0x74,IO_BUTTON_COIN1}, {0x75,IO_BUTTON_COIN2},                           /* F5 F6 */
};

static int g_enabled;
static DWORD g_last_tick;
static int g_logged;
static uint8_t g_script_keys[256];   /* keys held by a script's "key" command */
static int g_force;

/* A script's "key" command: the key is also posted to the game window (script.c); here it
   presses the pad or switch it is mapped to, focus or not. */
void keys_script_set(unsigned vk,int down)
{
  if (vk < 256) {
    g_script_keys[vk] = (uint8_t)(down != 0);
    g_force = 1;
  }
}

static int key_down(unsigned vk,int focus)
{
  return g_script_keys[vk] || (focus && (GetAsyncKeyState((int)vk) & 0x8000));
}

void keys_init(void)
{
  g_enabled = cfg_int("PIU_HOOK_KEYS",1);
  g_last_tick = timeGetTime() - 1;
}

static int game_has_focus(void)
{
  HWND fg = GetForegroundWindow();
  DWORD pid = 0;

  if (fg == NULL) {
    return 0;
  }
  GetWindowThreadProcessId(fg,&pid);
  return pid == GetCurrentProcessId();
}

void keys_poll(uint8_t panels[2][IO_PANEL_COUNT],uint8_t buttons[IO_BUTTON_COUNT])
{
  DWORD now;
  size_t i;
  int any = 0;
  int focus;

  if (!g_enabled) {
    return;
  }
  now = timeGetTime();
  if (now == g_last_tick && !g_force) {
    return;
  }
  g_last_tick = now;
  g_force = 0;
  memset(panels,0,2 * IO_PANEL_COUNT);
  memset(buttons,0,IO_BUTTON_COUNT);
  focus = game_has_focus();
  for (i = 0; i < sizeof(g_key_map) / sizeof(g_key_map[0]); i++) {
    if (key_down(g_key_map[i].vk,focus)) {
      panels[g_key_map[i].player][g_key_map[i].panel] = 1;
      any = 1;
    }
  }
  for (i = 0; i < sizeof(g_button_map) / sizeof(g_button_map[0]); i++) {
    if (key_down(g_button_map[i].vk,focus)) {
      buttons[g_button_map[i].button] = 1;
      any = 1;
    }
  }
  if (any && !g_logged) {
    g_logged = 1;
    hook_log("keys: first keyboard input seen (frame %ld)\n",(long)g_frames);
  }
}
