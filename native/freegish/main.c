/*
Copyright (C) 2005, 2010 - Cryptic Sea

This file is part of Gish.

Gish is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
*/

#include "config.h"

#include "sdl/sdl.h"

#include "video/opengl.h"

#include "audio/audio.h"
#include "game/config.h"
#include "game/high.h"
#include "game/mainmenu.h"
#include "game/player.h"
#include "game/options.h"
#include "input/joystick.h"
#include "menu/menu.h"
#include "sdl/endian.h"
#include "sdl/event.h"
#include "sdl/video.h"
#include "video/text.h"
#include "video/texture.h"

#ifdef DATAPATH
#include <unistd.h>
#endif

#ifdef GISH_ANDROID
#ifndef HOST_DESKTOP_GL
#include <gl4esinit.h>
#endif
void android_setup_paths(void);
void android_report_failure(const char *what);
void android_step(const char *what);
#define STEP(x) android_step(x)
#define ANDROID_FAIL(w) android_report_failure(w)
static void android_default_player(void)
  {
  int count,used=0;
  for (count=0;count<8;count++)
    if (player[count].name[0]!=0)
      used=1;
  if (used)
    return;
  /* No profiles yet: create one so nobody has to type a name with a gamepad */
  memset(&player[0],0,sizeof(player[0]));
  strcpy(player[0].name,"GISH");
  player[0].levelnum=0;
  player[0].numoflives=5;
  player[0].difficulty=1;
  player[0].numplayers=1;
  for (count=0;count<4;count++)
    {
    player[0].is_joystick[count]=-1;
    player[0].presets[count]=-1;
    }
  player[0].is_joystick[0]=0;
  player[0].presets[0]=0;
  saveplayers();
  }
#endif

int main (int argc,char *argv[])
  {
  int count;
  int flags;

#ifdef DATAPATH
  chdir(DATAPATH);
#endif

#ifdef GISH_ANDROID
  android_setup_paths();
  STEP("iniciando gl4es");
#ifndef HOST_DESKTOP_GL
  initialize_gl4es();
#endif
  STEP("gl4es iniciado");
  SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON,"1");
  SDL_SetHint(SDL_HINT_ORIENTATIONS,"LandscapeLeft LandscapeRight");
#endif

  checkbigendian();

  printf("Loading configs:\n");
  fflush(stdout);
  loadconfig();
  printf("Config loaded\n");
  fflush(stdout);
  loadscores();
  printf("Scores loaded\n");
  fflush(stdout);
  loadplayers();
#ifdef GISH_ANDROID
  STEP("config y partidas cargadas");
  android_default_player();
#endif
  printf("Players loaded\n");
  fflush(stdout);

  flags=SDL_INIT_VIDEO|SDL_INIT_TIMER;
  if (config.joystick)
    flags|=SDL_INIT_JOYSTICK;
#ifdef GISH_ANDROID
  flags|=SDL_INIT_JOYSTICK|SDL_INIT_GAMECONTROLLER;
#endif

#ifdef GISH_ANDROID
  STEP("SDL_Init");
#endif
  if (SDL_Init(flags) < 0)
    {
    fprintf(stderr, "Failed to initialize SDL:\n%s\n",SDL_GetError());
#ifdef GISH_ANDROID
    ANDROID_FAIL("initialize SDL");
#endif
    return 1;
    }

  int display_count = 0, display_index = 0, mode_index = 0;
  SDL_DisplayMode mode = { SDL_PIXELFORMAT_UNKNOWN, 0, 0, 0, 0 };

  if ((display_count = SDL_GetNumVideoDisplays()) < 1)
    {
    fprintf(stderr, "Failed to GetNumVideoDisplays:\n%s\n",SDL_GetError());
#ifdef GISH_ANDROID
    ANDROID_FAIL("GetNumVideoDisplays");
#endif
    return 1;
    }

  if (SDL_GetDisplayMode(display_index, mode_index, &mode) != 0)
    {
    fprintf(stderr, "Failed to GetDisplayMode:\n%s\n",SDL_GetError());
#ifdef GISH_ANDROID
    ANDROID_FAIL("GetDisplayMode");
#endif
    return 1;
    }


  if (SDL_BITSPERPIXEL(mode.format)==16)
    config.bitsperpixel=16;

  for (count=1;count<argc;count++)
    {
    if (strcmp("-nosound",argv[count])==0)
      {
      config.sound=0;
      option.sound=0;
      option.music=0;
      }
    if (strcmp("-sound",argv[count])==0)
      config.sound=1;
    if (strcmp("-nomusic",argv[count])==0)
      option.music=0;
    }

  saveconfig();
  printf("Sound initialized\n");
  fflush(stdout);

  SDL_ShowCursor(SDL_DISABLE);

  listvideomodes();

  if (windowinfo.bitsperpixel==16)
    {
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE,5);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE,6);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE,5);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,0);
    }
  if (windowinfo.bitsperpixel==32)
    {
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE,8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE,8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE,8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,8);
    }
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,windowinfo.depthbits);
  SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE,windowinfo.stencilbits);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);

