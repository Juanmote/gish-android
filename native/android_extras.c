/*
 * Free Gish - Android extras (included at the end of android_glue.c)
 *  - settings file (~/.freegish/android.cfg)
 *  - languages (English, Spanish, Portuguese, Italian) + accented letters added to the font
 *  - gamepad remapping, cheats
 *  - picture filters and colours (shader on the finished frame)
 *  - touch controls
 *  - the Android pages of the Options menu
 * Ported by Juanmote. GPLv2, like the rest of Gish.
 */
#ifndef GL_GLEXT_PROTOTYPES
#define GL_GLEXT_PROTOTYPES 1
#endif
#include <math.h>
#include <ctype.h>
#include "android_extras.h"
#include "config.h"
#include "video/opengl.h"
#include "video/text.h"
#include "video/texture.h"
#include "menu/menu.h"
#include "input/keyboard.h"
#include "input/mouse.h"
#include "input/joystick.h"
#include "sdl/event.h"
#include "sdl/video.h"
#include "game/game.h"
#include "game/player.h"
#include "game/gamemenu.h"
#include "game/mainmenu.h"
#include "game/music.h"
#include "game/options.h"
#include "game/english.h"
#undef SDL_GL_SwapWindow

android_settings_t aset;

/* ------------------------------------------------------------------ settings */

void android_map_defaults(void)
  {
  int a, s;
  for (a = 0; a < ACT_COUNT; a++)
    for (s = 0; s < ACT_SLOTS; s++)
      aset.map[a][s] = -1;
  aset.map[ACT_JUMP][0]  = SDL_CONTROLLER_BUTTON_A;
  aset.map[ACT_STICK][0] = SDL_CONTROLLER_BUTTON_X;
  aset.map[ACT_STICK][1] = SDL_CONTROLLER_BUTTON_RIGHTSHOULDER;
  aset.map[ACT_STICK][2] = PADBTN_RT;
  aset.map[ACT_SLIDE][0] = SDL_CONTROLLER_BUTTON_B;
  aset.map[ACT_HEAVY][0] = SDL_CONTROLLER_BUTTON_Y;
  aset.map[ACT_HEAVY][1] = SDL_CONTROLLER_BUTTON_LEFTSHOULDER;
  aset.map[ACT_HEAVY][2] = PADBTN_LT;
  aset.map[ACT_PAUSE][0] = SDL_CONTROLLER_BUTTON_BACK;
  }

static int system_language(void)
  {
  int lang = LANG_EN;
#if SDL_VERSION_ATLEAST(2,0,14)
  SDL_Locale *l = SDL_GetPreferredLocales();
  if (l != NULL)
    {
    if (l[0].language != NULL)
      {
      if (strncmp(l[0].language, "es", 2) == 0 || strncmp(l[0].language, "ca", 2) == 0 ||
          strncmp(l[0].language, "gl", 2) == 0 || strncmp(l[0].language, "eu", 2) == 0)
        lang = LANG_ES;
      else if (strncmp(l[0].language, "pt", 2) == 0)
        lang = LANG_PT;
      else if (strncmp(l[0].language, "it", 2) == 0)
        lang = LANG_IT;
      }
    SDL_free(l);
    }
#endif
  return lang;
  }

static void settings_path(char *out, size_t n)
  {
  const char *home = getenv("HOME");
  snprintf(out, n, "%s/.freegish/android.cfg", home ? home : ".");
  }

void android_settings_load(void)
  {
  char path[1024], line[256];
  FILE *f;
  int v, a, s, found_lang = 0;

  memset(&aset, 0, sizeof(aset));
  aset.touch = TOUCH_AUTO;
  aset.touch_alpha = 2;
  aset.touch_size = 1;
  aset.start_world = 1;
  aset.start_level = 1;
  aset.vibrate = VIB_MED;
  android_map_defaults();

  settings_path(path, sizeof(path));
  f = fopen(path, "r");
  if (f != NULL)
    {
    while (fgets(line, sizeof(line), f))
      {
      if (sscanf(line, "lang=%d", &v) == 1 && v >= 0 && v < LANG_COUNT) { aset.lang = v; found_lang = 1; }
      else if (sscanf(line, "filter=%d", &v) == 1 && v >= 0 && v < FILTER_COUNT) aset.filter = v;
      else if (sscanf(line, "palette=%d", &v) == 1 && v >= 0 && v < PAL_COUNT) aset.palette = v;
      else if (sscanf(line, "touch=%d", &v) == 1 && v >= 0 && v < TOUCH_COUNT) aset.touch = v;
      else if (sscanf(line, "touch_alpha=%d", &v) == 1 && v >= 1 && v <= 4) aset.touch_alpha = v;
      else if (sscanf(line, "touch_size=%d", &v) == 1 && v >= 0 && v <= 3) aset.touch_size = v;
      else if (sscanf(line, "vibrate=%d", &v) == 1 && v >= 0 && v < VIB_COUNT) aset.vibrate = v;
      else if (sscanf(line, "cheat_lives=%d", &v) == 1) aset.cheat_lives = v != 0;
      else if (sscanf(line, "cheat_invuln=%d", &v) == 1) aset.cheat_invuln = v != 0;
      else if (sscanf(line, "start_world=%d", &v) == 1 && v >= 1 && v <= 5) aset.start_world = v;
      else if (sscanf(line, "start_level=%d", &v) == 1 && v >= 1 && v <= 7) aset.start_level = v;
      else if (sscanf(line, "map%d_%d=%d", &a, &s, &v) == 3 && a >= 0 && a < ACT_COUNT && s >= 0 && s < ACT_SLOTS)
        aset.map[a][s] = v;
      }
    fclose(f);
    }
  if (!found_lang)
    aset.lang = system_language();
  if (aset.start_level > android_world_levels(aset.start_world))
    aset.start_level = android_world_levels(aset.start_world);
  }

void android_settings_save(void)
  {
  char path[1024];
  FILE *f;
  int a, s;
  const char *home = getenv("HOME");

  if (home != NULL)
    {
    snprintf(path, sizeof(path), "%s/.freegish", home);
    mkdir(path, 0755);
    }
  settings_path(path, sizeof(path));
  f = fopen(path, "w");
  if (f == NULL)
    return;
  fprintf(f, "lang=%d\nfilter=%d\npalette=%d\ntouch=%d\ntouch_alpha=%d\ntouch_size=%d\n"
             "vibrate=%d\ncheat_lives=%d\ncheat_invuln=%d\nstart_world=%d\nstart_level=%d\n",
          aset.lang, aset.filter, aset.palette, aset.touch, aset.touch_alpha, aset.touch_size, aset.vibrate,
          aset.cheat_lives, aset.cheat_invuln, aset.start_world, aset.start_level);
  for (a = 0; a < ACT_COUNT; a++)
    for (s = 0; s < ACT_SLOTS; s++)
      fprintf(f, "map%d_%d=%d\n", a, s, aset.map[a][s]);
  fclose(f);
  }

/* ------------------------------------------------------------------ languages */

typedef struct { const char *en, *es, *pt, *it; } tr_entry;

static const tr_entry tr_game[] = {
#include "android_lang_game.h"
  { NULL, NULL, NULL, NULL } };

/* UTF-8 -> the font's 8-bit codes (Latin-1 positions; capitals lose their accent). */
static void to_font(const char *in, char *out, size_t n)
  {
  static const char caps[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUY";
  size_t o = 0;
  const unsigned char *p = (const unsigned char *)in;
  while (*p && o + 1 < n)
    {
    unsigned int c = *p++;
    if (c >= 0x80)
      {
      if ((c & 0xE0) == 0xC0 && (*p & 0xC0) == 0x80)
        c = ((c & 0x1F) << 6) | (*p++ & 0x3F);
      else
        {
        while ((*p & 0xC0) == 0x80) p++;
        c = '?';
        }
      if (c >= 0xC0 && c <= 0xDD)
        c = (unsigned char)caps[c - 0xC0];
      else if (c == 0xA1 || c == 0xBF || (c >= 0xE0 && c <= 0xFC && c != 0xF7 && c != 0xF8))
        ;
      else if (c == 0xAA) c = 'a';
      else if (c == 0xBA) c = 'o';
      else if (c >= 0x80)
        c = '?';
      }
    out[o++] = (char)c;
    }
  out[o] = 0;
  }

#define TR_HASH 2048
static int tr_hash[TR_HASH];          /* index+1 into tr_game, 0 = empty */
static char *tr_conv[LANG_COUNT][1024];
static int tr_ready = 0;

static unsigned int fnv(const char *s)
  {
  unsigned int h = 2166136261u;
  while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; }
  return h;
  }

static void tr_init(void)
  {
  int i;
  memset(tr_hash, 0, sizeof(tr_hash));
  for (i = 0; tr_game[i].en != NULL && i < 1024; i++)
    {
    unsigned int h = fnv(tr_game[i].en) & (TR_HASH - 1);
    while (tr_hash[h] != 0)
      {
      if (strcmp(tr_game[tr_hash[h] - 1].en, tr_game[i].en) == 0)
        break;
      h = (h + 1) & (TR_HASH - 1);
      }
    if (tr_hash[h] == 0)
      tr_hash[h] = i + 1;
    }
  tr_ready = 1;
  }

static const char *pick(const tr_entry *e, int lang)
  {
  switch (lang)
    {
    case LANG_ES: return e->es;
    case LANG_PT: return e->pt;
    case LANG_IT: return e->it;
    }
  return e->en;
  }

static const char *tr_exact(const char *en);

/* Texts built as  TXT_SOMETHING" /i"  : translate the known start, keep the rest. */
#define TRX_HASH 4096
static struct { char *key; char *out; int lang; } trx[TRX_HASH];

const char *android_tr(const char *en)
  {
  const char *r;
  size_t n, L;
  unsigned int h;
  char buf[1024];
  if (en == NULL || aset.lang == LANG_EN || aset.lang < 0 || aset.lang >= LANG_COUNT || en[0] == 0)
    return en;
  r = tr_exact(en);
  if (r != en)
    return r;
  n = strlen(en);
  if (n < 3 || n >= 512)
    return en;
  h = (fnv(en) + aset.lang * 7919u) & (TRX_HASH - 1);
  while (trx[h].key != NULL)
    {
    if (trx[h].lang == aset.lang && strcmp(trx[h].key, en) == 0)
      return trx[h].out ? trx[h].out : en;
    h = (h + 1) & (TRX_HASH - 1);
    }
  r = NULL;
  for (L = n - 1; L >= 2; L--)
    {
    if (isalpha((unsigned char)en[L]) || en[L] == '\'')
      continue;
    memcpy(buf, en, L);
    buf[L] = 0;
    r = tr_exact(buf);
    if (r != buf)
      {
      snprintf(buf, sizeof(buf), "%s%s", r, en + L);
      r = buf;
      break;
      }
    r = NULL;
    }
  {
  static int used = 0;
  if (used < TRX_HASH / 2)
    {
    used++;
    trx[h].key = strdup(en);
    trx[h].lang = aset.lang;
    trx[h].out = r ? strdup(r) : NULL;
    return trx[h].out ? trx[h].out : en;
    }
  }
  if (r)
    {
    static char ring[8][1024];
    static int ri = 0;
    ri = (ri + 1) & 7;
    snprintf(ring[ri], sizeof(ring[ri]), "%s", r);
    return ring[ri];
    }
  return en;
  }

