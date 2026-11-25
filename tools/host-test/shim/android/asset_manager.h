/* Host test shim: emulates Android assets with a directory ($GISH_TEST_ASSETS) */
#pragma once
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/types.h>
typedef struct AAssetManager AAssetManager;
typedef struct { FILE *f; } AAsset;
typedef struct { DIR *d; char root[1024]; char name[256]; } AAssetDir;
typedef long long off64_t_;
#define AASSET_MODE_RANDOM 1
static inline AAsset *AAssetManager_open(AAssetManager *m, const char *n, int mode)
  { char p[2048]; (void)m;(void)mode; snprintf(p,sizeof p,"%s/%s",getenv("GISH_TEST_ASSETS"),n);
    FILE *f=fopen(p,"rb"); if(!f) return NULL; AAsset *a=malloc(sizeof *a); a->f=f; return a; }
static inline int AAsset_read(AAsset *a, void *b, size_t n){ return (int)fread(b,1,n,a->f); }
static inline long long AAsset_seek64(AAsset *a, long long o, int w){ if(fseeko(a->f,o,w)) return -1; return ftello(a->f); }
static inline void AAsset_close(AAsset *a){ fclose(a->f); free(a); }
static inline AAssetDir *AAssetManager_openDir(AAssetManager *m, const char *n)
  { char p[2048]; (void)m; snprintf(p,sizeof p,"%s/%s",getenv("GISH_TEST_ASSETS"),n);
    DIR *d=opendir(p); if(!d) return NULL; AAssetDir *r=malloc(sizeof *r); r->d=d; return r; }
static inline const char *AAssetDir_getNextFileName(AAssetDir *d)
  { struct dirent *e; while((e=readdir(d->d))) if(e->d_type==DT_REG) return e->d_name; return NULL; }
static inline void AAssetDir_close(AAssetDir *d){ closedir(d->d); free(d); }
/* bionic funopen() emulated with glibc fopencookie() */
typedef long long fpos_t_host;
#define fpos_t fpos_t_host
#define off64_t long long
struct fc_ { void *c; int (*r)(void*,char*,int); fpos_t (*s)(void*,fpos_t,int); int (*cl)(void*); };
static ssize_t fc_read(void *x, char *b, size_t n){ struct fc_*f=x; return f->r(f->c,b,(int)n); }
static int fc_seek(void *x, off64_t *o, int w){ struct fc_*f=x; long long r=f->s(f->c,*o,w); if(r<0) return -1; *o=r; return 0; }
static int fc_close(void *x){ struct fc_*f=x; int r=f->cl(f->c); free(f); return r; }
static inline FILE *funopen(void *c, int (*r)(void*,char*,int), void *w, fpos_t (*s)(void*,fpos_t,int), int (*cl)(void*))
  { (void)w; struct fc_ *f=malloc(sizeof *f); f->c=c; f->r=r; f->s=s; f->cl=cl;
    cookie_io_functions_t io={fc_read,NULL,fc_seek,fc_close}; return fopencookie(f,"r",io); }
