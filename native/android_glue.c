/*
 * Free Gish - Android glue (paths, default profile, gamepad -> keyboard)
 * Ported by Juanmote. GPLv2, like the rest of Gish.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <android/log.h>
#include <signal.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <sys/ucontext.h>

#include "SDL.h"
#include "android_pads.h"
#include "android_extras.h"
void android_settings_load(void);

#define LOG_TAG "FreeGish"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

/* Set by the game loop right before checkkeyboard() while the player is in control. */
int gamepad_gameplay_frame = 0;
void android_install_extra_levels(void);
void android_assets_init(void);
FILE *android_fopen(const char *path, const char *mode);
int android_dir_exists(const char *path);

static SDL_GameController *pads[8];
static int pad_any(SDL_GameController *p);
static int action_down(SDL_GameController *p, int action);
static void touch_poll(unsigned char *kb, int gameplay, const SDL_Scancode *k);
static int touch_used;
static int touch_gameplay;

/* Redirect stdout/stderr to logcat and to <files>/last_run.log (shared from the crash dialog). */
static int logpipe[2];
static int logfile = -1;
static char crashpath[1024];

static int logthread(void *data)
  {
  char buf[512];
  ssize_t n;
  (void)data;
  while ((n = read(logpipe[0], buf, sizeof(buf) - 1)) > 0)
    {
    if (logfile >= 0)
      write(logfile, buf, n);
    if (buf[n - 1] == '\n') n--;
    buf[n] = 0;
    __android_log_write(ANDROID_LOG_INFO, LOG_TAG, buf);
    }
  return 0;
  }

/* --- async-signal-safe helpers for the crash report --- */
static void wr(const char *t) { if (logfile >= 0) write(logfile, t, strlen(t)); }
static void wrhex(unsigned long v)
  {
  char b[19]; int i;
  b[0] = '0'; b[1] = 'x';
  for (i = 0; i < 16; i++) b[2 + i] = "0123456789abcdef"[(v >> ((15 - i) * 4)) & 15];
  b[18] = 0;
  wr(b);
  }
static void wrframe(const char *tag, unsigned long pc)
  {
  Dl_info di;
  wr(tag); wr(" "); wrhex(pc);
  if (pc && dladdr((void *)pc, &di) && di.dli_fname)
    {
    const char *base = strrchr(di.dli_fname, '/');
    wr(" "); wr(base ? base + 1 : di.dli_fname);
    wr("+"); wrhex(pc - (unsigned long)di.dli_fbase);
    if (di.dli_sname) { wr(" ("); wr(di.dli_sname); wr(")"); }
    }
  wr("\n");
  }

/* Writes a progress marker straight to the log file (no buffering, survives crashes). */
void android_step(const char *what)
  {
  wr("[paso] "); wr(what); wr("\n");
  }

static void crash_handler(int sig, siginfo_t *info, void *ctx)
  {
  static const char msg[] = "Cierre por error nativo (senal ";
  char num[8], buf[512];
  int fd, len = 0, v = sig, i;
  ssize_t n;
  ucontext_t *uc = (ucontext_t *)ctx;

  /* flush whatever printf output is still waiting in the pipe */
  if (logpipe[0] > 0)
    {
    fcntl(logpipe[0], F_SETFL, O_NONBLOCK);
    while ((n = read(logpipe[0], buf, sizeof(buf))) > 0)
      if (logfile >= 0) write(logfile, buf, n);
    }

  do { num[len++] = '0' + v % 10; v /= 10; } while (v && len < 7);
  fd = open(crashpath, O_WRONLY | O_CREAT | O_APPEND, 0644);
  if (fd >= 0)
    {
    write(fd, msg, sizeof(msg) - 1);
    while (len) write(fd, &num[--len], 1);
    write(fd, ")\n", 2);
    close(fd);
    }

  wr("*** CRASH ***\nfault addr "); wrhex((unsigned long)info->si_addr); wr("\n");
#if defined(__aarch64__)
  wrframe("pc", uc->uc_mcontext.pc);
  wrframe("lr", uc->uc_mcontext.regs[30]);
  {
  /* walk the frame-pointer chain (x29) */
  unsigned long fp = uc->uc_mcontext.regs[29], sp = uc->uc_mcontext.sp;
  for (i = 0; i < 24 && fp >= sp && (fp & 7) == 0 && fp - sp < 8 * 1024 * 1024; i++)
    {
    unsigned long next = ((unsigned long *)fp)[0];
    unsigned long ret = ((unsigned long *)fp)[1];
    wrframe("  #", ret);
    if (next <= fp) break;
    fp = next;
    }
  }
#endif
  if (logfile >= 0) fsync(logfile);
  signal(sig, SIG_DFL);
  raise(sig);
  }