static const char *tr_exact(const char *en)
  {
  unsigned int h;
  int i;
  char buf[1024];
  if (!tr_ready)
    tr_init();
  h = fnv(en) & (TR_HASH - 1);
  while (tr_hash[h] != 0)
    {
    i = tr_hash[h] - 1;
    if (strcmp(tr_game[i].en, en) == 0)
      {
      if (tr_conv[aset.lang][i] == NULL)
        {
        const char *t = pick(&tr_game[i], aset.lang);
        if (t == NULL)
          return en;
        to_font(t, buf, sizeof(buf));
        tr_conv[aset.lang][i] = strdup(buf);
        }
      return tr_conv[aset.lang][i];
      }
    h = (h + 1) & (TR_HASH - 1);
    }
  return en;
  }

/* Port texts: converted once per (literal, language). */
#define T4_HASH 1024
static struct { const char *src; char *out; } t4_cache[T4_HASH];

const char *android_t4(const char *en, const char *es, const char *pt, const char *it)
  {
  const char *src = en;
  unsigned int h;
  char buf[1024];
  switch (aset.lang)
    {
    case LANG_ES: src = es; break;
    case LANG_PT: src = pt; break;
    case LANG_IT: src = it; break;
    }
  if (src == NULL)
    src = en;
  h = (unsigned int)(((uintptr_t)src >> 3) & (T4_HASH - 1));
  while (t4_cache[h].src != NULL && t4_cache[h].src != src)
    h = (h + 1) & (T4_HASH - 1);
  if (t4_cache[h].src == src)
    return t4_cache[h].out;
  to_font(src, buf, sizeof(buf));
  t4_cache[h].out = strdup(buf);
  t4_cache[h].src = src;
  return t4_cache[h].out;
  }

/* ------------------------------------------------------------------ accented letters for the font */

static unsigned int *fimg;
#define FPX(c, x, y) fimg[((((c) >> 4) * 16) + (y)) * 256 + ((c) & 15) * 16 + (x)]
static unsigned int ink_col, edge_col;
static int has_edge;

static int is_ink(unsigned int p)
  {
  int a = p >> 24, r = p & 255, g = (p >> 8) & 255, b = (p >> 16) & 255;
  return a > 100 && (r + g + b) > 3 * 110;
  }
static int is_any(unsigned int p) { return (p >> 24) > 100; }

static void glyph_box(int c, int *x0, int *y0, int *x1, int *y1)
  {
  int x, y;
  *x0 = 16; *y0 = 16; *x1 = -1; *y1 = -1;
  for (y = 0; y < 16; y++)
    for (x = 0; x < 16; x++)
      if (is_ink(FPX(c, x, y)))
        {
        if (x < *x0) *x0 = x;
        if (x > *x1) *x1 = x;
        if (y < *y0) *y0 = y;
        if (y > *y1) *y1 = y;
        }
  }

static int cell_empty(int c)
  {
  int x, y;
  for (y = 0; y < 16; y++)
    for (x = 0; x < 16; x++)
      if (is_any(FPX(c, x, y)))
        return 0;
  return 1;
  }

static void copy_cell(int dst, int src)
  {
  int x, y;
  for (y = 0; y < 16; y++)
    for (x = 0; x < 16; x++)
      FPX(dst, x, y) = FPX(src, x, y);
  }

/* accent shapes, 5 columns x 2 rows */
static const char *acc_shape[] = {
  "...X." "..X..",   /* 0 acute */
  ".X..." "..X..",   /* 1 grave */
  "..X.." ".X.X.",   /* 2 circumflex */
  ".XX.X" "X.XX.",   /* 3 tilde */
  ".X.X." ".....",   /* 4 diaeresis */
  };

static void put_ink(int c, int x, int y)
  {
  if (x >= 0 && x < 16 && y >= 0 && y < 16)
    FPX(c, x, y) = ink_col;
  }

static void outline_new(int c, unsigned char *mark)
  {
  int x, y, dx, dy;
  if (!has_edge)
    return;
  for (y = 0; y < 16; y++)
    for (x = 0; x < 16; x++)
      if (mark[y * 16 + x])
        for (dy = -1; dy <= 1; dy++)
          for (dx = -1; dx <= 1; dx++)
            {
            int xx = x + dx, yy = y + dy;
            if (xx >= 0 && xx < 16 && yy >= 0 && yy < 16 && !is_any(FPX(c, xx, yy)))
              FPX(c, xx, yy) = edge_col;
            }
  }

static int xtop, asc_top, stroke;

static void add_accent(int c, int shape, int top_limit)
  {
  int x0, y0, x1, y1, sx, sy, rows, cx, bottom, x, y, i, j;
  unsigned char mark[256];
  const char *s = acc_shape[shape];
  memset(mark, 0, sizeof(mark));
  glyph_box(c, &x0, &y0, &x1, &y1);
  if (x1 < 0)
    return;
  rows = (shape == 4) ? 1 : 2;
  sx = stroke;
  sy = stroke;
  bottom = (top_limit < y0 ? top_limit : y0) - 2;
  while (sy > 1 && bottom - rows * sy + 1 < asc_top - 1)
    sy--;
  cx = (x0 + x1 + 1) / 2;
  for (j = 0; j < rows; j++)
    for (i = 0; i < 5; i++)
      if (s[j * 5 + i] == 'X')
        for (y = 0; y < sy; y++)
          for (x = 0; x < sx; x++)
            {
            int px = cx + (i - 2) * sx + x - (sx > 1 ? sx / 2 : 0);
            int py = bottom - (rows - 1 - j) * sy - (sy - 1 - y);
            if (py < 0) py = 0;
            put_ink(c, px, py);
            if (px >= 0 && px < 16 && py >= 0 && py < 16) mark[py * 16 + px] = 1;
            }
  outline_new(c, mark);
  }

static void make_accented(int code, int base, int shape)
  {
  if (!cell_empty(code))
    return;
  copy_cell(code, base);
  add_accent(code, shape, xtop);
  }

static void make_dotless_accented(int code, int shape)
  {
  int x, y;
  if (!cell_empty(code))
    return;
  copy_cell(code, 'i');
  for (y = 0; y < xtop - 1 && y < 16; y++)
    for (x = 0; x < 16; x++)
      FPX(code, x, y) = 0;
  add_accent(code, shape, xtop);
  }

static void make_cedilla(int code)
  {
  int x0, y0, x1, y1, cx, sx;
  unsigned char mark[256];
  if (!cell_empty(code))
    return;
  memset(mark, 0, sizeof(mark));
  copy_cell(code, 'c');
  glyph_box(code, &x0, &y0, &x1, &y1);
  if (x1 < 0)
    return;
  cx = (x0 + x1 + 1) / 2;
  sx = stroke;
  {
  /* a small hook under the letter */
  static const int pts[][2] = { {0, 1}, {1, 2}, {0, 3}, {-1, 3} };
  int k, a, b;
  for (k = 0; k < 4; k++)
    for (a = 0; a < sx; a++)
      for (b = 0; b < sx; b++)
        {
        int px = cx + pts[k][0] * sx + a, py = y1 + pts[k][1] * sx - (sx - 1) + b;
        if (py > 15) py = 15;
        put_ink(code, px, py);
        if (px >= 0 && px < 16) mark[py * 16 + px] = 1;
        }
  }
  outline_new(code, mark);
  }

static void make_rotated(int code, int base)
  {
  int x, y;
  if (!cell_empty(code))
    return;
  for (y = 0; y < 16; y++)
    for (x = 0; x < 16; x++)
      FPX(code, 15 - x, 15 - y) = FPX(base, x, y);
  }

void android_font_patch(int texturenum)
  {
  int x0, y0, x1, y1, x, y, run, best;
  _texture *t = &texture[texturenum];
  if (t->sizex != 256 || t->sizey != 256 || t->rgba[0] == NULL)
    return;
  fimg = t->rgba[0];

  /* colours of the letters and of their outline (if the font has one) */
  ink_col = 0xFFFFFFFFu; has_edge = 0;
  for (y = 0; y < 16; y++)
    for (x = 0; x < 16; x++)
      {
      unsigned int p = FPX('a', x, y);
      if (is_ink(p)) ink_col = p;
      else if (is_any(p) && !has_edge) { edge_col = p; has_edge = 1; }
      }
  glyph_box('x', &x0, &xtop, &x1, &y1);
  glyph_box('l', &x0, &asc_top, &x1, &y1);
  if (xtop > 15 || asc_top > 15)
    return;
  /* stroke width: the stem of the "l" */
  best = 1;
  y = (asc_top + y1) / 2;
  for (x = 0, run = 0; x < 16; x++)
    {
    if (is_ink(FPX('l', x, y))) { run++; if (run > best) best = run; }
    else run = 0;
    }
  stroke = best > 2 ? 2 : best;

  make_accented(0xE1, 'a', 0); make_accented(0xE0, 'a', 1); make_accented(0xE2, 'a', 2);
  make_accented(0xE3, 'a', 3); make_accented(0xE4, 'a', 4);
  make_accented(0xE9, 'e', 0); make_accented(0xE8, 'e', 1); make_accented(0xEA, 'e', 2);
  make_accented(0xEB, 'e', 4);
  make_dotless_accented(0xED, 0); make_dotless_accented(0xEC, 1); make_dotless_accented(0xEE, 2);
  make_dotless_accented(0xEF, 4);
  make_accented(0xF3, 'o', 0); make_accented(0xF2, 'o', 1); make_accented(0xF4, 'o', 2);
  make_accented(0xF5, 'o', 3); make_accented(0xF6, 'o', 4);
  make_accented(0xFA, 'u', 0); make_accented(0xF9, 'u', 1); make_accented(0xFB, 'u', 2);
  make_accented(0xFC, 'u', 4);
  make_accented(0xF1, 'n', 3);
  make_cedilla(0xE7);
  make_rotated(0xBF, '?');
  make_rotated(0xA1, '!');
  setuptexture(texturenum);
  }

/* ------------------------------------------------------------------ gamepad buttons */

const char *android_button_name(int b)
  {
  switch (b)
    {
    case SDL_CONTROLLER_BUTTON_A: return "A";
    case SDL_CONTROLLER_BUTTON_B: return "B";
    case SDL_CONTROLLER_BUTTON_X: return "X";
    case SDL_CONTROLLER_BUTTON_Y: return "Y";
    case SDL_CONTROLLER_BUTTON_BACK: return "SELECT";
    case SDL_CONTROLLER_BUTTON_GUIDE: return "HOME";
    case SDL_CONTROLLER_BUTTON_START: return "START";
    case SDL_CONTROLLER_BUTTON_LEFTSTICK: return "L3";
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return "R3";
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return "L1";
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return "R1";
    case SDL_CONTROLLER_BUTTON_MISC1: return "M1";
    case SDL_CONTROLLER_BUTTON_PADDLE1: return "P1";
    case SDL_CONTROLLER_BUTTON_PADDLE2: return "P2";
    case SDL_CONTROLLER_BUTTON_PADDLE3: return "P3";
    case SDL_CONTROLLER_BUTTON_PADDLE4: return "P4";
    case SDL_CONTROLLER_BUTTON_TOUCHPAD: return "TOUCH";
    case PADBTN_LT: return "L2";
    case PADBTN_RT: return "R2";
    }
  return "?";
  }

