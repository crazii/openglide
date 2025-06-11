#include <stdio.h>
#include <time.h>
#include <sys/stat.h>

#include "log.h"
#include "cfg.h"

#define DEF_LOG_PREFIX "WEM" //DWEM
static const int DEF_LOG_CHANNEL[] = {DEFAULT, INIT};

static const char* channel_names[] = 
{
    "def",
    "init",
    "color",
    "tex",
    "buff",
    "draw",
    "depth",
    "fog",
    "done",
    "ptdone",
    "ntdone",
    "dbg",
    "critcl",
    "gldbg",
    "prof",
    "utex",
    "cmb"
};

int Log::channel_mask;
int Log::prefix_mask[26];

using namespace Log;

#ifndef _MSC_VER
static_assert(LOG_COUNT <= sizeof(channel_mask)*8);
static_assert(LOG_COUNT == sizeof(_names));
#endif

char logfilename[256];

bool LOG_Init(const char* logfile)
{
    strncpy(logfilename, logfile, sizeof(logfilename)-1);

    FILE* file;
    char buff[2048];

    file = fopen(logfile, "w");
    if (!file)
    {
        snprintf(buff, sizeof(buff)-1, "failed to open log file: %s", logfile);
        MessageBoxA(NULL, buff, "error", MB_OK);
        return false;
    }
    fclose(file);

    memset(&channel_mask, 0xFF, sizeof(channel_mask));
    memset(prefix_mask, 0xFF, sizeof(prefix_mask));

    LOGM(INIT, LOG_SEPARATE);
	LOGM(INIT, "log inited: %s\n", logfilename);
    _strdate( buff );
    LOGM(INIT, "Date: %s\n", buff);
    _strtime( buff );
    LOGM(INIT, "Time: %s\n", buff);

    CFG_AddString("_LogPrefix", "log output switches for prefixes.", DEF_LOG_PREFIX);
    int i;
    char* p = buff;
    for(i = 0; i < ARRAYSIZE(DEF_LOG_CHANNEL); ++i)
    {
        p += snprintf(p, sizeof(buff)-1-(p-buff), " %s,", channel_names[DEF_LOG_CHANNEL[i]]);
    }
    CFG_AddString("_LogChannel", "log switches for channels. each item should be in the form of \" N,\". the log options are for debug purpose, don't touch them unless you know what you are doing.", buff);

    const char* logprefix = CFG_GetString("_LogPrefix");
    const char* channels = CFG_GetString("_LogChannel");
    LOGM(INIT, "log prefixes: %s\n", logprefix);
    LOGM(INIT, "log channels: %s\n", channels);
    LOGM(INIT, LOG_SEPARATE);

    for(i = 0; i < ARRAYSIZE(prefix_mask); ++i)
    {
        LOG_EnablePrefix('A'+i, strchr(logprefix, 'A'+i) != NULL);
    }
    
    for(i = 0; i < LOG_COUNT; ++i)
    {
        snprintf(buff, sizeof(buff)-1, " %s,", channel_names[i]);
        LOG_EnableChannel(i, strstr(channels, buff) != NULL);
    }
	return true;
}

void LOG_Close()
{
    char tmpbuf[128];
    LOGM(INIT, LOG_SEPARATE);
    LOGM(INIT, "Log closing...\n");
    _strtime( tmpbuf );
    LOGM(INIT, "Time: %s\n", tmpbuf);
    LOGM(INIT, LOG_SEPARATE);
}

void LOG_EnableChannel(int channel, bool enable)
{
    if(channel < sizeof(channel_mask)*8)
    {
        if(enable)
            channel_mask |= 1 << channel;
        else
            channel_mask &= ~(1 << channel);
    }
}

void LOG_EnablePrefix(char prefix, bool enable)
{
    if(prefix < sizeof(prefix_mask))
    {
        prefix_mask[prefix-'A'] = enable ? 1 : 0;
    }
}

VARARGDECL(void) Logf(const char prefix, const char* fmt, ...)
{
    va_list(arg);
    va_start(arg, fmt);

    FILE* file= fopen(logfilename, "at");
    if (!file)
    {
        return;
    }
    fprintf(file, "%c:", prefix);
    vfprintf(file, fmt, arg);
    fclose(file);

    va_end(arg);
}

void Logv(const char prefix, const char* fmt, va_list args)
{
    FILE* file = fopen(logfilename, "at");
    if (!file)
    {
        return;
    }

    fprintf(file, "%c:", prefix);
    vfprintf(file, fmt, args);
    fclose(file);
}
