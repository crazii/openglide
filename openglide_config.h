//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*               Linear Frame Buffer Functions
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//*              this file was added by crazii
//**************************************************************

#ifndef __OPENGLIDE_CONFIG_H__
#define __OPENGLIDE_CONFIG_H__

#define OG_LIBNAME              "OpenGlide"
#define OG_LIBVERSION           "0.09"

//this should be the same in makefile.am: needs unique define
#ifdef WIN32
#define OG_CONFIGURATOR         "openglide-settings.exe"
#else
#define OG_CONFIGURATOR         "openglide-settings"
#endif

#define OG_LOGFILE              OG_LIBNAME ".log"
#define OG_CFGFILE              OG_LIBNAME ".ini"

#define OG_NUM_TMU              4
#define OG_DEF_TMU              2 //default config
#define OG_INIT_LOGONCE         0 //if client call grSstWinOpen multiple times, log INIT message only once

#define OG_SLOPE_BIAS           1.0f
#define OG_BIAS_SCALE           1.0f

//frame buffer in megas
#define OG_MIN_FRAME_BUFFER     2
#define OG_MAX_FRAME_BUFFER     16
#define OG_DEF_FRAME_BUFFER     4
//all-tmu texmem in megas
#define OG_MIN_TMU_BUFFER       2
#define OG_MAX_TMU_BUFFER       64
#define OG_DEF_TMU_BUFFER       8

#ifdef GLIDE3
#define OG_FOG_EXT              0
#endif

#define OG_ENABLE_SHADER        1

#define OG_LFB_PIXELPIPELINE    1
#define OG_LFB_SHADER           1

//use shader for gamma correction. NOT working properly for LFB pixelpipeline if alpha blend enabled.
//not working of client doesn't clear backbuffer (appending only, i.e. static loading screen)
#define OG_SHADER_GAMMA_CORRECTION (OG_LFB_SHADER && 1)

#define OG_TEXALIGNMENT         8 //legacy (minimal) 8, other values not tested
//only download mip0 and use HW generate mipmaps. helps with debug tex memories (overlaps)
#define OG_TEX_MIP0ONLY         0

#define OG_TEX_PALETTE_CACHE    1

#define OG_DITHER_16BIT         1

#endif