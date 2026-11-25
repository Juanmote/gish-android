/* Free Gish - Android extras: settings, languages, remapping, cheats, picture filters, touch controls.
   Ported by Juanmote. GPLv2, like the rest of Gish. */
#ifndef ANDROID_EXTRAS_H
#define ANDROID_EXTRAS_H

enum { LANG_EN, LANG_ES, LANG_PT, LANG_IT, LANG_COUNT };
enum { FILTER_NONE, FILTER_SMOOTH, FILTER_SCANLINES, FILTER_CRT, FILTER_CRT_CURVED, FILTER_LCD, FILTER_COUNT };
enum { PAL_ORIGINAL, PAL_TV, PAL_VIVID, PAL_NIGHT, PAL_SEPIA, PAL_GREEN, PAL_GRAY, PAL_COUNT };
enum { TOUCH_AUTO, TOUCH_ON, TOUCH_OFF, TOUCH_COUNT };
enum { VIB_OFF, VIB_SOFT, VIB_MED, VIB_HIGH, VIB_COUNT };

/* Remappable gameplay actions (START is always the in-game menu). */
enum { ACT_JUMP, ACT_STICK, ACT_SLIDE, ACT_HEAVY, ACT_PAUSE, ACT_COUNT };
#define ACT_SLOTS 3
/* Pad "buttons": SDL_CONTROLLER_BUTTON_* plus the two triggers. */
#define PADBTN_LT 30
#define PADBTN_RT 31

typedef struct
  {
  int lang;
  int filter;
  int palette;
  int touch;          /* TOUCH_* */
  int touch_alpha;    /* 1..4 -> 25..100 % */
  int touch_size;     /* 0..3 -> 80..140 % */
  int vibrate;        /* VIB_* (gamepads and the device itself) */
  int cheat_lives;
  int cheat_invuln;
  int start_world;    /* level select: 1..5 */
  int start_level;    /* 1..7 */
  int map[ACT_COUNT][ACT_SLOTS];
  } android_settings_t;

extern android_settings_t aset;

void android_settings_load(void);
void android_settings_save(void);
void android_map_defaults(void);

/* Translation of an English game text (returns the original when there is none).
   The result is in the font's own 8-bit encoding (Latin-1 positions). */
const char *android_tr(const char *en);
/* Text written for the port: the 4 languages given directly (UTF-8). */
const char *android_t4(const char *en, const char *es, const char *pt, const char *it);
#define T4(en, es, pt, it) android_t4(en, es, pt, it)

/* Adds accented letters to the game font (called after it is loaded). */
void android_font_patch(int texturenum);

/* Label of the buttons bound to an action, e.g. "A" or "X//R1" (already escaped for drawtext). */
const char *android_action_label(int action);
const char *android_button_name(int b);
const char *android_key_label(int scancode);
/* Waits for gamepad buttons to bind to an action; returns 1 when something was bound. */
int android_capture_buttons(int action);

/* Picture filter + touch controls, drawn right before the frame is shown. */
struct SDL_Window;
void android_swap(struct SDL_Window *window);

/* Story levels: world/level -> level number used by the engine. */
int android_world_levels(int world);
int android_levelnum(int world, int level);

/* Vibration: player = -1 for every pad, strength 1 (light) .. 3 (death). */
void android_rumble(int player, int strength);
/* Called by the engine after the physics step: damage / death of the players. */
void android_rumble_damage(int player, int lost, int died);
/* Short pulse when a player jumps / lands or hits something while heavy (force = speed change). */
void android_rumble_jump(int player);
void android_rumble_impact(int player, float force);

/* Tutorial: draws a gamepad button / d-pad arm instead of a keyboard key (logic.c). */
void android_draw_padhint(int x, int y, int size, int keynum, int highlight, int pressed);

void android_options_create_items(int y);
void android_options_handle_items(void);
#endif
