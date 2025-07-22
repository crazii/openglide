//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                    Buffer functions
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#include <stdio.h>

#include "OpenGlide.h"
#include "GLRender.h"
#include "GLExtensions.h"

#include "platform/window.h"

// extern functions
void ConvertColorF( GrColor_t GlideColor, float &R, float &G, float &B, float &A );

static FxBool ColorClearedThisFrame;


//*************************************************
//* Clear all the Buffers
//*************************************************
FX_ENTRY void FX_CALL
grBufferClear( GrColor_t color, GrAlpha_t alpha, FxU16 depth )
{
    LOGD(PARTDONE|BUFFER, "grBufferClear( %x, %x, %x )\n", color, alpha, depth );

    static GrColor_t    old_color = 0;
    static float        BR = 0.0f, 
                        BG = 0.0f, 
                        BB = 0.0f, 
                        BA = 0.0f;
    static unsigned int Bits;
    
    Bits = 0;
    
    RenderDrawPrimitives( );
    
    if ( OpenGL.ColorMask )
    {
        Bits = GL_COLOR_BUFFER_BIT;
        if ( color != old_color )
        {
            old_color = color;
            ConvertColorF( color, BR, BG, BB, BA );
        }
        glClearColor( BR, BG, BB, BA );

        //LOGD(BUFFER, "%d %d %d %d\n", Glide.State.ClipMinX, Glide.State.ClipMinY, Glide.State.ClipMaxX, Glide.State.ClipMaxY);

        if(Glide.State.ClipMinX == 0 && Glide.State.ClipMinY == 0
            && Glide.State.ClipMaxX == Glide.WindowWidth && Glide.State.ClipMaxY == Glide.WindowHeight)
        {
            ColorClearedThisFrame = FXTRUE;
        }
    }
    
    if ( Glide.State.DepthBufferWritting )
    {
        glClearDepth( depth * D1OVER65535 );
        Bits |= GL_DEPTH_BUFFER_BIT;
    }
	
	glClear( Bits );

    LOGD(OPENGL_DEBUG, "grBufferClear end" );
}

//*************************************************
//* Swaps Front and Back Buffers
//*************************************************
FX_ENTRY void FX_CALL
grBufferSwap( int swap_interval )
{
    LOGD(PARTDONE|BUFFER, "grBufferSwap( %d )\n", swap_interval );

    RenderDrawPrimitives( );
    //glFlush( );

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        if ( OGLRender.FrameTriangles > OGLRender.MaxTriangles )
        {
            OGLRender.MaxTriangles = OGLRender.FrameTriangles;
        }
        OGLRender.FrameTriangles = 0;
    }

#if OG_SHADER_GAMMA_CORRECTION
    if(ColorClearedThisFrame)
        LFB_GammaBlit(OpenGL.RenderBuffer);
#endif

    SwapBuffers(swap_interval);

    ColorClearedThisFrame = FXFALSE;
    #if 0 //bug been fixed, not needed.
    //clear regions outside glide window
    int viewports[4] = {0, 0, OpenGL.WindowWidth, OpenGL.WindowHeight};
    glGetIntegerv(GL_VIEWPORT, viewports); //backup view ports

    glViewport(0, 0, OpenGL.WindowWidth, OpenGL.WindowHeight);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    glViewport(viewports[0], viewports[1], viewports[2], viewports[3]);
    #endif

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        static float Temp = 1.0f;
        RDTSC( FinalTick );
        Temp = (float)(FinalTick - InitialTick);
        FpsAux += Temp;
        Frame++;
        RDTSC( InitialTick );
    }
    LOGD(OPENGL_DEBUG, "grBufferSwap end" );
}

//*************************************************
//* Return the number of queued buffer swap requests
//* Always 0, never pending
//*************************************************
FX_ENTRY int FX_CALL
grBufferNumPending( void )
{
    LOGD(DONE|BUFFER, "grBufferNumPending( ) = 0\n" );

    return 0; 
}

//*************************************************
//* Defines the Buffer to Render
//*************************************************
FX_ENTRY void FX_CALL
grRenderBuffer( GrBuffer_t dwBuffer )
{
    LOGD(DONE|BUFFER, "grRenderBuffer( %d )\n", dwBuffer );

    Glide.State.RenderBuffer = dwBuffer;
    // Valid parameters are only FRONT and BACK ( 0x0 and 0x1 )
    OpenGL.RenderBuffer = GL_FRONT + dwBuffer;

    if(!OpenGL.RenderBuffer.changed())
       return;

    RenderDrawPrimitives( );
    glDrawBuffer( OpenGL.RenderBuffer );

    LOGD(OPENGL_DEBUG, "grRenderBuffer end" );
}

#ifdef GLIDE3

FX_ENTRY void FX_CALL 
grFinish(void)
{
    RenderDrawPrimitives( );
    glFinish();   
}

FX_ENTRY void FX_CALL 
grFlush(void)
{
    RenderDrawPrimitives( );
    glFlush();
}

FX_ENTRY void FX_CALL
grSetNumPendingBuffers(FxI32 NumPendingBuffers)
{
    LOGW(DEFAULT|BUFFER|GLIDE3X, "grSetNumPendingBuffers not implemented.\n");
}

#endif