/*
 * Read-only access to the game data stored inside the APK (assets/), so nothing
 * has to be copied to internal storage. Ported by Juanmote. GPLv2.
 */
#define _GNU_SOURCE /* funopen() is only declared with BSD/GNU extensions on bionic */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <android/asset_manager.h>
#include <android/asset_manager_jni.h>
#ifndef HOST_TEST
#include <jni.h>
#endif

#include "SDL.h"
#include "SDL_system.h"

static AAssetManager *g_am;
#ifndef HOST_TEST
static jobject g_amref;
#endif

void android_assets_init(void)
  {
#ifdef HOST_TEST
  g_am = (AAssetManager *)1;
#else
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls;
  jmethodID mid;
  jobject am;

  if (env == NULL || act == NULL)
    return;
  cls = (*env)->GetObjectClass(env, act);
  mid = (*env)->GetMethodID(env, cls, "getAssets", "()Landroid/content/res/AssetManager;");
  am = (*env)->CallObjectMethod(env, act, mid);
  if (am != NULL)
    {
    g_amref = (*env)->NewGlobalRef(env, am);
    g_am = AAssetManager_fromJava(env, g_amref);
    (*env)->DeleteLocalRef(env, am);
    }
  (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
#endif
  }

/* "datapacks/x/texture/../tile01/a.png" -> "datapacks/x/tile01/a.png" */
static int normalize(const char *in, char *out, size_t outsize)
  {
  char tmp[1024];
  char *parts[128];
  int n = 0, i;
  char *tok, *save = NULL;
  size_t len = 0;

  if (in == NULL || in[0] == '/' || strlen(in) >= sizeof(tmp))
    return 0;
  strcpy(tmp, in);
  for (tok = strtok_r(tmp, "/", &save); tok; tok = strtok_r(NULL, "/", &save))
    {
    if (strcmp(tok, ".") == 0 || tok[0] == 0)
      continue;
    if (strcmp(tok, "..") == 0)
      {
      if (n > 0) n--;
      continue;
      }
    if (n < 128) parts[n++] = tok;
    }
  out[0] = 0;
  for (i = 0; i < n; i++)
    {
    size_t pl = strlen(parts[i]);
    if (len + pl + 2 > outsize)
      return 0;
    if (i) out[len++] = '/';
    memcpy(out + len, parts[i], pl);
    len += pl;
    out[len] = 0;
    }
  return n > 0;
  }

static int asset_read(void *cookie, char *buf, int size)
  {
  return AAsset_read((AAsset *)cookie, buf, (size_t)size);
  }

static fpos_t asset_seek(void *cookie, fpos_t offset, int whence)
  {
  return (fpos_t)AAsset_seek64((AAsset *)cookie, (off64_t)offset, whence);
  }

static int asset_close(void *cookie)
  {
  AAsset_close((AAsset *)cookie);
  return 0;
  }

/* fopen() replacement for the engine: real files first, then APK assets for reads. */
FILE *android_fopen(const char *path, const char *mode)
  {
  FILE *fp = fopen(path, mode);
  char norm[1024];
  AAsset *a;

  if (fp != NULL || g_am == NULL || mode == NULL)
    return fp;
  if (strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+'))
    return NULL;
  if (!normalize(path, norm, sizeof(norm)))
    return NULL;
  a = AAssetManager_open(g_am, norm, AASSET_MODE_RANDOM);
  if (a == NULL)
    {
    errno = ENOENT;
    return NULL;
    }
  fp = funopen(a, asset_read, NULL, asset_seek, asset_close);
  if (fp == NULL)
    AAsset_close(a);
  return fp;
  }

/* True when the folder exists on disk or contains files inside the APK. */
int android_dir_exists(const char *path)
  {
  struct stat st;
  char norm[1024];
  AAssetDir *d;
  int found;

  if (stat(path, &st) == 0 && S_ISDIR(st.st_mode))
    return 1;
  if (g_am == NULL || !normalize(path, norm, sizeof(norm)))
    return 0;
  d = AAssetManager_openDir(g_am, norm);
  if (d == NULL)
    return 0;
  found = AAssetDir_getNextFileName(d) != NULL;
  AAssetDir_close(d);
  return found;
  }