#ifdef GISH_ANDROID
  /* GL4ES translates the desktop OpenGL calls onto an OpenGL ES 2 context */
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE,8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE,8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE,8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE,0);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
  SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE,8);
#ifndef HOST_DESKTOP_GL
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
#endif
  windowinfo.fullscreen=1;
  windowinfo.bitsperpixel=32;
  globalwindow = SDL_CreateWindow("Gish", 0, 0, mode.w, mode.h,
                                  SDL_WINDOW_OPENGL|SDL_WINDOW_FULLSCREEN_DESKTOP);
#else
  globalwindow = SDL_CreateWindow("Gish", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                  windowinfo.resolutionx, windowinfo.resolutiony,
                                  (windowinfo.fullscreen) ? SDL_WINDOW_OPENGL|SDL_WINDOW_FULLSCREEN : SDL_WINDOW_OPENGL);
  SDL_SetWindowDisplayMode(globalwindow, &mode);
#endif

  if(globalwindow == NULL)
  {
  fprintf(stderr, "Failed to initialize video:\n%s\n",SDL_GetError());
#ifdef GISH_ANDROID
  ANDROID_FAIL("video");
#endif
  return 1;
  }

#ifdef GISH_ANDROID
  STEP("ventana creada");
#else
  windowicon = SDL_LoadBMP("freegish.bmp");
  SDL_SetColorKey(windowicon, SDL_TRUE, SDL_MapRGB(windowicon->format, 255, 255, 255));
  SDL_SetWindowIcon(globalwindow, windowicon);
#endif

  glcontext = SDL_GL_CreateContext(globalwindow);
#ifdef GISH_ANDROID
  if (glcontext==NULL)
    {
    fprintf(stderr,"GL context failed: %s\n",SDL_GetError());
    ANDROID_FAIL("contexto OpenGL ES");
    }
  SDL_GL_SetSwapInterval(1);
  SDL_GL_GetDrawableSize(globalwindow,&windowinfo.resolutionx,&windowinfo.resolutiony);
  printf("Drawable %dx%d\n",windowinfo.resolutionx,windowinfo.resolutiony);
  STEP("contexto GL creado");
#endif

  loadglextentions();
#ifdef GISH_ANDROID
  STEP("extensiones GL leidas");
#endif

  for (count=0;count<2048;count++)
  glGenTextures(1,&texture[count].glname);

  glDisable(GL_DEPTH_TEST);
  glDepthMask(GL_FALSE);

  printf("SDL initialized\n");
  fflush(stdout);

  setupjoysticks();
  printf("Joysticks initialized\n");
  fflush(stdout);

  font.texturenum=0;
  font.cursornum=0;
  font.sizex=640;
  font.sizey=480;

  load_font_and_mouse();
#ifdef GISH_ANDROID
  STEP("fuente cargada");
#endif

  setupmenuitems();

  if (!glext.multitexture)
    {
    notsupportedmenu();

    shutdownvideo();
    return(0);
    }
    
  if (config.sound)
    setupaudio();

#ifdef GISH_ANDROID
  STEP("audio listo, entrando al menu");
#endif
  printf("Before mainmenu\n");
  fflush(stdout);

  mainmenu();

  saveconfig();
  savescores();
  saveplayers();

  if (config.sound)
    shutdownaudio();

  shutdownvideo();

  return(0);
  }
