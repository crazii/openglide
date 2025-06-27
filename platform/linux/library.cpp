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
        //InitLib();
    }
    ~InitLibrary( )
    {
        grGlideShutdown( );
        CFG_Close();
        LOG_Close();
    }
};

static InitLibrary initLibrary;

#endif // WIN32
