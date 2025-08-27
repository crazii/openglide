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

#include <stdio.h>
#include <time.h>
#include <sys/stat.h>

#include "log.h"
#include "cfg.h"
#include "platform/error.h"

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
    "cmb",
    "misc",
	"lfb",
    "v3",
    "shader",
};

int Log::channel_mask;
int Log::prefix_mask[26];
static bool print_prefix = true;
int log2console;

using namespace Log;

static_assert(LOG_COUNT <= sizeof(channel_mask)*8);
static_assert(LOG_COUNT == ARRAYSIZE(channel_names));

char logfilename[256];

bool LOG_Init(const char* logfile)
{
    //override log file
    CFG_AddString("debug.LogFile", "Logfile overrides. not actually needed, but can be set to a RAMdisk to improve debugging.\n"
        "if running in WINE, the RAMdisk needs to be mounted as a wine drive.", "");
    CFG_AddInt("debug.LogToConsole", "Log output to console besides log file.", 0);
    log2console = CFG_GetInt("debug.LogToConsole");

    const char* overrides = CFG_GetString("debug.LogFile");
    if(*overrides)
        logfile = overrides;

    strncpy(logfilename, logfile, sizeof(logfilename)-1);

    FILE* file;
    char buff[2048];

    file = fopen(logfile, "w");
    if (!file)
    {
        snprintf(buff, sizeof(buff)-1, "failed to open log file: %s", logfile);
        ReportError(buff);
        return false;
    }
    fclose(file);

    memset(&channel_mask, 0xFF, sizeof(channel_mask));
    memset(prefix_mask, 0xFF, sizeof(prefix_mask));

    LOGM(INIT, LOG_SEPARATE);
    _strdate( buff );
    LOGM(INIT, "Date: %s\n", buff);
    _strtime( buff );
    LOGM(INIT, "Time: %s\n", buff);
	LOGM(INIT, "Log Inited: %s\n", logfilename);

    CFG_AddString("debug.LogPrefix", "log output switches for prefixes.", DEF_LOG_PREFIX);
    int i;
    char* p = buff;
    for(i = 0; i < ARRAYSIZE(DEF_LOG_CHANNEL); ++i)
    {
        p += snprintf(p, sizeof(buff)-1-(p-buff), " %s,", channel_names[BSF(DEF_LOG_CHANNEL[i])]);
    }
    CFG_AddString("debug.LogChannel", "log switches for channels. each item should be in the form of \" N,\".\n"
        "The log options are for debug purpose, don't touch them unless you know what you are doing.", buff);

    const char* logprefix = CFG_GetString("debug.LogPrefix");
    const char* channels = CFG_GetString("debug.LogChannel");
    LOGM(INIT, "Log prefixes: %s\n", logprefix);
    LOGM(INIT, "Log channels: %s\n", channels);
    LOGM(INIT, LOG_SEPARATE);

    for(i = 0; i < ARRAYSIZE(prefix_mask); ++i)
    {
        LOG_EnablePrefix('A'+i, strchr(logprefix, 'A'+i) != NULL);
    }
    
    bool all = strstr(channels, " all,") != NULL;
    for(i = 0; i < LOG_COUNT; ++i)
    {
        snprintf(buff, sizeof(buff)-1, " %s,", channel_names[i]);
        LOG_EnableChannel(1<<i, all || strstr(channels, buff) != NULL);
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

int LOG_EnableChannel(int mask, bool enable)
{
    int old_mask = channel_mask;
    if(enable)
        channel_mask |= mask;
    else
        channel_mask &= ~mask;
    return old_mask;
}

bool LOG_EnablePrefix(char prefix, bool enable)
{
    bool old_enable = false;
    if(prefix - 'A' < sizeof(prefix_mask))
    {
        old_enable = !!prefix_mask[prefix-'A'];
        prefix_mask[prefix-'A'] = enable ? 1 : 0;
    }
    return old_enable;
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

    if(print_prefix)
        fprintf(file, "%c:", prefix);
    vfprintf(file, fmt, arg);

    //write to stdout, help debugging for linux or win32 in WINE
    if(log2console)
    {
        if(print_prefix)
            fprintf(stdout, "%c:", prefix);
        vfprintf(stdout, fmt, arg);
    }
    fclose(file);
    va_end(arg);

    print_prefix = (fmt[strlen(fmt)-1] == '\n');
}

void Logv(const char prefix, const char* fmt, va_list args)
{
    FILE* file = fopen(logfilename, "at");
    if (!file)
    {
        return;
    }

    if(print_prefix)
        fprintf(file, "%c:", prefix);
        vfprintf(file, fmt, args);

    //write to stdout, help debugging for linux or win32 in WINE
    if(log2console)
    {
        if(print_prefix)
            fprintf(stdout, "%c:", prefix);
        vfprintf(stdout, fmt, args);
    }

    fclose(file);
    print_prefix = (fmt[strlen(fmt)-1] == '\n');
}
