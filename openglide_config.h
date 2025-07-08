#ifndef __OPENGLIDE_CONFIG_H__
#define __OPENGLIDE_CONFIG_H__

#define OG_LIBNAME              "OpenGlide"
#define OG_LIBVERSION           "0.09"
#define OG_LOGFILE              OG_LIBNAME ".log"
#define OG_CFGFILE              OG_LIBNAME ".ini"

#define OG_NUM_TMU              4
#define OG_DEF_TMU              2 //default config
#define OG_INIT_LOGONCE         1 //if client call grSstWinOpen multiple times, log INIT message only once

#define OG_SLOPE_BIAS           2.0
#define OG_BIAS_SCALE           5

//frame buffer in mega
#define OG_MIN_FRAME_BUFFER     2
#define OG_MAX_FRAME_BUFFER     16
#define OG_DEF_FRAME_BUFFER     4
//per-tmu texmem in mega
#define OG_MIN_TMU_BUFFER       2
#define OG_MAX_TMU_BUFFER       16
#define OG_DEF_TMU_BUFFER       4

#ifdef GLIDE3
#define OG_FOG_EXT              0
#endif

#define OG_LFB_PIXELPIPELINE    0 //temporarily disable for glide3
#define OG_ENABLE_SHADER        0 //not implemented yet

#define OG_TEXALIGNMENT         8 //legacy (minimal) 8, other values not tested
//only download mip0 and use HW generate mipmaps. helps with debug tex memories (overlaps)
#define OG_TEX_MIP0ONLY         0

//option for shaders
//use vertex attributes instead of builtin inputs (gl_Vertex, gl_Color etc). not implemented yet.
#define OG_VERTEX_ATTRIB        0

#endif