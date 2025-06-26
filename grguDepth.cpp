//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*               Depth (Z/W-Buffer) Functions
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#include "OpenGlide.h"
#include "GLRender.h"

//*************************************************
//* Changes Depth Buffer Mode
//*************************************************
FX_ENTRY void FX_CALL
grDepthBufferMode( GrDepthBufferMode_t mode )
{
    LOGD(DONE, "grDepthBufferMode( %d )\n", mode );

    Glide.State.DepthBufferMode = mode;

    /*
    * In AddTriangle etc.  Use of z or w for
    * depth buffering is determined by the
    * value of OpenGL.DepthBufferType.  So
    * I set it here.
    */
    switch ( mode )
    {
    case GR_DEPTHBUFFER_DISABLE:
        OpenGL.DepthBufferType = 0;
        break;

    case GR_DEPTHBUFFER_ZBUFFER:
    case GR_DEPTHBUFFER_ZBUFFER_COMPARE_TO_BIAS:
        OpenGL.DepthBufferType = 1;
        OpenGL.ZNear = ZBUFFERNEAR;
        OpenGL.ZFar = ZBUFFERFAR;
        break;

    case GR_DEPTHBUFFER_WBUFFER:
    case GR_DEPTHBUFFER_WBUFFER_COMPARE_TO_BIAS:
        OpenGL.DepthBufferType = 2;
        OpenGL.ZNear = WBUFFERNEAR;
        OpenGL.ZFar = WBUFFERFAR;
        break;
    }

    if(!OpenGL.DepthBufferType.changed())
        return;

    RenderDrawPrimitives( );

    if(mode == GR_DEPTHBUFFER_DISABLE)
    {
        glDisable( GL_DEPTH_TEST );
        return;
    }

    glEnable( GL_DEPTH_TEST );
    
    glMatrixMode( GL_PROJECTION );
    glLoadIdentity( );

    if ( Glide.State.OriginInformation == GR_ORIGIN_LOWER_LEFT )
    {
        glOrtho( Glide.State.ClipMinX, Glide.State.ClipMaxX,
                 Glide.State.ClipMinY, Glide.State.ClipMaxY,
                 OpenGL.ZNear, OpenGL.ZFar );
        glViewport( OpenGL.ClipMinX, OpenGL.ClipMinY,
                    OpenGL.ClipMaxX - OpenGL.ClipMinX,
                    OpenGL.ClipMaxY - OpenGL.ClipMinY );
    }
    else
    {
        glOrtho( Glide.State.ClipMinX, Glide.State.ClipMaxX, 
                 Glide.State.ClipMaxY, Glide.State.ClipMinY, 
                 OpenGL.ZNear, OpenGL.ZFar );
        glViewport( OpenGL.ClipMinX, OpenGL.WindowHeight - OpenGL.ClipMaxY,
                    OpenGL.ClipMaxX - OpenGL.ClipMinX,
                    OpenGL.ClipMaxY - OpenGL.ClipMinY );
    }

    glMatrixMode( GL_MODELVIEW );
    
    LOGD(OPENGL_DEBUG, "grDepthBufferMode" );
}

//*************************************************
//* Enables or Disables Depth Buffer Writting
//*************************************************
FX_ENTRY void FX_CALL
grDepthMask( FxBool enable )
{
    LOGD(DONE|DEPTH, "grDepthMask( %d )\n", enable );

    Glide.State.DepthBufferWritting = OpenGL.DepthBufferWritting = enable;

    if(!OpenGL.DepthBufferWritting.changed())
        return;

    RenderDrawPrimitives( );

    glDepthMask( OpenGL.DepthBufferWritting );

    LOGD(OPENGL_DEBUG,  "grDepthMask" );
}

//*************************************************
//* Sets the Depth Function to use
//*************************************************
FX_ENTRY void FX_CALL
grDepthBufferFunction( GrCmpFnc_t func )
{
    LOGD(DONE|DEPTH, "grDepthBufferFunction( %d )\n", func );

    // We can do this just because we know the constant values for both OpenGL and Glide
    // To port it to anything else than OpenGL we NEED to change this code
    Glide.State.DepthFunction = func;
    OpenGL.DepthFunction = GL_NEVER + func;

    if(!OpenGL.DepthFunction.changed())
        return;

    RenderDrawPrimitives( );

    glDepthFunc( OpenGL.DepthFunction );

    LOGD(OPENGL_DEBUG, "grDepthBufferFunction" );
}

//*************************************************
//* Set the depth bias level
//*************************************************
FX_ENTRY void FX_CALL
grDepthBiasLevel( FxI16 level )
{
    LOGD(PARTDONE|DEPTH, "grDepthBiasLevel( %d )\n", level );
    
    Glide.State.DepthBiasLevel = OpenGL.DepthBiasLevel = level;

    if(!OpenGL.DepthBiasLevel.changed())
        return;

    RenderDrawPrimitives( );

    glPolygonOffset(OG_SLOPE_BIAS, OpenGL.DepthBiasLevel*OG_BIAS_SCALE );

    if ( level != 0 )
    {
        glEnable( GL_POLYGON_OFFSET_FILL );
    }
    else
    {
        glDisable( GL_POLYGON_OFFSET_FILL );
    }

    LOGD(OPENGL_DEBUG, "grDepthBiasLevel" );
}

#ifdef GLIDE3

FX_ENTRY void FX_CALL 
grDepthRange( FxFloat n, FxFloat f )
{
    glDepthRange(n, f);
}

#endif