//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*     Windows specific functions for library initialisation
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************
#ifdef WIN32

#include "OpenGlide.h"

BOOL WINAPI DllMain( HINSTANCE hinstDLL, DWORD dwReason, LPVOID lpvreserved )
{
    switch ( dwReason )
    {
    case DLL_THREAD_ATTACH:
        break;

    case DLL_PROCESS_ATTACH:
        if (!InitMainVariables())
        {
            return FALSE;
        }
        break;

    case DLL_THREAD_DETACH:
        DeleteContext();
        break;

    case DLL_PROCESS_DETACH:
        grGlideShutdown();
        CFG_Close();
        LOG_Close();
        break;
    }
    return TRUE;
}

#endif // WIN32
