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
#include "OGLFBO.h"

#include "platform/window.h"

// extern functions
void ConvertColorF( GrColor_t GlideColor, float &R, float &G, float &B, float &A );

//full screen clear of color
static FxBool FSColorClearedThisFrame;

//*************************************************
//* Clear all the Buffers
//*************************************************
FX_ENTRY void FX_CALL
grBufferClear( GrColor_t color, GrAlpha_t alpha, FxU16 depth )
{
    LOGD(PARTDONE|BUFFER, "grBufferClear( %x, %x, %x )\n", color, alpha, depth );

    static GrColor_t    old_color = 0;
    static GrAlpha_t    old_alpha = 0;
    static float        BR = 0.0f, 
                        BG = 0.0f, 
                        BB = 0.0f, 
                        BA = 0.0f;
    
    unsigned int Bits = 0;
    
    RenderDrawPrimitives( );
    
    if ( OpenGL.ColorMask )
    {
        Bits = GL_COLOR_BUFFER_BIT;
        if ( color != old_color || (old_alpha != alpha && Glide.State.AlphaMask))
        {
            old_color = color;
            ConvertColorF( color, BR, BG, BB, BA );
            BA = alpha * D1OVER255;
        }
        glClearColor( BR, BG, BB, BA );

        //LOGD(BUFFER, "clear color=%f %f %f %f\n",  BR, BG, BB, BA);
        //LOGD(BUFFER, "%d %d %d %d\n", Glide.State.ClipMinX, Glide.State.ClipMinY, Glide.State.ClipMaxX, Glide.State.ClipMaxY);

        if(Glide.State.ClipMinX == 0 && Glide.State.ClipMinY == 0
            && Glide.State.ClipMaxX == Glide.WindowWidth && Glide.State.ClipMaxY == Glide.WindowHeight)
        {
            FSColorClearedThisFrame = FXTRUE;
        }

        if(Glide.State.AlphaMask && Glide.ColorBits > 16)
            Glide.AlphaBuffered = true;
    }
    
    if ( Glide.State.DepthBufferWritting )
    {
        glClearDepth( depth * D1OVER65535 );
        Bits |= GL_DEPTH_BUFFER_BIT;
        Glide.DepthBuffered = true;
    }
	
    //there might be a warning for some clients when debug.debugOpenGL enabled:
    //texture state usage warning: The texture object (0) bound to texture image unit 0 does not have a defined base level and cannot be used for texture mapping.
    //this is due to texture unit0 is enabled (via grTexSource), but not yet bound (not makeready), it can be ignored.
    //GL check this state on glClear, but it should only be checked on draw calls.
	glClear( Bits );

    LOGD(GLIDE_DEBUG, "grBufferClear end" );
}

//*************************************************
//* Swaps Front and Back Buffers
//*************************************************
FX_ENTRY void FX_CALL
grBufferSwap( int swap_interval )
{
    LOGD(PARTDONE|BUFFER, "grBufferSwap( %d )\n", swap_interval );

    RenderDrawPrimitives( );

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        if ( OGLRender.FrameTriangles > OGLRender.MaxTriangles )
        {
            OGLRender.MaxTriangles = OGLRender.FrameTriangles;
        }
        OGLRender.FrameTriangles = 0;
    }

    LFB_PostProcess(FSColorClearedThisFrame);
    
    SwapBuffers(swap_interval);

    FSColorClearedThisFrame = FXFALSE;

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        static float Temp = 1.0f;
        RDTSC( FinalTick );
        Temp = (float)(FinalTick - InitialTick);
        FpsAux += Temp;
        Frame++;
        RDTSC( InitialTick );
    }
    LOGD(GLIDE_DEBUG, "grBufferSwap end" );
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
    // Valid parameters are only FRONT and BACK ( 0x0 and 0x1 )
    OpenGL.RenderBuffer = GL_FRONT + dwBuffer;

    if(!OpenGL.RenderBuffer.changed())
       return;

    RenderDrawPrimitives( );

    LOGD(DONE|BUFFER, "grRenderBuffer( %d )\n", dwBuffer );
    Glide.State.RenderBuffer = dwBuffer;
    OGLFbo.DrawBuffer(OpenGL.RenderBuffer);

    LOGD(GLIDE_DEBUG, "grRenderBuffer end" );
}

#ifdef GLIDE3

FX_ENTRY void FX_CALL 
grFinish(void)
{
    LOGD(GLIDE3X, "grFinish\n");
    RenderDrawPrimitives( );
    glFinish();   
}

FX_ENTRY void FX_CALL 
grFlush(void)
{
    LOGD(GLIDE3X, "grFlush\n");
    RenderDrawPrimitives( );
    glFlush();
}

FX_ENTRY void FX_CALL
grSetNumPendingBuffers(FxI32 NumPendingBuffers)
{
    LOGW(DEFAULT|BUFFER|GLIDE3X, "grSetNumPendingBuffers not implemented.\n");
}

#endif