void android_setup_paths(void)
  {
  const char *base = SDL_AndroidGetInternalStoragePath();
  char path[1024];

  setvbuf(stdout, NULL, _IOLBF, 0);
  setvbuf(stderr, NULL, _IONBF, 0);
  if (base != NULL)
    {
    snprintf(path, sizeof(path), "%s/last_run.log", base);
    logfile = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    snprintf(crashpath, sizeof(crashpath), "%s/crash.txt", base);
    {
    struct sigaction sa;
    int sigs[] = { SIGSEGV, SIGABRT, SIGBUS, SIGILL, SIGFPE }, k;
    static char altstack[65536];
    stack_t ss;
    ss.ss_sp = altstack; ss.ss_size = sizeof(altstack); ss.ss_flags = 0;
    sigaltstack(&ss, NULL);
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = crash_handler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    for (k = 0; k < 5; k++) sigaction(sigs[k], &sa, NULL);
    }
    }
#ifndef HOST_TEST /* on the PC test the log shim writes to stderr, which would loop */
  if (pipe(logpipe) == 0)
    {
    dup2(logpipe[1], 1);
    dup2(logpipe[1], 2);
    SDL_DetachThread(SDL_CreateThread(logthread, "log", NULL));
    }
#endif

  if (base == NULL)
    {
    LOGI("No internal storage path: %s", SDL_GetError());
    return;
    }
  /* Saves/config go to <files>/.freegish; game data is read straight from the APK */
  android_step("rutas y log listos");
  android_assets_init();
  android_step("assets de la APK listos");
  setenv("HOME", base, 1);
  if (chdir(base) != 0)
    LOGI("chdir(%s) failed", base);
  LOGI("HOME=%s data=APK assets", base);
  android_install_extra_levels();
  android_step("niveles extra instalados");
  android_settings_load();
  }

/* Copy a file only when the destination does not exist yet. */
static void copy_if_missing(const char *src, const char *dst)
  {
  FILE *in, *out;
  static char buf[65536];
  size_t n;
  struct stat st;
  if (stat(dst, &st) == 0)
    return;
  if ((in = android_fopen(src, "rb")) == NULL)
    return;
  if ((out = fopen(dst, "wb")) == NULL)
    {
    fclose(in);
    return;
    }
  while ((n = fread(buf, 1, sizeof(buf), in)) > 0)
    fwrite(buf, 1, n, out);
  fclose(out);
  fclose(in);
  }

/*
 * The engine looks for level packs (.gmp) and single custom levels (.lvl)
 * in ~/.freegish/level. Expose the extras that ship with the original data there.
 */
