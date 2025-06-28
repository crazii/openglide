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
        //multiple DLL loading will init cfg&lod multiple times,
        //but if InitLib is called in grGlideInit(), then the log of multiple grGlideInit()
        //will be missing (reinit log clear previous data),
        //so better put it here.
        InitLib();
        break;

    case DLL_THREAD_DETACH:
        //LOGD(INIT, "thread detach %x\n", GetCurrentThreadId());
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

bool GetLocalPath(char* buf, unsigned int size)
{
    HMODULE hModule = NULL;
#ifdef GLIDE3
	const char dllname[] = "glide3x.dll"; 
#else
	const char dllname[] = "glide2x.dll";
#endif
    if (!(hModule=GetModuleHandle(dllname))) {
        return false;
    }
    memset(buf, 0, size);
    DWORD dwSize = GetModuleFileName(hModule, buf, size); 
    bool result = buf[0] != '\0' && GetLastError() != ERROR_INSUFFICIENT_BUFFER && dwSize != 0 && dwSize < size;
    buf[dwSize - sizeof(dllname)] = '\0';
	return true;
}

#endif // WIN32
