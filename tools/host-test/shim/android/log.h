#pragma once
#include <stdio.h>
#include <stdlib.h>
#define ANDROID_LOG_INFO 4
#define __android_log_print(p,t,...) (fprintf(stderr,"[%s] ",t),fprintf(stderr,__VA_ARGS__),fprintf(stderr,"\n"))
#define __android_log_write(p,t,s) fprintf(stderr,"[%s] %s\n",t,s)
#define SDL_AndroidGetInternalStoragePath() getenv("GISH_TEST_HOME")
