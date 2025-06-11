#ifndef __LOG_H__
#define __LOG_H__
#include <stdarg.h>
#include "platform/platform.h"

#define LOG_SEPARATE        "--------------------------------------------------------\n"
#define LOG_DISABLE_D       0

enum LogChannel //the enum should be put in the namespace, but for vc6 compaitiblity reason, it's not.
{
    DEFAULT = 0,
    INIT,
    COLORS,
    TEXTURE,
    BUFFER,
    DRAW,
    DEPTH,
    FOG,
    DONE,
    PARTDONE,
    NOTDONE,
    DEBUG,
    CRITICAL,
    OPENGL_DEBUG,
    PROFILING,
    UTEX,
    COMBINE,

    //
    LOG_COUNT,
    LOG_START=DEFAULT,
};

namespace Log
{
    extern int channel_mask;
    extern int prefix_mask[26];
}

bool LOG_Init(const char* logfile);

void LOG_Close();

void LOG_EnableChannel(int channel, bool enable);
void LOG_EnablePrefix(char prefix, bool enable);

VARARGDECL(void) Logf(const char prefix, const char* fmt, ...);

#define LOGC_ENABLED(c) (Log::channel_mask&(1<<c))
#define LOGP_ENABLED(p) (Log::prefix_mask[p-'A'])
#define LOG_ENABLED(c, p) (LOGC_ENABLED(c) && LOGP_ENABLED(p))

#ifndef _MSC_VER

#define LOGE(c, fmt, ...) do { if(LOGC_ENABLED(c) && LOGP_ENABLED('E')) Logf('E', fmt, __VAR_ARGS__) } while(0) //error
#define LOGW(c, fmt, ...) do { if(LOGC_ENABLED(c) && LOGP_ENABLED('W')) Logf('W', fmt, __VAR_ARGS__) } while(0) //warning
#define LOGM(c, fmt, ...) do { if(LOGC_ENABLED(c) && LOGP_ENABLED('M')) Logf('M', fmt, __VAR_ARGS__) } while(0) //normal message
#define LOGD(c, fmt, ...) do { if(LOGC_ENABLED(c) && LOGP_ENABLED('D')) Logf('D', fmt, __VAR_ARGS__) } while(0) //debug
#define LOG(fmt, ...) LOGM(DEFAULT, fmt, __VAR_ARGS__)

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

#endif//LOG_DISABLE_D

#endif //__LOG_H__