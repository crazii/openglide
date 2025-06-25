#ifndef __OPENGLIDE_CONFIG_H__
#define __OPENGLIDE_CONFIG_H__

#define OG_LIBNAME                 "OpenGlide"
#define OG_LIBVERSION              "0.09"
#define OG_LOGFILE                 OG_LIBNAME ".log"
#define OG_CFGFILE                 OG_LIBNAME ".ini"

#define OG_NUM_TMU              4
#define OG_INIT_LOGONCE         1 //if client call grSstWinOpen multiple times, log INIT message only once

//use byte/short for vertex color, otherwise use float. valid value: GL_BYTE, GL_SHORT, 0 (for float)
//byte (not un-signed) will halve the precision, so not recommended
#define OG_INTVERTEXCOLOR       GL_SHORT //experimental 

#define OG_MIN_FRAME_BUFFER    2
#define OG_MAX_FRAME_BUFFER    16
#define OG_MIN_TEXTURE_BUFFER  2
#define OG_MAX_TEXTURE_BUFFER  32

#define OGL_VER_1_1             101

#endif