void android_install_extra_levels(void)
  {
  static const char *packs[] = {
    "LostLevels.gmp", "Mechanica.gmp", "Subcon.gmp", "The Pyramid.gmp",
    "TheAirship.gmp", "TheDungeon.gmp", NULL };
  static const char *singles[] = {
    "Abominations.lvl", "Escape.lvl", "breakout.lvl", "death.lvl", "death2.lvl",
    "donkey.lvl", "dunksumo.lvl", "foosball.lvl", "playroom.lvl", NULL };
  const char *home = getenv("HOME");
  char dir[1024], src[1024], dst[1024];
  int i;

  if (home == NULL)
    return;
  if (!android_dir_exists("datapacks/original/level"))
    return;

  snprintf(dir, sizeof(dir), "%s/.freegish", home);
  mkdir(dir, 0755);
  snprintf(dir, sizeof(dir), "%s/.freegish/level", home);
  mkdir(dir, 0755);

  for (i = 0; packs[i]; i++)
    {
    snprintf(src, sizeof(src), "datapacks/original/level/%s", packs[i]);
    snprintf(dst, sizeof(dst), "%s/%s", dir, packs[i]);
    copy_if_missing(src, dst);
    }
  for (i = 0; singles[i]; i++)
    {
    snprintf(src, sizeof(src), "datapacks/original/level/%s", singles[i]);
    snprintf(dst, sizeof(dst), "%s/%s", dir, singles[i]);
    copy_if_missing(src, dst);
    }
  }

/* Map pad buttons to the keys the game already understands (like PortMaster's gptokeyb). */
static void press(unsigned char *kb, SDL_Scancode sc) { kb[sc] = 1; }

/*
 * One keyboard preset per pad so versus mode can tell the players apart.
 * Order = KEYALIAS: left, right, down, up, stick, jump, slide, heavy.
 * Pad 1 uses the game's default keys; pads 2-4 use keys nothing else reads.
 */
const SDL_Scancode android_pad_keys[ANDROID_MAX_PADS][8] = {
  { SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_DOWN, SDL_SCANCODE_UP,
    SDL_SCANCODE_A, SDL_SCANCODE_SPACE, SDL_SCANCODE_S, SDL_SCANCODE_D },
  { SDL_SCANCODE_F13, SDL_SCANCODE_F14, SDL_SCANCODE_F15, SDL_SCANCODE_F16,
    SDL_SCANCODE_F17, SDL_SCANCODE_F18, SDL_SCANCODE_F19, SDL_SCANCODE_F20 },
  { SDL_SCANCODE_F21, SDL_SCANCODE_F22, SDL_SCANCODE_F23, SDL_SCANCODE_F24,
    SDL_SCANCODE_INTERNATIONAL1, SDL_SCANCODE_INTERNATIONAL2, SDL_SCANCODE_INTERNATIONAL3, SDL_SCANCODE_INTERNATIONAL4 },
  { SDL_SCANCODE_INTERNATIONAL5, SDL_SCANCODE_INTERNATIONAL6, SDL_SCANCODE_INTERNATIONAL7, SDL_SCANCODE_INTERNATIONAL8,
    SDL_SCANCODE_LANG1, SDL_SCANCODE_LANG2, SDL_SCANCODE_LANG3, SDL_SCANCODE_LANG4 } };

/* Set by the engine: versus match / co-op campaign with several players
   (each pad drives its own player), and the "press jump to join" screen. */
int android_versus_mode = 0;
int android_multiplayer = 0;
int android_join_mode = 0;

static int padslot(int i) { return i < ANDROID_MAX_PADS ? i : ANDROID_MAX_PADS - 1; }

/* START means different things in each mode; a press only counts in the mode
   where it began, so holding it while the screen changes does nothing. */
static int start_owner[8];
static int start_pressed(SDL_GameController *p, int i, int mode)
  {
  if (!SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_START))
    {
    start_owner[i] = 0;
    return 0;
    }
  if (start_owner[i] == 0)
    start_owner[i] = mode;
  return start_owner[i] == mode;
  }

