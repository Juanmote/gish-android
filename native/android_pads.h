/* Free Gish - Android: one keyboard preset per gamepad (shared by glue and engine). */
#ifndef ANDROID_PADS_H
#define ANDROID_PADS_H
#include "SDL.h"
#define ANDROID_MAX_PADS 4
/* "Continue" hotkey of the join screen (Start on any pad). */
#define ANDROID_SCAN_CONTINUE SDL_SCANCODE_EXECUTE
extern const SDL_Scancode android_pad_keys[ANDROID_MAX_PADS][8];
extern int android_versus_mode;
extern int android_multiplayer;
extern int android_join_mode;
#endif
