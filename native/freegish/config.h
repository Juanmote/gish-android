#ifndef GISH_CONFIG_H
#define GISH_CONFIG_H

#ifdef __linux__
 #define LINUX 1
#endif

#ifdef _WIN32
  #define WINDOWS 1
#endif

#ifdef __APPLE__
  #define MAC 1
#endif

#ifdef MAC
  #define __MACOSX__
#endif

#ifdef WINDOWS
  #define INLINE _inline
#else
  #define INLINE inline
#endif

#ifndef PATH_MAX
#define PATH_MAX 256
#endif

#if !defined(min) && !defined(_WIN32)
#define min(x1,x2) ((x1) > (x2) ? (x2):(x1))
#endif

#if !defined(max) && !defined(_WIN32)
#define max(x1,x2) ((x1) > (x2) ? (x1):(x2))
#endif

#include <stdbool.h>

#ifdef GISH_ANDROID
/* Game data lives inside the APK: reads fall back to assets (see android_assets.c) */
#include <stdio.h>
FILE *android_fopen(const char *path, const char *mode);
int android_dir_exists(const char *path);
#define fopen(p,m) android_fopen(p,m)
/* every finished frame goes through the picture filter / touch overlay */
struct SDL_Window;
void android_swap(struct SDL_Window *window);
#define SDL_GL_SwapWindow(w) android_swap(w)
#include "android_extras.h"
#endif

#endif /* GISH_CONFIG_H */