void android_gamepad_to_keyboard(unsigned char *kb)
  {
  int i, n, gameplay = gamepad_gameplay_frame;
  gamepad_gameplay_frame = 0;
#ifdef HOST_TEST
  { extern void vpad_poll(void); vpad_poll(); }
#endif

  n = SDL_NumJoysticks();
  for (i = 0; i < n && i < 8; i++)
    if (pads[i] == NULL && SDL_IsGameController(i))
      pads[i] = SDL_GameControllerOpen(i);

  SDL_GameControllerUpdate();

  for (i = 0; i < 8; i++)
    {
    SDL_GameController *p = pads[i];
    const SDL_Scancode *k;
    Sint16 lx, ly;
    int left, right, up, down;
    if (p == NULL)
      continue;
    if (!SDL_GameControllerGetAttached(p))
      {
      SDL_GameControllerClose(p);
      pads[i] = NULL;
      start_owner[i] = 0;
      continue;
      }

    /* With several players each pad drives its own; otherwise every pad is player 1. */
    k = android_pad_keys[(gameplay && (android_versus_mode || android_multiplayer)) ? padslot(i) : 0];

    lx = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTX);
    ly = SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_LEFTY);
    left  = SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_LEFT)  || lx < -12000;
    right = SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || lx >  12000;
    up    = SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_UP)    || ly < -12000;
    down  = SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_DPAD_DOWN)  || ly >  12000;
    if (left)  press(kb, k[0]);
    if (right) press(kb, k[1]);
    if (down)  press(kb, k[2]);
    if (up)    press(kb, k[3]);

    if (left || right || up || down || pad_any(p))
      touch_used = 0;   /* a gamepad is in use: hide the automatic touch controls */

    if (gameplay)
      {
      /* Buttons as set in Options > Gamepad controls (default: bottom = jump, left = stick,
         right = slide, top = heavy, R1/R2 stick, L1/L2 heavy, SELECT pause) */
      if (action_down(p, ACT_JUMP))  press(kb, k[5]);
      if (action_down(p, ACT_STICK)) press(kb, k[4]);
      if (action_down(p, ACT_SLIDE)) press(kb, k[6]);
      if (action_down(p, ACT_HEAVY)) press(kb, k[7]);
      if (action_down(p, ACT_PAUSE)) press(kb, SDL_SCANCODE_P);
      if (start_pressed(p, i, 1)) press(kb, SDL_SCANCODE_ESCAPE); /* in-game menu */
      }
    else if (android_join_mode)
      {
      /* "Press jump to join": bottom joins with this pad's preset, top leaves,
         Start = continue, right/select = back to the main menu. */
      const SDL_Scancode *own = android_pad_keys[padslot(i)];
      if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_A)) press(kb, own[5]);
      if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_Y)) press(kb, own[7]);
      if (start_pressed(p, i, 2)) press(kb, ANDROID_SCAN_CONTINUE);
      if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_B) ||
          SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_BACK))  press(kb, SDL_SCANCODE_ESCAPE);
      }
    else
      {
      /* Menus: bottom = accept, right/start/select = back, shoulders = Y/N prompts.
         START only counts in the screen where it was pressed (see start_pressed). */
      if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_A)) press(kb, SDL_SCANCODE_RETURN);
      if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_B) ||
          start_pressed(p, i, 3) ||
          SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_BACK))  press(kb, SDL_SCANCODE_ESCAPE);
      if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_LEFTSHOULDER))  press(kb, SDL_SCANCODE_Y);
      if (SDL_GameControllerGetButton(p, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) press(kb, SDL_SCANCODE_N);
      if (SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERLEFT)  > 12000) press(kb, SDL_SCANCODE_C);
      if (SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000) press(kb, SDL_SCANCODE_P);
      }
    }

  /* touch controls drive player 1 */
  if (gameplay)
    touch_gameplay = 3;
  touch_poll(kb, gameplay, android_pad_keys[0]);
  }

static int pad_any(SDL_GameController *p)
  {
  int b;
  for (b = 0; b < SDL_CONTROLLER_BUTTON_MAX; b++)
    if (SDL_GameControllerGetButton(p, (SDL_GameControllerButton)b))
      return 1;
  return SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 12000 ||
         SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000;
  }

/* Called by main() on fatal start-up errors so the next launch shows the log. */
void android_report_failure(const char *what)
  {
  FILE *f;
  if (crashpath[0] == 0)
    return;
  if ((f = fopen(crashpath, "a")) != NULL)
    {
    fprintf(f, "Fallo al iniciar: %s (%s)\n", what, SDL_GetError());
    fclose(f);
    }
  }

#include "android_extras.c"
