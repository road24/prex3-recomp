/* plat_input_switch.c: Nintendo Switch controllers to the I/O board
   (multiplatform-support.md section 8; user decisions 2026-10-07), one
   controller per player (SDL's player index), buttons by their Switch label:
     every screen  Minus = TEST, Plus = SERVICE (SERVICE adds a credit, so no
                   coin button)
     menus         L = up-left, R = up-right, ZL = down-left, ZR = down-right,
                   Y and D-pad right = center
     gameplay      as menus, plus D-pad up = up-left, D-pad left and down =
                   down-left, X = up-right, A and B = down-right
   Several controls can press the same pad; a pad is down while any of its
   controls is held. ZL/ZR are trigger axes in SDL's game controller API; past
   half travel they count as pressed.
   The Switch's SDL reports the face buttons by position on an Xbox layout
   (found on the console: SDL's X is the button labeled Y), so the labels
   below name SDL's buttons at those positions. */
#include <SDL.h>

#include "plat.h"

#define TRIGGER_DOWN 16384
#define HELD_ZL (1u << SDL_CONTROLLER_BUTTON_MAX)
#define HELD_ZR (2u << SDL_CONTROLLER_BUTTON_MAX)
#define BIT(b) (1u << SDL_CONTROLLER_BUTTON_##b)
#define LABEL_A BIT(B)   /* right */
#define LABEL_B BIT(A)   /* bottom */
#define LABEL_X BIT(Y)   /* top */
#define LABEL_Y BIT(X)   /* left */

/* the controls of each pad (PLAT_PANEL_* order), per context */
static const unsigned menu_panels[5] = {
  BIT(LEFTSHOULDER),                            /* up-left */
  BIT(RIGHTSHOULDER),                           /* up-right */
  LABEL_Y | BIT(DPAD_RIGHT),                    /* center */
  HELD_ZL,                                      /* down-left */
  HELD_ZR                                       /* down-right */
};
static const unsigned gameplay_panels[5] = {
  BIT(LEFTSHOULDER) | BIT(DPAD_UP),
  BIT(RIGHTSHOULDER) | LABEL_X,
  LABEL_Y | BIT(DPAD_RIGHT),
  HELD_ZL | BIT(DPAD_LEFT) | BIT(DPAD_DOWN),
  HELD_ZR | LABEL_A | LABEL_B
};
static const unsigned button_controls[2] = {
  BIT(BACK),                                    /* PLAT_BUTTON_TEST: Minus */
  BIT(START)                                    /* PLAT_BUTTON_SERVICE: Plus */
};

static unsigned g_held[2];        /* held controls per player */
static unsigned g_panels_sent[2]; /* pad bits last delivered per player */
static unsigned g_buttons_sent;   /* button bits last delivered */
static int g_context = PLAT_INPUT_MENU;

void plat_input_event(const void *event,int player)
{
  const SDL_Event *e = event;
  unsigned *held = &g_held[player & 1];
  unsigned bit;

  if (e->type == SDL_CONTROLLERAXISMOTION) {
    if (e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT) bit = HELD_ZL;
    else if (e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) bit = HELD_ZR;
    else return;
    if (e->caxis.value > TRIGGER_DOWN) *held |= bit;
    else *held &= ~bit;
    return;
  }
  if (e->cbutton.button >= SDL_CONTROLLER_BUTTON_MAX) return;
  bit = 1u << e->cbutton.button;
  if (e->type == SDL_CONTROLLERBUTTONDOWN) *held |= bit;
  else *held &= ~bit;
}

void plat_input_set_context(int context)
{
  g_context = context;
}

void plat_input_sync(plat_event_handler handler)
{
  const unsigned *panels = g_context == PLAT_INPUT_GAMEPLAY ? gameplay_panels : menu_panels;
  unsigned buttons = 0, now, changed;
  int player, i;

  for (player = 0; player < 2; player++) {
    now = 0;
    for (i = 0; i < 5; i++) {
      if (g_held[player] & panels[i]) now |= 1u << i;
    }
    changed = now ^ g_panels_sent[player];
    for (i = 0; i < 5; i++) {
      if (changed & (1u << i)) {
        handler(PLAT_MSG_PAD,(unsigned)(player << 8 | i),(now >> i) & 1);
      }
    }
    g_panels_sent[player] = now;
  }
  /* TEST and SERVICE: either controller */
  for (i = 0; i < 2; i++) {
    if ((g_held[0] | g_held[1]) & button_controls[i]) buttons |= 1u << i;
  }
  changed = buttons ^ g_buttons_sent;
  for (i = 0; i < 2; i++) {
    if (changed & (1u << i)) {
      handler(PLAT_MSG_BUTTON,(unsigned)i,(buttons >> i) & 1);
    }
  }
  g_buttons_sent = buttons;
}