const char *android_action_label(int action)
  {
  static char buf[ACT_COUNT][48];
  int s, n = 0;
  if (action < 0 || action >= ACT_COUNT)
    return "";
  buf[action][0] = 0;
  for (s = 0; s < ACT_SLOTS; s++)
    if (aset.map[action][s] >= 0)
      {
      if (n++)
        strcat(buf[action], " / ");
      strcat(buf[action], android_button_name(aset.map[action][s]));
      }
  if (n == 0)
    strcpy(buf[action], "-");
  return buf[action];
  }

static int pad_button(SDL_GameController *p, int b)
  {
  if (b == PADBTN_LT) return SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 12000;
  if (b == PADBTN_RT) return SDL_GameControllerGetAxis(p, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000;
  if (b < 0 || b >= SDL_CONTROLLER_BUTTON_MAX) return 0;
  return SDL_GameControllerGetButton(p, (SDL_GameControllerButton)b);
  }

static int action_down(SDL_GameController *p, int action)
  {
  int s;
  for (s = 0; s < ACT_SLOTS; s++)
    if (aset.map[action][s] >= 0 && pad_button(p, aset.map[action][s]))
      return 1;
  return 0;
  }

/* Bitmask of the buttons held on all pads (bit 30/31 = triggers). */
static unsigned int pads_held(void)
  {
  unsigned int m = 0;
  int i, b;
  for (i = 0; i < 8; i++)
    if (pads[i] != NULL)
      {
      for (b = 0; b < SDL_CONTROLLER_BUTTON_MAX && b < 30; b++)
        if (SDL_GameControllerGetButton(pads[i], (SDL_GameControllerButton)b))
          m |= 1u << b;
      if (pad_button(pads[i], PADBTN_LT)) m |= 1u << PADBTN_LT;
      if (pad_button(pads[i], PADBTN_RT)) m |= 1u << PADBTN_RT;
      }
  return m;
  }

/* ------------------------------------------------------------------ vibration */

#ifndef HOST_TEST
#include <jni.h>
/* Static methods of GishActivity: vibrateDevice(ms, amp) = the device's own motor (phones, Odin...),
   vibrateGamepad(index, ms, amp) = a gamepad's motors (SDL2 has no rumble on Android). */
static jclass vib_cls;
static jmethodID vib_dev, vib_pad;
static JNIEnv *vib_env(void)
  {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  if (env == NULL)
    return NULL;
  if (vib_cls == NULL)
    {
    jobject act = (jobject)SDL_AndroidGetActivity();
    jclass c;
    if (act == NULL)
      return NULL;
    c = (*env)->GetObjectClass(env, act);
    (*env)->DeleteLocalRef(env, act);
    if (c == NULL)
      return NULL;
    vib_dev = (*env)->GetStaticMethodID(env, c, "vibrateDevice", "(II)V");
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    vib_pad = (*env)->GetStaticMethodID(env, c, "vibrateGamepad", "(III)V");
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    vib_cls = (jclass)(*env)->NewGlobalRef(env, c);
    (*env)->DeleteLocalRef(env, c);
    }
  return env;
  }
static void device_vibrate(int ms, int amp)
  {
  JNIEnv *env = vib_env();
  if (env == NULL || vib_dev == NULL)
    return;
  (*env)->CallStaticVoidMethod(env, vib_cls, vib_dev, ms, amp);
  if ((*env)->ExceptionCheck(env))
    (*env)->ExceptionClear(env);
  }
static void pad_vibrate(int index, int ms, int amp)
  {
  JNIEnv *env = vib_env();
  if (env == NULL || vib_pad == NULL)
    return;
  (*env)->CallStaticVoidMethod(env, vib_cls, vib_pad, index, ms, amp);
  if ((*env)->ExceptionCheck(env))
    (*env)->ExceptionClear(env);
  }
#else
int host_vibrations;
static void device_vibrate(int ms, int amp) { host_vibrations++; printf("[vibrate] device %d ms, amp %d\n", ms, amp); }
static void pad_vibrate(int index, int ms, int amp) { host_vibrations++; printf("[vibrate] pad %d %d ms, amp %d\n", index, ms, amp); }
#endif

extern int android_versus_mode, android_multiplayer;
static int padslot(int i);
static Uint32 rumble_until;

/* Sends one pulse: k = strength 0..1 (already scaled by the setting), d = milliseconds. */
static void rumble_out(int player, float k, int d, int strong)
  {
  int i, any_pad = 0, amp;
  Uint16 lo, hi;
  if (k > 1.0f) k = 1.0f;
  lo = (Uint16)(k * 65535.0f);
  hi = (Uint16)(k * (strong ? 65535.0f : 40000.0f));
  amp = (int)(k * 255.0f) < 1 ? 1 : (int)(k * 255.0f);
  for (i = 0; i < 8; i++)
    if (pads[i] != NULL)
      {
      /* with several players only the pad of that player */
      if (player >= 0 && (android_versus_mode || android_multiplayer) && padslot(i) != player)
        continue;
      any_pad = 1;
      /* HIDAPI pads (Xbox, PlayStation, Switch...) rumble through SDL; the rest through Android */
      if (SDL_GameControllerRumble(pads[i], lo, hi, (Uint32)d) != 0)
        pad_vibrate(i, d, amp);
      }
  /* the device motor: player 1, or anyone when nobody uses a pad (touch) */
  if (player <= 0 || !any_pad)
    device_vibrate(d, amp);
  }

void android_rumble(int player, int strength)
  {
  static const float level[VIB_COUNT] = { 0.0f, 0.45f, 0.75f, 1.0f };
  static const int ms[4] = { 0, 90, 180, 420 };
  float k;
  int d;
  if (aset.vibrate <= VIB_OFF || aset.vibrate >= VIB_COUNT)
    return;
  if (strength < 1) strength = 1;
  if (strength > 3) strength = 3;
  /* a small hit right after a big one must not cut it short */
  if (strength < 3 && !SDL_TICKS_PASSED(SDL_GetTicks(), rumble_until))
    return;
  k = level[aset.vibrate] * (strength == 1 ? 0.55f : strength == 2 ? 0.8f : 1.0f);
  d = ms[strength];
  rumble_out(player, k, d, strength == 3);
  rumble_until = SDL_GetTicks() + (Uint32)d;
  }

/* Short effects (jump, heavy impacts): never cut a damage/death rumble and
   leave a small gap per player so rolling or bouncing does not buzz all the time. */
static Uint32 fx_next[4];
static void rumble_fx(int player, float k, int d, Uint32 gap)
  {
  static const float level[VIB_COUNT] = { 0.0f, 0.45f, 0.75f, 1.0f };
  Uint32 now = SDL_GetTicks();
  int p = player < 0 ? 0 : player & 3;
  if (aset.vibrate <= VIB_OFF || aset.vibrate >= VIB_COUNT)
    return;
  if (!SDL_TICKS_PASSED(now, rumble_until) || !SDL_TICKS_PASSED(now, fx_next[p]))
    return;
  rumble_out(player, level[aset.vibrate] * k, d, 0);
  fx_next[p] = now + (Uint32)d + gap;
  }

void android_rumble_jump(int player)
  {
  rumble_fx(player, 0.40f, 45, 120);
  }

void android_rumble_impact(int player, float force)
  {
  /* force = change of speed in one frame (the engine plays its thud from 0.025) */
  float k;
  int d;
  if (force < 0.025f)
    return;
  k = 0.35f + (force - 0.025f) * 6.0f;
  if (k > 1.0f) k = 1.0f;
  d = 50 + (int)(k * 110.0f);
  rumble_fx(player, k, d, 90);
  }

void android_rumble_damage(int player, int lost, int died)
  {
  if (died)
    android_rumble(player, 3);
  else if (lost >= 60)
    android_rumble(player, 2);
  else if (lost >= 8)
    android_rumble(player, 1);
  }

/* ------------------------------------------------------------------ touch controls */

enum { TB_DPAD, TB_JUMP, TB_STICK, TB_SLIDE, TB_HEAVY, TB_MENU, TB_PAUSE, TB_COUNT };
typedef struct { float x, y, r; } tbtn;
static tbtn tb[TB_COUNT];
static int tb_down[TB_COUNT];
static int tdir[4];               /* left right down up held by the touch d-pad */
static int touch_used = -1;       /* -1: not decided yet; 1: last input was a finger; 0: a pad */
static int touch_gameplay = 0;    /* frames left where the overlay belongs on screen */
static int touch_force_preview = 0;

static void touch_layout(int w, int h)
  {
  static const float sizes[4] = { 0.8f, 1.0f, 1.2f, 1.4f };
  float u = (float)h * sizes[aset.touch_size & 3];
  float m = (float)h * 0.04f;
  float r = u * 0.092f, o = u * 0.102f;
  float cx, cy;
  /* cross on the left, the four action bubbles in a square on the right (like the template) */
  tb[TB_DPAD].r = u * 0.21f;
  tb[TB_DPAD].x = m + tb[TB_DPAD].r;
  tb[TB_DPAD].y = h - m - tb[TB_DPAD].r;
  cx = w - m - o - r;
  cy = h - m - o - r;
  tb[TB_JUMP].x  = cx - o; tb[TB_JUMP].y  = cy - o;
  tb[TB_STICK].x = cx + o; tb[TB_STICK].y = cy - o;
  tb[TB_SLIDE].x = cx - o; tb[TB_SLIDE].y = cy + o;
  tb[TB_HEAVY].x = cx + o; tb[TB_HEAVY].y = cy + o;
  tb[TB_JUMP].r = tb[TB_HEAVY].r = tb[TB_STICK].r = tb[TB_SLIDE].r = r;
  tb[TB_MENU].r = tb[TB_PAUSE].r = r * 0.62f;
  tb[TB_MENU].x = w - m - tb[TB_MENU].r;          tb[TB_MENU].y = m + tb[TB_MENU].r;
  tb[TB_PAUSE].x = tb[TB_MENU].x - tb[TB_MENU].r * 2.6f; tb[TB_PAUSE].y = tb[TB_MENU].y;
  }

static int touch_visible(void)
  {
  if (aset.touch == TOUCH_OFF)
    return 0;
  if (aset.touch == TOUCH_ON)
    return 1;
  if (touch_used < 0)
    touch_used = SDL_NumJoysticks() == 0;
  return touch_used;
  }

static void touch_poll(unsigned char *kb, int gameplay, const SDL_Scancode *k)
  {
  int d, nd, f, nf, i, w = 0, h = 0;
  SDL_Window *win = SDL_GL_GetCurrentWindow();
  memset(tb_down, 0, sizeof(tb_down));
  memset(tdir, 0, sizeof(tdir));
  if (win == NULL)
    return;
  SDL_GL_GetDrawableSize(win, &w, &h);
  if (w <= 0 || h <= 0)
    return;
  touch_layout(w, h);
  nd = SDL_GetNumTouchDevices();
  for (d = 0; d < nd; d++)
    {
    SDL_TouchID id = SDL_GetTouchDevice(d);
    nf = SDL_GetNumTouchFingers(id);
    for (f = 0; f < nf; f++)
      {
      SDL_Finger *fg = SDL_GetTouchFinger(id, f);
      float px, py, dx, dy;
      int best = -1;
      float bestd = 1e9f;
      if (fg == NULL)
        continue;
      touch_used = 1;
      px = fg->x * w;
      py = fg->y * h;
      /* d-pad: a generous circle, 8 directions */
      dx = px - tb[TB_DPAD].x;
      dy = py - tb[TB_DPAD].y;
      if (dx * dx + dy * dy < (tb[TB_DPAD].r * 1.6f) * (tb[TB_DPAD].r * 1.6f) &&
          dx * dx + dy * dy > (tb[TB_DPAD].r * 0.18f) * (tb[TB_DPAD].r * 0.18f))
        {
        float a = atan2f(-dy, dx);   /* 0 = right, counter-clockwise */
        float deg = a * 57.29578f;
        if (deg < 0) deg += 360.0f;
        tb_down[TB_DPAD] = 1;
        if (deg < 67.5f || deg >= 292.5f) tdir[1] = 1;
        if (deg >= 22.5f && deg < 157.5f) tdir[3] = 1;
        if (deg >= 112.5f && deg < 247.5f) tdir[0] = 1;
        if (deg >= 202.5f && deg < 337.5f) tdir[2] = 1;
        continue;
        }
      for (i = TB_JUMP; i < TB_COUNT; i++)
        {
        float ex = px - tb[i].x, ey = py - tb[i].y, dd = ex * ex + ey * ey;
        float reach = tb[i].r * (i >= TB_MENU ? 1.5f : 1.25f);
        if (dd < reach * reach && dd < bestd)
          {
          bestd = dd;
          best = i;
          }
        }
      if (best >= 0)
        tb_down[best] = 1;
      }
    }
#ifdef HOST_TEST
  /* PC test: GISH_FAKE_TOUCH=r,u,jump... pretends those are being touched */
  if (getenv("GISH_FAKE_TOUCH"))
    {
    const char *e = getenv("GISH_FAKE_TOUCH");
    if (strstr(e, "l,")) tdir[0] = 1;
    if (strstr(e, "r,")) tdir[1] = 1;
    if (strstr(e, "d,")) tdir[2] = 1;
    if (strstr(e, "u,")) tdir[3] = 1;
    if (strstr(e, "jump")) tb_down[TB_JUMP] = 1;
    if (strstr(e, "heavy")) tb_down[TB_HEAVY] = 1;
    if (strstr(e, "pause")) tb_down[TB_PAUSE] = 1;
    }
#endif
  if (!gameplay || !touch_visible())
    return;
  if (tdir[0]) kb[k[0]] = 1;
  if (tdir[1]) kb[k[1]] = 1;
  if (tdir[2]) kb[k[2]] = 1;
  if (tdir[3]) kb[k[3]] = 1;
  if (tb_down[TB_STICK]) kb[k[4]] = 1;
  if (tb_down[TB_JUMP])  kb[k[5]] = 1;
  if (tb_down[TB_SLIDE]) kb[k[6]] = 1;
  if (tb_down[TB_HEAVY]) kb[k[7]] = 1;
  if (tb_down[TB_MENU])  kb[SDL_SCANCODE_ESCAPE] = 1;
  if (tb_down[TB_PAUSE]) kb[SDL_SCANCODE_P] = 1;
  }

/* ------------------------------------------------------------------ drawing helpers (window pixels) */

static void px_begin(int w, int h)
  {
  glPushAttrib(GL_ALL_ATTRIB_BITS);
  glMatrixMode(GL_TEXTURE);    glPushMatrix(); glLoadIdentity();
  glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
  glOrtho(0, w, h, 0, -1, 1);
  glMatrixMode(GL_MODELVIEW);  glPushMatrix(); glLoadIdentity();
  glViewport(0, 0, w, h);
  glDisable(GL_DEPTH_TEST);
  glDisable(GL_CULL_FACE);
  glDisable(GL_LIGHTING);
  glDisable(GL_ALPHA_TEST);
  glDisable(GL_FOG);
  glDisable(GL_STENCIL_TEST);
  glDisable(GL_SCISSOR_TEST);
  if (glext.multitexture)
    {
    glActiveTextureARB(GL_TEXTURE1_ARB);
    glDisable(GL_TEXTURE_2D);
    glActiveTextureARB(GL_TEXTURE0_ARB);
    }
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  }

static void px_end(void)
  {
  glMatrixMode(GL_MODELVIEW);  glPopMatrix();
  glMatrixMode(GL_PROJECTION); glPopMatrix();
  glMatrixMode(GL_TEXTURE);    glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
  glPopAttrib();
  }

static void px_circle(float cx, float cy, float r, float red, float g, float b, float a, int filled)
  {
  int i;
  glDisable(GL_TEXTURE_2D);
  glColor4f(red, g, b, a);
  glBegin(filled ? GL_TRIANGLE_FAN : GL_LINE_LOOP);
  if (filled) glVertex2f(cx, cy);
  for (i = 0; i <= 36; i++)
    {
    float t = i * 6.2831853f / 36.0f;
    glVertex2f(cx + cosf(t) * r, cy + sinf(t) * r);
    }
  glEnd();
  }

static void px_ring(float cx, float cy, float r, float th, float red, float g, float b, float a)
  {
  int i;
  glDisable(GL_TEXTURE_2D);
  glColor4f(red, g, b, a);
  glBegin(GL_TRIANGLE_STRIP);
  for (i = 0; i <= 36; i++)
    {
    float t = i * 6.2831853f / 36.0f, c = cosf(t), s = sinf(t);
    glVertex2f(cx + c * r, cy + s * r);
    glVertex2f(cx + c * (r - th), cy + s * (r - th));
    }
  glEnd();
  }

static void px_tri(float x0, float y0, float x1, float y1, float x2, float y2, float a)
  {
  glDisable(GL_TEXTURE_2D);
  glColor4f(1, 1, 1, a);
  glBegin(GL_TRIANGLES);
  glVertex2f(x0, y0); glVertex2f(x1, y1); glVertex2f(x2, y2);
  glEnd();
  }

/* Touch buttons drawn from assets/touch.png (made from the template by tools/touch/make_touch.py):
   cross 512x512 at (0,0); jump, stick, slide, heavy, pause, menu 256x256 each. */
static GLuint touch_tex;
static int touch_tex_failed;
static const float tb_uv[TB_COUNT][4] = {
  { 0.0f, 0.0f, 0.5f, 0.5f },        /* d-pad */
  { 0.5f, 0.0f, 0.75f, 0.25f },      /* jump */
  { 0.75f, 0.0f, 1.0f, 0.25f },      /* stick */
  { 0.5f, 0.25f, 0.75f, 0.5f },      /* slide */
  { 0.75f, 0.25f, 1.0f, 0.5f },      /* heavy */
  { 0.25f, 0.5f, 0.5f, 0.75f },      /* menu */
  { 0.0f, 0.5f, 0.25f, 0.75f } };    /* pause */

static int touch_texture(void)
  {
  unsigned int *rgba = NULL, *lv;
  int w = 0, h = 0, lw, lh, level, x, y;
  if (touch_tex != 0 && glIsTexture(touch_tex))
    return 1;
  if (touch_tex_failed)
    return 0;
  if (loadtexturepng("touch.png", &rgba, &w, &h) != 0 || rgba == NULL || w != 1024 || h != 1024)
    {
    touch_tex_failed = 1;
    if (rgba) free(rgba);
    return 0;
    }
  glGenTextures(1, &touch_tex);
  glBindTexture(GL_TEXTURE_2D, touch_tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  /* mipmaps by hand (2x2 average), the buttons are shown much smaller than the art */
  lv = rgba; lw = w; lh = h;
  for (level = 0; ; level++)
    {
    glTexImage2D(GL_TEXTURE_2D, level, GL_RGBA, lw, lh, 0, GL_RGBA, GL_UNSIGNED_BYTE, lv);
    if (lw == 1 && lh == 1)
      break;
    {
    int nw = lw > 1 ? lw / 2 : 1, nh = lh > 1 ? lh / 2 : 1;
    unsigned char *src = (unsigned char *)lv, *dst;
    unsigned int *next = (unsigned int *)malloc((size_t)nw * nh * 4);
    if (next == NULL)
      break;
    dst = (unsigned char *)next;
    for (y = 0; y < nh; y++)
      for (x = 0; x < nw; x++)
        {
        int c, x0 = x * 2, y0 = y * 2, x1 = x0 + (lw > 1), y1 = y0 + (lh > 1);
        for (c = 0; c < 4; c++)
          dst[(y * nw + x) * 4 + c] = (unsigned char)((src[(y0 * lw + x0) * 4 + c] + src[(y0 * lw + x1) * 4 + c] +
                                                       src[(y1 * lw + x0) * 4 + c] + src[(y1 * lw + x1) * 4 + c] + 2) / 4);
        }
    if (lv != rgba)
      free(lv);
    lv = next; lw = nw; lh = nh;
    }
    }
  if (lv != rgba)
    free(lv);
  free(rgba);
  return 1;
  }

/* part (su0..sv1 inside the sprite, 0..1) of a sprite, drawn in the square cx,cy +- half */
static void px_sprite(int i, float cx, float cy, float half, float su0, float sv0, float su1, float sv1, float a)
  {
  const float *uv = tb_uv[i];
  float du = uv[2] - uv[0], dv = uv[3] - uv[1];
  float x0 = cx - half + su0 * half * 2, x1 = cx - half + su1 * half * 2;
  float y0 = cy - half + sv0 * half * 2, y1 = cy - half + sv1 * half * 2;
  float u0 = uv[0] + su0 * du, u1 = uv[0] + su1 * du, v0 = uv[1] + sv0 * dv, v1 = uv[1] + sv1 * dv;
  glColor4f(1, 1, 1, a);
  glBegin(GL_QUADS);
  glTexCoord2f(u0, v0); glVertex2f(x0, y0);
  glTexCoord2f(u1, v0); glVertex2f(x1, y0);
  glTexCoord2f(u1, v1); glVertex2f(x1, y1);
  glTexCoord2f(u0, v1); glVertex2f(x0, y1);
  glEnd();
  }

static void draw_touch_fallback(float A)
  {
  int i;
  float r = tb[TB_DPAD].r, cx = tb[TB_DPAD].x, cy = tb[TB_DPAD].y;
  float s = r * 0.22f, o = r * 0.78f;
  px_circle(cx, cy, r, 0, 0, 0, 0.30f * A, 1);
  px_ring(cx, cy, r, r * 0.06f, 1, 1, 1, 0.55f * A);
  px_tri(cx, cy - o - s, cx - s, cy - o + s * 0.4f, cx + s, cy - o + s * 0.4f, tdir[3] ? 1 : 0.75f * A);
  px_tri(cx, cy + o + s, cx - s, cy + o - s * 0.4f, cx + s, cy + o - s * 0.4f, tdir[2] ? 1 : 0.75f * A);
  px_tri(cx - o - s, cy, cx - o + s * 0.4f, cy - s, cx - o + s * 0.4f, cy + s, tdir[0] ? 1 : 0.75f * A);
  px_tri(cx + o + s, cy, cx + o - s * 0.4f, cy - s, cx + o - s * 0.4f, cy + s, tdir[1] ? 1 : 0.75f * A);
  for (i = TB_JUMP; i < TB_COUNT; i++)
    {
    px_circle(tb[i].x, tb[i].y, tb[i].r, 0, 0, 0, (tb_down[i] ? 0.8f : 0.3f) * A, 1);
    px_ring(tb[i].x, tb[i].y, tb[i].r, tb[i].r * 0.08f, 1, 1, 0.3f, tb_down[i] ? 1 : 0.6f * A);
    }
  }

static void draw_touch(int w, int h)
  {
  static const float alphas[5] = { 0, 0.25f, 0.5f, 0.75f, 1.0f };
  /* the arm of the cross under the finger (left, right, down, up) */
  static const float arm[4][4] = {
    { 0.0f, 0.31f, 0.40f, 0.69f }, { 0.60f, 0.31f, 1.0f, 0.69f },
    { 0.31f, 0.60f, 0.69f, 1.0f }, { 0.31f, 0.0f, 0.69f, 0.40f } };
  float A = alphas[(aset.touch_alpha >= 1 && aset.touch_alpha <= 4) ? aset.touch_alpha : 2];
  int i, d;
  float half;
  touch_layout(w, h);
  px_begin(w, h);
  if (!touch_texture())
    {
    draw_touch_fallback(A);
    px_end();
    return;
    }
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, touch_tex);
  /* cross: see-through, only the touched directions light up */
  half = tb[TB_DPAD].r * 1.08f;
  px_sprite(TB_DPAD, tb[TB_DPAD].x, tb[TB_DPAD].y, half, 0, 0, 1, 1, A);
  for (d = 0; d < 4; d++)
    if (tdir[d])
      {
      px_sprite(TB_DPAD, tb[TB_DPAD].x, tb[TB_DPAD].y, half, arm[d][0], arm[d][1], arm[d][2], arm[d][3], 1.0f);
      glBlendFunc(GL_SRC_ALPHA, GL_ONE);
      px_sprite(TB_DPAD, tb[TB_DPAD].x, tb[TB_DPAD].y, half, arm[d][0], arm[d][1], arm[d][2], arm[d][3], 0.45f);
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
      }
  /* bubbles: see-through until pressed, then solid and a little bigger */
  for (i = TB_JUMP; i < TB_COUNT; i++)
    {
    half = tb[i].r * 1.12f * (tb_down[i] ? 1.1f : 1.0f);
    px_sprite(i, tb[i].x, tb[i].y, half, 0, 0, 1, 1, tb_down[i] ? 1.0f : A);
    if (tb_down[i])
      {
      glBlendFunc(GL_SRC_ALPHA, GL_ONE);
      px_sprite(i, tb[i].x, tb[i].y, half, 0, 0, 1, 1, 0.3f);
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
      }
    }
  px_end();
  }

/* ------------------------------------------------------------------ picture filters */

static GLuint pp_prog, pp_tex;
static int pp_w, pp_h, pp_failed;
static GLint u_tex, u_res, u_filt, u_pal, u_k;

static const char *pp_vs =
  "varying vec2 uv;\n"
  "void main(){ gl_Position = gl_Vertex; uv = gl_MultiTexCoord0.xy; }\n";

static const char *pp_fs =
  "uniform sampler2D tex;\n"
  "uniform vec2 res;\n"
  "uniform float filt;\n"
  "uniform float pal;\n"
  "uniform float k;\n"
  "varying vec2 uv;\n"
  "vec3 grade(vec3 c){\n"
  "  float y = dot(c, vec3(0.299,0.587,0.114));\n"
  "  if (pal < 0.5) return c;\n"
  "  if (pal < 1.5) { c = 0.063 + c*0.878; y = dot(c, vec3(0.299,0.587,0.114)); c = vec3(y) + (c-vec3(y))*0.82; c.r += 0.03; c.b -= 0.024; return c; }\n"
  "  if (pal < 2.5) { c = pow(max(c,vec3(0.0)), vec3(1.15)); y = dot(c, vec3(0.299,0.587,0.114)); return vec3(y) + (c-vec3(y))*1.28; }\n"
  "  if (pal < 3.5) { c = 0.024 + c*0.9; y = dot(c, vec3(0.299,0.587,0.114)); float t = 1.0-y; c = vec3(y) + (c-vec3(y))*0.9; c += vec3(-0.086,-0.024,0.10)*t; return c; }\n"
  "  if (pal < 4.5) { return vec3(0.10+0.95*y, 0.06+0.80*y, 0.03+0.58*y); }\n"
  "  if (pal < 5.5) { float yy = y*255.0;\n"
  "    if (yy < 40.0) return vec3(0.059,0.220,0.059);\n"
  "    if (yy < 110.0) return vec3(0.188,0.384,0.188);\n"
  "    if (yy < 185.0) return vec3(0.545,0.675,0.059);\n"
  "    return vec3(0.608,0.737,0.059); }\n"
  "  return vec3(y);\n"
  "}\n"
  "void main(){\n"
  "  vec2 p = uv;\n"
  "  float vig = 1.0;\n"
  "  if (filt > 3.5 && filt < 4.5) {\n"
  "    vec2 q = p*2.0-1.0;\n"
  "    q.x /= (1.0 - 0.045*q.y*q.y);\n"
  "    q.y /= (1.0 - 0.045*q.x*q.x);\n"
  "    if (abs(q.x) > 1.0 || abs(q.y) > 1.0) { gl_FragColor = vec4(0.0,0.0,0.0,1.0); return; }\n"
  "    vig = 1.0 - 0.35*q.x*q.x*q.y*q.y - 0.06*dot(q,q);\n"
  "    p = q*0.5+0.5;\n"
  "  }\n"
  "  vec2 px = 1.0/res;\n"
  "  vec3 c = texture2D(tex, p).rgb;\n"
  "  if (filt > 0.5 && filt < 1.5) {\n"
  "    vec3 n = texture2D(tex, p+vec2(px.x,0.0)).rgb + texture2D(tex, p-vec2(px.x,0.0)).rgb\n"
  "           + texture2D(tex, p+vec2(0.0,px.y)).rgb + texture2D(tex, p-vec2(0.0,px.y)).rgb;\n"
  "    c = c*0.4 + n*0.15;\n"
  "  }\n"
  "  c = grade(c);\n"
  "  float line = p.y*res.y/k;\n"
  "  float t = fract(line) - 0.5;\n"
  "  if (filt > 1.5 && filt < 2.5) {\n"
  "    float beam = 0.5 + 0.5*exp(-t*t/(2.0*0.06));\n"
  "    c *= beam*1.12;\n"
  "  }\n"
  "  if (filt > 2.5 && filt < 4.5) {\n"
  "    vec3 g = grade((texture2D(tex, p+vec2(px.x*1.5,0.0)).rgb + texture2D(tex, p-vec2(px.x*1.5,0.0)).rgb\n"
  "           + texture2D(tex, p+vec2(0.0,px.y*1.5)).rgb + texture2D(tex, p-vec2(0.0,px.y*1.5)).rgb)*0.25);\n"
  "    float beam = 0.38 + 0.62*exp(-t*t/(2.0*0.04));\n"
  "    float s = mod(floor(gl_FragCoord.x), 3.0);\n"
  "    vec3 m = vec3(0.78);\n"
  "    if (s < 0.5) m.r = 1.0; else if (s < 1.5) m.g = 1.0; else m.b = 1.0;\n"
  "    c = c*beam*m*1.05 + g*0.28;\n"
  "  }\n"
  "  if (filt > 4.5) {\n"
  "    vec2 cell = fract(gl_FragCoord.xy / k);\n"
  "    float gx = step(cell.x, 1.0/k + 0.001), gy = step(cell.y, 1.0/k + 0.001);\n"
  "    c *= (1.0 - 0.32*max(gx, gy)) * 1.08;\n"
  "  }\n"
  "  gl_FragColor = vec4(clamp(c*vig, 0.0, 1.0), 1.0);\n"
  "}\n";

static GLuint pp_shader(GLenum type, const char *src)
  {
  GLint ok = 0;
  GLuint s = glCreateShader(type);
  glShaderSource(s, 1, &src, NULL);
  glCompileShader(s);
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok)
    {
    char log[1024];
    glGetShaderInfoLog(s, sizeof(log), NULL, log);
    printf("filter shader error: %s\n", log);
    glDeleteShader(s);
    return 0;
    }
  return s;
  }

