//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*   Platform specific functions for handling display window
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//*               Multiple & debug contexts by crazii
//**************************************************************
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifndef __WINDOW_H__
#define __WINDOW_H__

#include "sdk2_3dfx.h"
#include "sdk2_glide.h"

// Include proper OpenGL headers
#ifdef C_USE_SDL
#define NO_SDL_GLEXT
#include "SDL_opengl.h"
#elif defined(__MACOSX__)
#include <OpenGL/gl.h>	/* Header File For The OpenGL Library */
#include <OpenGL/glu.h>	/* Header File For The GLU Library */
#else
#include <GL/gl.h>
#include <GL/glu.h>
#endif

//magic to create a window for testing, usually it's safe (no collision to real handle) because it's not aligned to 4 bytes, but
//it actually depends on the windows system implementation, which might utilize the last 2 bits.
#define CREATE_WINDOW_TESTINGMODE 0xbeaf2333

bool InitialiseOpenGLWindow(FxU wnd, int x, int y, int width, int height);
void FinaliseOpenGLWindow( void);

void ChangeDesktopResolution(FxU32& w, FxU32& h, int fullscreen);

void SetGamma(float value[3]);
void RestoreGamma();

bool SetScreenMode(int &xsize, int &ysize);
void ResetScreenMode();

void SwapBuffers(int swap_interval);


//get context bound to current thread
void* GetContext();
void* CreateContext();
void DeleteContext(); //delet context bound to current thread

#ifdef GLIDE3
bool DeleteContext(GrContext_t context);
#endif
int DeleteAllContexts(); //return deleted count

FxBool MakeCurrent();

//this is a rather lazy way to handle client threading, but few glide apps use threading anyways
#define ENSURE_GLCONTEXT() { \
    if(!GetContext()) \
    { \
        if( !CreateContext() )\
            LOGE(DEFAULT, "create context failed: %s:%d\n", __FILE__, __LINE__);\
    } \
    MakeCurrent(); \
}\

enum GlideEnv
{
    ENV_DEFAULT = 0,
    ENV_3DFXGL,
    ENV_3DFXOGL,
    ENV_3DFXVGL,
    ENV_DIABLO_II,
};

GlideEnv GetGlideEnv();

#endif //__WINDOW_H__
