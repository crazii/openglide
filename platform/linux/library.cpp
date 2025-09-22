//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*     Linux specific functions for library initialisation
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************
#ifndef WIN32

#include <stdlib.h>
#include "OpenGlide.h"

class InitLibrary
{
public:
    InitLibrary( )
    {
        InitLib();
    }
    ~InitLibrary( )
    {
        grGlideShutdown( );
        CFG_Close();
        LOG_Close();
    }
};

static InitLibrary initLibrary;

GlideEnv GetGlideEnv()
{
    static int env = -1;

    if(env == -1)
    {
        env = ENV_DEFAULT;
        char buff[4096];

        if(GetExePath(buff, sizeof(buff)))
        {
            char* p = buff + max((int)(strlen(buff)-(sizeof(OG_CONFIGURATOR)-1)), 0);
            if(strcasecmp(p, OG_CONFIGURATOR) == 0)
            {
                env = ENV_CONFIGURATOR;
            }
        }
    }

    return (GlideEnv)env;
}

bool GetLocalPath(char* buf, unsigned int size)
{
    return false;
}

bool GetExePath(char* buf, unsigned int size)
{
    ssize_t len = readlink("/proc/self/exe", buf, size-1);
    if(len != -1)
        buf[len] = '\0';
    return len != -1;
}

#endif // WIN32