static int pp_setup(int w, int h)
  {
  if (pp_failed)
    return 0;
  if (pp_prog == 0)
    {
    GLint ok = 0;
    GLuint vs = pp_shader(GL_VERTEX_SHADER, pp_vs), fs = pp_shader(GL_FRAGMENT_SHADER, pp_fs);
    if (!vs || !fs)
      {
      pp_failed = 1;
      return 0;
      }
    pp_prog = glCreateProgram();
    glAttachShader(pp_prog, vs);
    glAttachShader(pp_prog, fs);
    glLinkProgram(pp_prog);
    glGetProgramiv(pp_prog, GL_LINK_STATUS, &ok);
    if (!ok)
      {
      char log[1024];
      glGetProgramInfoLog(pp_prog, sizeof(log), NULL, log);
      printf("filter link error: %s\n", log);
      pp_failed = 1;
      return 0;
      }
    u_tex = glGetUniformLocation(pp_prog, "tex");
    u_res = glGetUniformLocation(pp_prog, "res");
    u_filt = glGetUniformLocation(pp_prog, "filt");
    u_pal = glGetUniformLocation(pp_prog, "pal");
    u_k = glGetUniformLocation(pp_prog, "k");
    }
  if (pp_tex == 0 || pp_w != w || pp_h != h)
    {
    if (pp_tex == 0)
      glGenTextures(1, &pp_tex);
    glBindTexture(GL_TEXTURE_2D, pp_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    pp_w = w;
    pp_h = h;
    }
  return 1;
  }

static void postprocess(int w, int h)
  {
  float k;
  if (!pp_setup(w, h))
    return;
  px_begin(w, h);
  glDisable(GL_BLEND);
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, pp_tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, aset.filter == FILTER_CRT_CURVED ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, aset.filter == FILTER_CRT_CURVED ? GL_LINEAR : GL_NEAREST);
  glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, w, h);
  k = (float)h / 240.0f;
  if (aset.filter == FILTER_LCD) k = (float)h / 270.0f;
  if (k < 2.0f) k = 2.0f;
  glUseProgram(pp_prog);
  glUniform1i(u_tex, 0);
  glUniform2f(u_res, (float)w, (float)h);
  glUniform1f(u_filt, (float)aset.filter);
  glUniform1f(u_pal, (float)aset.palette);
  glUniform1f(u_k, k);
  glMatrixMode(GL_PROJECTION); glLoadIdentity();
  glColor4f(1, 1, 1, 1);
  glBegin(GL_QUADS);
  glTexCoord2f(0, 0); glVertex2f(-1, -1);
  glTexCoord2f(1, 0); glVertex2f(1, -1);
  glTexCoord2f(1, 1); glVertex2f(1, 1);
  glTexCoord2f(0, 1); glVertex2f(-1, 1);
  glEnd();
  glUseProgram(0);
  px_end();
  }

