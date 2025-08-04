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

#ifndef __LOG_H__
#define __LOG_H__
#include <stdarg.h>
#include "platform/platform.h"

#define LOG_SEPARATE        "--------------------------------------------------------\n"
#ifndef LOG_DISABLE_D
#define LOG_DISABLE_D       0
#endif

enum LogChannel //the enum should be put in the namespace, but for vc6 compaitiblity reason, it's not.
{
    DEFAULT = 1<<0,
    INIT = 1<<1,
    COLORS = 1<<2,
    TEXTURE = 1<<3,
    BUFFER = 1<<4,
    DRAW = 1<<5,
    DEPTH = 1<<6,
    FOG = 1<<7,
    DONE = 1<<8,
    PARTDONE = 1<<9,
    NOTDONE = 1<<10,
    GLIDE_DEBUG = 1<<11,
    CRITICAL = 1<<12,
    OPENGL_DEBUG = 1<<13,
    PROFILING = 1<<14,
    UTEX = 1<<15,
    COMBINE = 1<<16,
    MISC = 1<<17,
    LFB = 1<<18,
    GLIDE3X = 1<<19,
    SHADER = 1<<20,
    LOG_COUNT = 21,
};

namespace Log
{
    extern int channel_mask;
    extern int prefix_mask[26];
}

bool LOG_Init(const char* logfile);

void LOG_Close();

int LOG_EnableChannel(int mask, bool enable);
bool LOG_EnablePrefix(char prefix, bool enable);

VARARGDECL(void) Logf(const char prefix, const char* fmt, ...);

#define LOGC_ENABLED(c) (Log::channel_mask&(c))
#define LOGP_ENABLED(p) (Log::prefix_mask[p-'A'])
#define LOG_ENABLED(c, p) (LOGC_ENABLED(c) && LOGP_ENABLED(p))

#ifndef _MSC_VER

#define LOGE(c, fmt, ...) do { if(LOG_ENABLED((c),'E')) Logf('E', fmt, ##__VA_ARGS__); } while(0) //error
#define LOGW(c, fmt, ...) do { if(LOG_ENABLED((c),'W')) Logf('W', fmt, ##__VA_ARGS__); } while(0) //warning
#define LOGM(c, fmt, ...) do { if(LOG_ENABLED((c),'M')) Logf('M', fmt, ##__VA_ARGS__); } while(0) //normal message
#define LOGD(c, fmt, ...) do { if(LOG_ENABLED((c),'D')) Logf('D', fmt, ##__VA_ARGS__); } while(0) //debug
#define LOG(fmt, ...) LOGM(DEFAULT, fmt, ##__VA_ARGS__)

#else


void Logv(const char prefix, const char* fmt, va_list args);

static inline VARARGDECL(void) LOGE(int channel, const char* fmt, ...)
{
    if(LOG_ENABLED(channel,'E'))
    {
        va_list(arg);
        va_start(arg, fmt);
        Logv('E', fmt, arg);
        va_end(arg);
    }
}

static inline VARARGDECL(void) LOGW(int channel, const char* fmt, ...)
{
    if(LOG_ENABLED(channel,'W'))
    {
        va_list(arg);
        va_start(arg, fmt);
        Logv('W', fmt, arg);
        va_end(arg);
    }
}

static inline VARARGDECL(void) LOGM(int channel, const char* fmt, ...)
{
    if(LOG_ENABLED(channel,'M'))
    {
        va_list(arg);
        va_start(arg, fmt);
        Logv('M', fmt, arg);
        va_end(arg);
    }
}

static inline VARARGDECL(void) LOGD(int channel, const char* fmt, ...)
{
    #if !LOG_DISABLE_D
    if(LOG_ENABLED(channel,'D'))
    {
        va_list(arg);
        va_start(arg, fmt);
        Logv('D', fmt, arg);
        va_end(arg);
    }
    #endif
}

static inline VARARGDECL(void) LOG(const char* fmt, ...)
{
    if(LOG_ENABLED(DEFAULT,'M'))
    {
        va_list(arg);
        va_start(arg, fmt);
        Logv('M', fmt, arg);
        va_end(arg);
    }
}


#endif //_MSC_VER



#if LOG_DISABLE_D

#ifndef _MSC_VER
#ifdef LOGD
#undef LOGD
#endif
#define LOGD(...)

#endif

#undef LOG_ENABLED
#define LOG_ENABLED(c, p) 0

#endif//LOG_DISABLE_D

#endif //__LOG_H__