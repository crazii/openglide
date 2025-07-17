//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*     SDL specific functions for handling display window
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef C_USE_SDL

#include <stdlib.h>
#include <math.h>

#include "SDL.h"
#include "SDL_opengl.h"

#include "OpenGlide.h"

#include "platform/window.h"

static struct
{
    Uint16 red[ 256 ];
    Uint16 green[ 256 ];
    Uint16 blue[ 256 ];
} old_ramp;

static bool ramp_stored  = false;
static bool wasInit      = false;

bool InitialiseOpenGLWindow(FxU wnd, int x, int y, int width, int height)
{
    bool FullScreen = CFG_GetInt("mode.FullScreen");
    wasInit = SDL_WasInit(SDL_INIT_VIDEO)!=0;
    if(!wasInit)
    {
        bool err = false;
        char *oldWindowId = 0;
        char windowId[40];

        if (wnd)
        {   // Set SDL window ID
            sprintf (windowId, "SDL_WINDOWID=%ld", (long)wnd);
            oldWindowId = getenv("SDL_WINDOWID");
            if (oldWindowId)
                oldWindowId = strdup(oldWindowId);
            putenv(windowId);
        }

        if (SDL_Init(SDL_INIT_VIDEO))
        {
            LOGE(INIT, "Can't init SDL %s",SDL_GetError());
            err = true;
        }

        if (wnd)
        {   // Restore old value
            if (!oldWindowId)
                putenv("SDL_WINDOWID");
            else
            {
                sprintf (windowId, "SDL_WINDOWID=%s", oldWindowId);
                putenv(windowId);
                free (oldWindowId);
            }
        }

        if (err)
            return false;
    } else {
        SDL_Surface* tmpSurface = SDL_GetVideoSurface();
        if (tmpSurface)
        {
            // Preserve window/fullscreen mode in SDL apps and override config file entry
           (tmpSurface->flags&SDL_FULLSCREEN) ? (FullScreen = true) : (FullScreen = false);

            // When in fullscreen, render at the same resolution
            if((FullScreen) && (UserConfig.Resolution < 1.0f)) {
                // Oneday perhaps a proper support for widescreen and 5:4 displays?
                if((float)tmpSurface->w/tmpSurface->h < 1.33f) {
                    OpenGL.WindowWidth = width = tmpSurface->w;
                    OpenGL.WindowHeight = height = tmpSurface->w * 3 / 4;
                } else {
                    OpenGL.WindowWidth = width = tmpSurface->h * 4 / 3;
                    OpenGL.WindowHeight = height = tmpSurface->h;
                }
                UserConfig.Resolution = OpenGL.WindowWidth;
            }
        }
    }

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    if((SDL_SetVideoMode(width, height, 32, FullScreen ? SDL_OPENGL|SDL_FULLSCREEN : SDL_OPENGL)) == 0)
    {
        LOGE(INIT, "Video mode set failed: %s\n", SDL_GetError());
        return false;
    }

    SDL_GL_GetAttribute(SDL_GL_DEPTH_SIZE, &height);
    if ( height > 16 ) {
        CFG_SetInt("render.PrecisionFix", 0);
    }

    if(SDL_GetGammaRamp(old_ramp.red, old_ramp.green, old_ramp.blue) != -1)
        ramp_stored = true;

    return true;
}

void FinaliseOpenGLWindow( void)
{
    if ( ramp_stored )
        SDL_SetGammaRamp(old_ramp.red, old_ramp.green, old_ramp.blue);
    if (!wasInit)
        SDL_Quit();
}

void SetGamma(float value[3])
{
    struct
    {
        Uint16 red[256];
        Uint16 green[256];
        Uint16 blue[256];
    } ramp;
    int i;

    for ( i = 0; i < 256; i++ )
    {
        Uint16 v0 = (Uint16)( 0xffff * pow( i / 255.0, 1.0 / value[0] ) );
        Uint16 v1 = (Uint16)( 0xffff * pow( i / 255.0, 1.0 / value[1] ) );
        Uint16 v2 = (Uint16)( 0xffff * pow( i / 255.0, 1.0 / value[2] ) );

        ramp.red[ i ] = ( v0 & 0xff00 );;
        ramp.green[ i ] = ( v1 & 0xff00 );;
        ramp.blue[ i ] = ( v2 & 0xff00 );
    }

    SDL_SetGammaRamp(ramp.red, ramp.green, ramp.blue);
}

void RestoreGamma()
{
}

bool SetScreenMode(int &xsize, int &ysize)
{
    return true;
}

void ResetScreenMode()
{
}

void SwapBuffers()
{
    SDL_GL_SwapBuffers();
}

#endif // C_USE_SDL