void android_swap(struct SDL_Window *window)
  {
  int w = 0, h = 0;
  SDL_GL_GetDrawableSize((SDL_Window *)window, &w, &h);
  if (w > 0 && h > 0 && !windowinfo.minimized)
    {
    if (aset.filter != FILTER_NONE || aset.palette != PAL_ORIGINAL)
      postprocess(w, h);
    if ((touch_gameplay > 0 && touch_visible()) || touch_force_preview)
      draw_touch(w, h);
    }
  if (touch_gameplay > 0)
    touch_gameplay--;
  SDL_GL_SwapWindow((SDL_Window *)window);
  }

/* ------------------------------------------------------------------ story levels */

int android_world_levels(int world)
  {
  return world == 5 ? 6 : 7;
  }

int android_levelnum(int world, int level)
  {
  return (world - 1) * 7 + level;
  }

/* ------------------------------------------------------------------ Options pages */

static const char *lang_name(int l)
  {
  static char names[LANG_COUNT][24];
  static const char *src[LANG_COUNT] = { "English", "Español", "Português", "Italiano" };
  if (names[l][0] == 0)
    to_font(src[l], names[l], sizeof(names[l]));
  return names[l];
  }

static const char *action_name(int a)
  {
  switch (a)
    {
    case ACT_JUMP:  return T4("Jump", "Saltar", "Pular", "Saltare");
    case ACT_STICK: return T4("Stick", "Pegarse", "Grudar", "Attaccarsi");
    case ACT_SLIDE: return T4("Slide", "Deslizarse", "Deslizar", "Scivolare");
    case ACT_HEAVY: return T4("Heavy", "Pesado", "Pesado", "Pesante");
    case ACT_PAUSE: return T4("Pause", "Pausa", "Pausa", "Pausa");
    }
  return "";
  }

