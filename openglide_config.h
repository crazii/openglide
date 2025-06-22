#ifndef __OPENGLIDE_CONFIG_H__
#define __OPENGLIDE_CONFIG_H__

#define LIBNAME                 "OpenGlide"
#define LIBVERSION              "0.09"
#define LOGFILE                 LIBNAME ".log"
#define CFGFILE                 LIBNAME ".ini"

#define OPENGLIDE_NUM_TMU       4
#define INIT_LOGONCE            1 //if client call grSstWinOpen multiple times, log INIT message only once

#define OGL_MIN_FRAME_BUFFER    2
#define OGL_MAX_FRAME_BUFFER    16
#define OGL_MIN_TEXTURE_BUFFER  2
#define OGL_MAX_TEXTURE_BUFFER  32

#define OGL_VER_1_1             101

#endif