static void page_begin(void)
  {
  glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  numofmenuitems = 0;
  createmenuitem(TXT_BACK, 0, 0, 16, 1.0f, 1.0f, 1.0f, 1.0f);
  setmenuitem(MO_HOTKEY, SCAN_ESC);
  }

static void page_input(void)
  {
  checksystemmessages();
  checkkeyboard();
  checkmouse();
  checkjoystick();
  checkmenuitems();
  setuptextdisplay();
  }

static void page_end(void)
  {
  drawmenuitems();
  drawmousecursor(768 + font.cursornum, mouse.x, mouse.y, 16, 1.0f, 1.0f, 1.0f, 1.0f);
  android_swap(globalwindow);
  }

/* A (or a tap) moves a value forward, LEFT/RIGHT move it while the item is selected. */
static int cycle(int item, int *v, int lo, int hi)
  {
  int old = *v, n = hi - lo + 1;
  if (item < 0)
    return 0;
  if (menuitem[item].active)
    {
    *v = lo + ((*v - lo + 1) % n);
    menuitem[item].active = 0;
    }
  if (joystickmenu && joymenunum == item)
    {
    if (keyboard[SCAN_LEFT] && !prevkeyboard[SCAN_LEFT])
      *v = lo + ((*v - lo + n - 1) % n);
    if (keyboard[SCAN_RIGHT] && !prevkeyboard[SCAN_RIGHT])
      *v = lo + ((*v - lo + 1) % n);
    }
  return *v != old;
  }

static int toggle_item(int item, int *v)
  {
  if (item >= 0 && menuitem[item].active)
    {
    *v = !*v;
    menuitem[item].active = 0;
    return 1;
    }
  if (item >= 0 && joystickmenu && joymenunum == item &&
      ((keyboard[SCAN_LEFT] && !prevkeyboard[SCAN_LEFT]) || (keyboard[SCAN_RIGHT] && !prevkeyboard[SCAN_RIGHT])))
    {
    *v = !*v;
    return 1;
    }
  return 0;
  }

static const char *onoff(int v)
  {
  return v ? T4("On", "Sí", "Sim", "Sì") : T4("Off", "No", "Não", "No");
  }

static char lbuf[16][160];
static const char *lab(int slot, const char *a, const char *b)
  {
  snprintf(lbuf[slot], sizeof(lbuf[slot]), "%s%s", a, b);
  return lbuf[slot];
  }

int android_capture_buttons(int action)
  {
  int got[ACT_SLOTS], n = 0, i, s, a, done = 0, cancelled = 0;
  unsigned int prev, held;
  Uint32 start = SDL_GetTicks(), last = 0;

  for (i = 0; i < ACT_SLOTS; i++)
    got[i] = -1;
  /* the button that opened this page must be released first */
  prev = 0xFFFFFFFFu;
  while (!done && !windowinfo.shutdown)
    {
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    numofmenuitems = 0;
    checksystemmessages();
    checkkeyboard();
    setuptextdisplay();
    held = pads_held();
    if (prev == 0xFFFFFFFFu)
      {
      if (held == 0 || SDL_GetTicks() - start > 4000)
        prev = held;
      }
    else
      {
      unsigned int fresh = held & ~prev;
      for (i = 0; i < 32; i++)
        if (fresh & (1u << i))
          {
          if (i == SDL_CONTROLLER_BUTTON_START)
            done = 1;
          else if (i >= SDL_CONTROLLER_BUTTON_DPAD_UP && i <= SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
            ;
          else if (n < ACT_SLOTS)
            {
            for (s = 0; s < n; s++)
              if (got[s] == i)
                break;
            if (s == n)
              got[n++] = i;
            last = SDL_GetTicks();
            }
          }
      prev = held;
      if (n == ACT_SLOTS && held == 0)
        done = 1;
      if (n > 0 && held == 0 && SDL_GetTicks() - last > 6000)
        done = 1;
      }
    if ((keyboard[SDL_SCANCODE_ESCAPE] && !prevkeyboard[SDL_SCANCODE_ESCAPE] && held == 0) ||
        (mouse.lmb && !prevmouse.lmb))
      {
      cancelled = 1;
      done = 1;
      }

    drawtext("/s", 320 | TEXT_CENTER, 140, 16, 1.0f, 1.0f, 0.5f, 1.0f, action_name(action));
    drawtext(T4("Press the buttons for this action (up to 3)", "Pulsa los botones para esta acción (hasta 3)",
                "Aperte os botões para esta ação (até 3)", "Premi i tasti per questa azione (fino a 3)"),
             320 | TEXT_CENTER, 190, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    drawtext(T4("START: done", "START: terminar", "START: concluir", "START: fine"),
             320 | TEXT_CENTER, 210, 12, 0.75f, 0.75f, 0.75f, 1.0f);
    drawtext(T4("Tap the screen to cancel", "Toca la pantalla para cancelar", "Toque na tela para cancelar", "Tocca lo schermo per annullare"),
             320 | TEXT_CENTER, 226, 10, 0.6f, 0.6f, 0.6f, 1.0f);
    for (s = 0; s < n; s++)
      drawtext("/s", (320 - (n - 1) * 48 + s * 96) | TEXT_CENTER, 280, 16, 1.0f, 1.0f, 1.0f, 1.0f, android_button_name(got[s]));
    android_swap(globalwindow);
    }
  if (cancelled || n == 0)
    return 0;
  /* a button belongs to one action only */
  for (a = 0; a < ACT_COUNT; a++)
    if (a != action)
      for (s = 0; s < ACT_SLOTS; s++)
        for (i = 0; i < n; i++)
          if (aset.map[a][s] == got[i])
            aset.map[a][s] = -1;
  for (s = 0; s < ACT_SLOTS; s++)
    aset.map[action][s] = got[s];
  return 1;
  }

static void controls_page(void)
  {
  int a, items[ACT_COUNT], reset, y;
  resetmenuitems();
  joymenunum = 1;
  while (!menuitem[0].active && !windowinfo.shutdown)
    {
    page_begin();
    y = 120;
    for (a = 0; a < ACT_COUNT; a++, y += 20)
      items[a] = createmenuitem((char *)android_action_label(a), 340, y, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    reset = createmenuitem((char *)T4("Restore defaults", "Restaurar por defecto", "Restaurar padrão", "Ripristina predefiniti"),
                           320 | TEXT_CENTER, y + 12, 12, 1.0f, 1.0f, 1.0f, 1.0f);
    page_input();
    drawtext(T4("Gamepad controls", "Controles del mando", "Controles do comando", "Comandi del controller"),
             320 | TEXT_CENTER, 48, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    drawtext(T4("Choose an action and press its new buttons", "Elige una acción y pulsa sus botones nuevos",
                "Escolha uma ação e aperte os novos botões", "Scegli un'azione e premi i nuovi tasti"),
             320 | TEXT_CENTER, 80, 10, 0.75f, 0.75f, 0.75f, 1.0f);
    for (a = 0, y = 120; a < ACT_COUNT; a++, y += 20)
      drawtext("/s", 300 | TEXT_END, y, 16, 0.75f, 0.75f, 0.75f, 1.0f, action_name(a));
    y += 50;
    drawtext(T4("Move: D-pad // left stick     START: menu", "Mover: cruceta // stick izquierdo     START: menú",
                "Mover: direcional // analógico esq.     START: menu", "Muovi: croce // levetta sinistra     START: menu"),
             320 | TEXT_CENTER, y, 10, 0.75f, 0.75f, 0.75f, 1.0f);
    drawtext(T4("In menus: A accept, B back, L1//R1 yes//no", "En menús: A aceptar, B atrás, L1//R1 sí//no",
                "Nos menus: A aceitar, B voltar, L1//R1 sim//não", "Nei menu: A conferma, B indietro, L1//R1 sì//no"),
             320 | TEXT_CENTER, y + 14, 10, 0.75f, 0.75f, 0.75f, 1.0f);
    drawtext(T4("Gamepads connected: /i", "Mandos conectados: /i", "Comandos conectados: /i", "Controller collegati: /i"), 320 | TEXT_CENTER, y + 36, 10, 0.6f, 0.6f, 0.6f, 1.0f, numofjoysticks);
    page_end();
    for (a = 0; a < ACT_COUNT; a++)
      if (menuitem[items[a]].active)
        {
        menuitem[items[a]].active = 0;
        android_capture_buttons(a);
        }
    if (menuitem[reset].active)
      {
      menuitem[reset].active = 0;
      android_map_defaults();
      }
    }
  resetmenuitems();
  android_settings_save();
  }

static void touch_page(void)
  {
  int show, alpha, size;
  static const char *pct_a[5] = { "", "25%", "50%", "75%", "100%" };
  static const char *pct_s[4] = { "80%", "100%", "120%", "140%" };
  const char *modes[3];
  resetmenuitems();
  joymenunum = 1;
  touch_force_preview = 1;
  while (!menuitem[0].active && !windowinfo.shutdown)
    {
    modes[0] = T4("Automatic", "Automático", "Automático", "Automatico");
    modes[1] = T4("Always", "Siempre", "Sempre", "Sempre");
    modes[2] = T4("Never", "Nunca", "Nunca", "Mai");
    page_begin();
    show = createmenuitem((char *)lab(0, T4("Show: ", "Mostrar: ", "Mostrar: ", "Mostra: "), modes[aset.touch]), 48, 96, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    alpha = createmenuitem((char *)lab(1, T4("Opacity: ", "Opacidad: ", "Opacidade: ", "Opacità: "), pct_a[aset.touch_alpha]), 48, 116, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    size = createmenuitem((char *)lab(2, T4("Size: ", "Tamaño: ", "Tamanho: ", "Dimensione: "), pct_s[aset.touch_size]), 48, 136, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    page_input();
    drawtext(T4("Touch controls", "Controles táctiles", "Controles de toque", "Comandi touch"), 320 | TEXT_CENTER, 48, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    drawtext(T4("Automatic: they appear when you touch the screen", "Automático: aparecen al tocar la pantalla",
                "Automático: aparecem ao tocar na tela", "Automatico: compaiono toccando lo schermo"),
             48, 176, 10, 0.75f, 0.75f, 0.75f, 1.0f);
    drawtext(T4("and hide when you use a gamepad.", "y se ocultan al usar un mando.",
                "e somem ao usar um comando.", "e spariscono usando un controller."),
             48, 190, 10, 0.75f, 0.75f, 0.75f, 1.0f);
    page_end();
    if (cycle(show, &aset.touch, 0, TOUCH_COUNT - 1) && aset.touch == TOUCH_AUTO)
      touch_used = 1;
    cycle(alpha, &aset.touch_alpha, 1, 4);
    cycle(size, &aset.touch_size, 0, 3);
    }
  touch_force_preview = 0;
  resetmenuitems();
  android_settings_save();
  }

static void picture_page(void)
  {
  int fi, pa;
  const char *fn[FILTER_COUNT], *pn[PAL_COUNT];
  resetmenuitems();
  joymenunum = 1;
  while (!menuitem[0].active && !windowinfo.shutdown)
    {
    fn[FILTER_NONE] = T4("Sharp", "Nítido", "Nítido", "Nitido");
    fn[FILTER_SMOOTH] = T4("Smooth", "Suave", "Suave", "Morbido");
    fn[FILTER_SCANLINES] = "Scanlines";
    fn[FILTER_CRT] = "CRT";
    fn[FILTER_CRT_CURVED] = T4("Curved CRT", "CRT curvo", "CRT curvo", "CRT curvo");
    fn[FILTER_LCD] = "LCD";
    pn[PAL_ORIGINAL] = "Original";
    pn[PAL_TV] = T4("Old TV", "Tele antigua", "TV antiga", "TV d'epoca");
    pn[PAL_VIVID] = T4("Vivid", "Vivos", "Vivas", "Vivaci");
    pn[PAL_NIGHT] = T4("Night", "Nocturna", "Noturna", "Notturna");
    pn[PAL_SEPIA] = T4("Sepia", "Sepia", "Sépia", "Seppia");
    pn[PAL_GREEN] = T4("Green screen", "Pantalla verde", "Tela verde", "Schermo verde");
    pn[PAL_GRAY] = T4("Black & white", "Blanco y negro", "Preto e branco", "Bianco e nero");
    page_begin();
    fi = createmenuitem((char *)lab(0, T4("Filter: ", "Filtro: ", "Filtro: ", "Filtro: "), fn[aset.filter]), 48, 96, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    pa = createmenuitem((char *)lab(1, T4("Colours: ", "Colores: ", "Cores: ", "Colori: "), pn[aset.palette]), 48, 116, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    page_input();
    drawtext(T4("Picture", "Imagen", "Imagem", "Immagine"), 320 | TEXT_CENTER, 48, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    drawtext(T4("LEFT//RIGHT or A change the value. You see the result here.", "IZQ.//DER. o A cambian el valor. El resultado se ve aquí.",
                "ESQ.//DIR. ou A mudam o valor. O resultado aparece aqui.", "SIN.//DES. o A cambiano il valore. Il risultato si vede qui."),
             48, 150, 10, 0.75f, 0.75f, 0.75f, 1.0f);
    /* a colour test card, so the colours and the filter can be judged */
    {
    static const float bars[8][3] = { {1,1,1}, {1,1,0}, {0,1,1}, {0,1,0}, {1,0,1}, {1,0,0}, {0,0,1}, {0.1f,0.1f,0.1f} };
    int b;
    float vec[3];
    glDisable(GL_TEXTURE_2D);
    for (b = 0; b < 8; b++)
      {
      glColor4f(bars[b][0], bars[b][1], bars[b][2], 1.0f);
      glBegin(GL_QUADS);
      vec[0] = 128.0f + b * 48.0f; vec[1] = 200.0f; convertscreenvertex(vec, font.sizex, font.sizey); glVertex3fv(vec);
      vec[0] = 176.0f + b * 48.0f; vec[1] = 200.0f; convertscreenvertex(vec, font.sizex, font.sizey); glVertex3fv(vec);
      vec[0] = 176.0f + b * 48.0f; vec[1] = 300.0f; convertscreenvertex(vec, font.sizex, font.sizey); glVertex3fv(vec);
      vec[0] = 128.0f + b * 48.0f; vec[1] = 300.0f; convertscreenvertex(vec, font.sizex, font.sizey); glVertex3fv(vec);
      glEnd();
      }
    for (b = 0; b < 16; b++)
      {
      float g = b / 15.0f;
      glColor4f(g, g, g, 1.0f);
      glBegin(GL_QUADS);
      vec[0] = 128.0f + b * 24.0f; vec[1] = 300.0f; convertscreenvertex(vec, font.sizex, font.sizey); glVertex3fv(vec);
      vec[0] = 152.0f + b * 24.0f; vec[1] = 300.0f; convertscreenvertex(vec, font.sizex, font.sizey); glVertex3fv(vec);
      vec[0] = 152.0f + b * 24.0f; vec[1] = 340.0f; convertscreenvertex(vec, font.sizex, font.sizey); glVertex3fv(vec);
      vec[0] = 128.0f + b * 24.0f; vec[1] = 340.0f; convertscreenvertex(vec, font.sizex, font.sizey); glVertex3fv(vec);
      glEnd();
      }
    glEnable(GL_TEXTURE_2D);
    }
    page_end();
    cycle(fi, &aset.filter, 0, FILTER_COUNT - 1);
    cycle(pa, &aset.palette, 0, PAL_COUNT - 1);
    }
  resetmenuitems();
  android_settings_save();
  }

/* Starts the story at the chosen level with the current profile (like "Continue"). */
static void play_story_level(int levelnum)
  {
  int pn = playernum;
  if (pn < 0)
    for (pn = 0; pn < 8 && player[pn].name[0] == 0; pn++)
      ;
  if (pn < 0 || pn >= 8)
    return;
  playernum = pn;
  if (player[pn].numplayers == 0)
    {
    player[pn].numplayers = 1;
    player[pn].is_joystick[0] = 0;
    player[pn].presets[0] = 0;
    }
  bind_presets_to_controls(player[pn].numplayers, player[pn].is_joystick, player[pn].presets);
  game.numofplayers = player[pn].numplayers;

  if (player[pn].levelnum > 0)
    {
    game.difficulty = player[pn].difficulty;
    game.totalscore = player[pn].totalscore;
    game.numoflives = player[pn].numoflives > 0 ? player[pn].numoflives : 5;
    }
  else
    {
    playerdifficultymenu();
    if (game.difficulty == -1)
      {
      game.difficulty = DIFFICULTY_EASY;
      return;
      }
    player[pn].difficulty = game.difficulty;
    game.totalscore = 0;
    game.numoflives = 5;
    if (game.difficulty == DIFFICULTY_LUDICROUS)
      {
      game.numoflives = 0;
      game.turbomode = 1;
      }
    }
  game.levelnum = levelnum;
  game.songnum = -1;
  checkmusic();
  pregamemenu();

  player[pn].levelnum = game.levelnum;
  player[pn].totalscore = game.totalscore;
  player[pn].numoflives = game.numoflives;
  if (player[pn].highscore < player[pn].totalscore)
    player[pn].highscore = player[pn].totalscore;
  if (player[pn].levelnum == 35)
    {
    if (player[pn].difficulty == DIFFICULTY_NORMAL || player[pn].difficulty == DIFFICULTY_HARD)
      player[pn].unlock[WON_NORMAL] = 1;
    if (player[pn].difficulty == DIFFICULTY_HARD)
      player[pn].unlock[WON_HARD] = 1;
    if (player[pn].difficulty == DIFFICULTY_LUDICROUS)
      player[pn].unlock[WON_LUDICROUS] = 1;
    if (player[pn].difficulty == DIFFICULTY_MINI_GISH)
      player[pn].unlock[WON_MINI_GISH] = 1;
    player[pn].levelnum = 0;
    player[pn].totalscore = 0;
    player[pn].numoflives = 5;
    player[pn].gamepassed = 1;
    }
  saveplayers();
  game.songnum = 8;
  }

static void cheats_page(void)
  {
  int lives, inv, wo, le, play;
  resetmenuitems();
  joymenunum = 1;
  while (!menuitem[0].active && !windowinfo.shutdown)
    {
    char num[8];
    page_begin();
    lives = createmenuitem((char *)lab(0, T4("Infinite lives: ", "Vidas infinitas: ", "Vidas infinitas: ", "Vite infinite: "), onoff(aset.cheat_lives)), 48, 96, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    inv = createmenuitem((char *)lab(1, T4("Invulnerability: ", "Invulnerable: ", "Invulnerável: ", "Invulnerabile: "), onoff(aset.cheat_invuln)), 48, 116, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    snprintf(num, sizeof(num), "< %d >", aset.start_world);
    wo = createmenuitem((char *)lab(2, T4("World: ", "Mundo: ", "Mundo: ", "Mondo: "), num), 48, 166, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    snprintf(num, sizeof(num), "< %d >", aset.start_level);
    le = createmenuitem((char *)lab(3, T4("Level: ", "Nivel: ", "Nível: ", "Livello: "), num), 48, 186, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    play = createmenuitem((char *)T4("Play this level", "Jugar este nivel", "Jogar este nível", "Gioca questo livello"), 48, 212, 16, 1.0f, 1.0f, 0.5f, 1.0f);
    page_input();
    drawtext(T4("Cheats", "Trucos", "Truques", "Trucchi"), 320 | TEXT_CENTER, 48, 16, 1.0f, 1.0f, 1.0f, 1.0f);
    drawtext(T4("Level select (story mode)", "Elegir nivel (modo historia)", "Escolher nível (modo história)", "Scegli livello (storia)"),
             48, 148, 10, 0.75f, 0.75f, 0.75f, 1.0f);
    drawtext(T4("Starts with your profile, as if you", "Empieza con tu perfil, como si", "Começa com o seu perfil, como se", "Inizia col tuo profilo, come se"),
             48, 240, 10, 0.6f, 0.6f, 0.6f, 1.0f);
    drawtext(T4("had reached that level.", "hubieras llegado a ese nivel.", "tivesse chegado a esse nível.", "fossi arrivato a quel livello."),
             48, 252, 10, 0.6f, 0.6f, 0.6f, 1.0f);
    drawtext(T4("Lives and invulnerability: story", "Vidas e invulnerabilidad: historia", "Vidas e invulnerabilidade: história", "Vite e invulnerabilità: storia"),
             48, 272, 10, 0.6f, 0.6f, 0.6f, 1.0f);
    drawtext(T4("and extra campaigns.", "y campañas extra.", "e campanhas extra.", "e campagne extra."),
             48, 284, 10, 0.6f, 0.6f, 0.6f, 1.0f);
    page_end();
    toggle_item(lives, &aset.cheat_lives);
    toggle_item(inv, &aset.cheat_invuln);
    if (cycle(wo, &aset.start_world, 1, 5) && aset.start_level > android_world_levels(aset.start_world))
      aset.start_level = android_world_levels(aset.start_world);
    cycle(le, &aset.start_level, 1, android_world_levels(aset.start_world));
    if (menuitem[play].active)
      {
      menuitem[play].active = 0;
      android_settings_save();
      play_story_level(android_levelnum(aset.start_world, aset.start_level));
      resetmenuitems();
      joymenunum = 5;
      }
    }
  resetmenuitems();
  android_settings_save();
  }

/* Extra lines of the Options page: created by optionsmenu() and handled after checkmenuitems(). */
static int ox_controls = -1, ox_touch = -1, ox_picture = -1, ox_cheats = -1, ox_vib = -1, ox_lang = -1;

static const char *vib_name(int v)
  {
  switch (v)
    {
    case VIB_OFF:   return T4("Off", "No", "Não", "No");
    case VIB_SOFT:  return T4("Soft", "Suave", "Suave", "Leggera");
    case VIB_MED:   return T4("Medium", "Media", "Média", "Media");
    case VIB_HIGH:  return T4("Strong", "Fuerte", "Forte", "Forte");
    }
  return "";
  }

void android_options_create_items(int y)
  {
  ox_controls = createmenuitem((char *)T4("Gamepad controls", "Controles del mando", "Controles do comando", "Comandi controller"), 0, y, 16, 1.0f, 1.0f, 1.0f, 1.0f);
  ox_touch = createmenuitem((char *)T4("Touch controls", "Controles táctiles", "Controles de toque", "Comandi touch"), 0, y + 16, 16, 1.0f, 1.0f, 1.0f, 1.0f);
  ox_picture = createmenuitem((char *)T4("Picture", "Imagen", "Imagem", "Immagine"), 0, y + 32, 16, 1.0f, 1.0f, 1.0f, 1.0f);
  ox_cheats = createmenuitem((char *)T4("Cheats", "Trucos", "Truques", "Trucchi"), 0, y + 48, 16, 1.0f, 1.0f, 1.0f, 1.0f);
  ox_vib = createmenuitem((char *)lab(14, T4("Vibration: ", "Vibración: ", "Vibração: ", "Vibrazione: "), vib_name(aset.vibrate)), 0, y + 64, 16, 1.0f, 1.0f, 1.0f, 1.0f);
  ox_lang = createmenuitem((char *)lab(15, T4("Language: ", "Idioma: ", "Idioma: ", "Lingua: "), lang_name(aset.lang)), 0, y + 88, 16, 1.0f, 1.0f, 1.0f, 1.0f);
  }

void android_options_handle_items(void)
  {
  if (ox_controls < 0)
    return;
  int back = -1;
  if (menuitem[ox_controls].active) { back = ox_controls; menuitem[back].active = 0; controls_page(); }
  else if (menuitem[ox_touch].active) { back = ox_touch; menuitem[back].active = 0; touch_page(); }
  else if (menuitem[ox_picture].active) { back = ox_picture; menuitem[back].active = 0; picture_page(); }
  else if (menuitem[ox_cheats].active) { back = ox_cheats; menuitem[back].active = 0; cheats_page(); }
  else if (cycle(ox_vib, &aset.vibrate, 0, VIB_COUNT - 1))
    {
    android_settings_save();
    android_rumble(-1, 2);   /* a sample of the new setting */
    }
  else if (cycle(ox_lang, &aset.lang, 0, LANG_COUNT - 1))
    {
    android_settings_save();
    loadbackground(560, "congrats.png");   /* the final screen has text in the picture */
    }
  if (back >= 0)
    {
    /* back on the line that opened the page; the B press that closed it must not close Options too */
    joymenunum = back;
    memcpy(prevkeyboard, keyboard, sizeof(prevkeyboard));
    menuitem[0].active = 0;
    }
  ox_controls = ox_touch = ox_picture = ox_cheats = ox_vib = ox_lang = -1;
  }

/* ------------------------------------------------------------------ tutorial: gamepad pictures */

static void v_quadfan_begin(void) { glDisable(GL_TEXTURE_2D); }
static void v_end(void) { glEnable(GL_TEXTURE_2D); glColor4f(1, 1, 1, 1); }
static void v_vert(float x, float y)
  {
  float v[3];
  v[0] = x; v[1] = y;
  convertscreenvertex(v, 640, 480);
  glVertex3fv(v);
  }
/* rounded box (or a circle when w == h == 2r) in the 640x480 text space */
static void v_rbox(float cx, float cy, float w, float h, float r, float red, float g, float b, float a)
  {
  int i, c;
  static const float qx[4] = { 1, -1, -1, 1 }, qy[4] = { -1, -1, 1, 1 };
  if (r > w * 0.5f) r = w * 0.5f;
  if (r > h * 0.5f) r = h * 0.5f;
  glColor4f(red, g, b, a);
  glBegin(GL_TRIANGLE_FAN);
  v_vert(cx, cy);
  for (c = 0; c < 4; c++)
    {
    float ox = cx + qx[c] * (w * 0.5f - r), oy = cy + qy[c] * (h * 0.5f - r);
    for (i = 0; i <= 6; i++)
      {
      float t = (c * 90.0f + i * 15.0f) * 0.0174533f;
      v_vert(ox + cosf(t) * r, oy - sinf(t) * r);
      }
    }
  v_vert(cx + w * 0.5f, cy - (h * 0.5f - r));
  glEnd();
  }
static void v_tri(float x0, float y0, float x1, float y1, float x2, float y2, float red, float g, float b, float a)
  {
  glColor4f(red, g, b, a);
  glBegin(GL_TRIANGLES);
  v_vert(x0, y0); v_vert(x1, y1); v_vert(x2, y2);
  glEnd();
  }

void android_draw_padhint(int x, int y, int size, int keynum, int highlight, int pressed)
  {
  static const int act_of_slot[8] = { -1, -1, -1, -1, ACT_STICK, ACT_JUMP, ACT_SLIDE, ACT_HEAVY };
  float pulse = 0.6f + 0.4f * sinf((float)SDL_GetTicks() * 0.008f);
  float cx, cy;
  int slot = -1, i;
  (void)size;
  for (i = 0; i < 8; i++)
    if (keynum == (int)android_pad_keys[0][i])
      slot = i;
  cx = (float)(x & 0xFFFF);
  cy = (float)(y & 0xFFFF);

  if (slot >= 0 && slot < 4)
    {
    /* the four arrows become one d-pad (left, right, down, up) */
    static const float dx[4] = { -1, 1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    const float s = 19.0f, ox = 536.0f, oy = 421.0f;
    float ax = ox + dx[slot] * s, ay = oy + dy[slot] * s, k = 5.5f;
    float ar, ag, ab;
    v_quadfan_begin();
    if (slot == 0)
      {
      /* outline + centre, drawn once */
      v_rbox(ox, oy, s * 3 + 4, s + 4, 4, 0, 0, 0, 0.9f);
      v_rbox(ox, oy, s + 4, s * 3 + 4, 4, 0, 0, 0, 0.9f);
      v_rbox(ox, oy, s, s, 0, 0.22f, 0.22f, 0.24f, 1);
      }
    v_rbox(ax, ay, s, s, 3, pressed ? 0.45f : 0.22f, pressed ? 0.45f : 0.22f, pressed ? 0.48f : 0.24f, 1);
    if (pressed) { ar = 0.3f; ag = 1.0f; ab = 0.3f; }
    else if (highlight) { ar = 1.0f; ag = 1.0f; ab = 0.2f * pulse; }
    else { ar = ag = ab = 0.85f; }
    switch (slot)
      {
      case 0: v_tri(ax - k, ay, ax + k * 0.7f, ay - k, ax + k * 0.7f, ay + k, ar, ag, ab, 1); break;
      case 1: v_tri(ax + k, ay, ax - k * 0.7f, ay - k, ax - k * 0.7f, ay + k, ar, ag, ab, 1); break;
      case 2: v_tri(ax, ay + k, ax - k, ay - k * 0.7f, ax + k, ay - k * 0.7f, ar, ag, ab, 1); break;
      case 3: v_tri(ax, ay - k, ax - k, ay + k * 0.7f, ax + k, ay + k * 0.7f, ar, ag, ab, 1); break;
      }
    v_end();
    return;
    }

  {
  int btn = -1;
  const char *label;
  float r = 0.35f, g = 0.35f, b = 0.38f, tr = 1, tg = 1, tb = 1, w;
  int round = 0;
  if (slot >= 4)
    btn = aset.map[act_of_slot[slot]][0];
  if (slot >= 4 && btn < 0)
    label = "-";
  else if (slot >= 4)
    label = android_button_name(btn);
  else
    label = keyboardlabel[keynum];
  switch (btn)
    {
    case SDL_CONTROLLER_BUTTON_A: r = 0.25f; g = 0.62f; b = 0.22f; round = 1; break;
    case SDL_CONTROLLER_BUTTON_B: r = 0.78f; g = 0.20f; b = 0.18f; round = 1; break;
    case SDL_CONTROLLER_BUTTON_X: r = 0.18f; g = 0.42f; b = 0.82f; round = 1; break;
    case SDL_CONTROLLER_BUTTON_Y: r = 0.88f; g = 0.72f; b = 0.12f; round = 1; tr = tg = tb = 0.05f; break;
    }
  if (btn < 0 && slot >= 4)
    round = 1;
  w = round ? 24.0f : (float)strlen(label) * 12.0f + 14.0f;
  v_quadfan_begin();
  if (highlight)
    v_rbox(cx, cy, w + 8, 32, round ? 16 : 9, 1.0f, 1.0f, 0.2f, 0.9f * pulse);
  v_rbox(cx, cy, w + 3, 27, round ? 13.5f : 8, 0, 0, 0, 0.9f);
  if (pressed)
    { r = r * 0.5f + 0.5f; g = g * 0.5f + 0.5f; b = b * 0.5f + 0.5f; }
  v_rbox(cx, cy, w, 24, round ? 12 : 7, r, g, b, 1);
  v_rbox(cx, cy - 5, w - 6, 10, round ? 5 : 4, 1, 1, 1, 0.18f);   /* shine */
  v_end();
  drawtext("/s", ((int)cx) | TEXT_CENTER, ((int)cy) | TEXT_CENTER, 12, tr, tg, tb, 1.0f, label);
  /* GL4ES keeps the last quads of a frame in a batch that can be dropped when the engine
     changes matrices right after: an invisible primitive pushes them out. */
  v_quadfan_begin();
  v_tri(0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
  v_end();
  }
  }

/* Names shown by the tutorial for player 1's keys: the gamepad buttons instead of keyboard keys. */
const char *android_key_label(int sc)
  {
  static const int act_of_slot[8] = { -1, -1, -1, -1, ACT_STICK, ACT_JUMP, ACT_SLIDE, ACT_HEAVY };
  static const char *arrows[4] = { "\x80", "\x81", "\x82", "\x83" };
  int i;
  for (i = 0; i < 8; i++)
    if (sc == (int)android_pad_keys[0][i])
      {
      if (i < 4)
        return arrows[i];
      if (aset.map[act_of_slot[i]][0] >= 0)
        return android_button_name(aset.map[act_of_slot[i]][0]);
      return "-";
      }
  return keyboardlabel[sc];
  }
