//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                     Other Functions
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#include "OpenGlide.h"
#include "GLRender.h"


//*************************************************
//* Sets the External Error Function to call if
//* Glides Generates and Error
//*************************************************
FX_ENTRY void FX_CALL
grErrorSetCallback( void (*function)(const char *string, FxBool fatal) )
{

    LOGD(DONE, "grErrorSetCallback( --- )\n" );


    ExternErrorFunction = function;
}

//*************************************************
//* Sets the Cull Mode
//*************************************************
FX_ENTRY void FX_CALL
grCullMode( GrCullMode_t mode )
{

    LOGD(DONE, "grCullMode( %d )\n", mode );


    RenderDrawPrimitives( );

    Glide.State.CullMode = mode;

    switch ( Glide.State.CullMode )
    {
    case GR_CULL_DISABLE:
        glDisable( GL_CULL_FACE );
        glCullFace( GL_BACK );  // This will be called in initialization
        break;

    case GR_CULL_NEGATIVE:
        glEnable( GL_CULL_FACE );
        if ( Glide.State.OriginInformation == GR_ORIGIN_LOWER_LEFT )
        {
            glFrontFace( GL_CCW );
        }
        else
        {
            glFrontFace( GL_CW );
        }
        break;

    case GR_CULL_POSITIVE:
        glEnable( GL_CULL_FACE );
        if ( Glide.State.OriginInformation == GR_ORIGIN_LOWER_LEFT )
        {
            glFrontFace( GL_CW );
        }
        else
        {
            glFrontFace( GL_CCW );
        }
        break;
    }

    LOGD(OPENGL_DEBUG, "grCullMode" );
}

//*************************************************
//* Set the size and location of the hardware clipping window
//*************************************************
FX_ENTRY void FX_CALL 
grClipWindow( FxU32 minx, FxU32 miny, FxU32 maxx, FxU32 maxy )
{

    LOGD(PARTDONE, "grClipWindow( %d, %d, %d, %d )\n", minx, miny, maxx, maxy );
    RenderDrawPrimitives( );

    minx = CLAMP(minx, 0, Glide.WindowWidth);
    maxx = CLAMP(maxx, 0, Glide.WindowWidth);
    miny = CLAMP(miny, 0, Glide.WindowHeight);
    maxy = CLAMP(maxy, 0, Glide.WindowHeight);

    Glide.State.ClipMinX = minx;
    Glide.State.ClipMaxX = maxx;
    Glide.State.ClipMinY = miny;
    Glide.State.ClipMaxY = maxy;
    // calculate the corresponding OpenGL coords
    // (the multiplication has to come first because the values are integers)
    const FxU32& x = OpenGL.ClipOffsetX, &y = OpenGL.ClipOffsetY;
    const float& scalex = OpenGL.ScaleX, &scaley = OpenGL.ScaleY;
    OpenGL.ClipMinX = x + scalex * minx;
    OpenGL.ClipMaxX = x + scalex * maxx;
    OpenGL.ClipMinY = y + scaley * miny;
    OpenGL.ClipMaxY = y + scaley * maxy;
    LOGD(MISC, "grClipWindow - OpenGL ( %d, %d, %d, %d )\n", OpenGL.ClipMinX, OpenGL.ClipMinY, OpenGL.ClipMaxX, OpenGL.ClipMaxY );

    glMatrixMode( GL_PROJECTION );
    glLoadIdentity();

    if ( Glide.State.OriginInformation == GR_ORIGIN_LOWER_LEFT )
    {
        glOrtho( Glide.State.ClipMinX, Glide.State.ClipMaxX,
                 Glide.State.ClipMinY, Glide.State.ClipMaxY,
                 OpenGL.ZNear, OpenGL.ZFar );
        glViewport( OpenGL.ClipMinX, OpenGL.ClipMinY,
                    OpenGL.ClipMaxX - OpenGL.ClipMinX,
                    OpenGL.ClipMaxY - OpenGL.ClipMinY );
        // Used for the buffer clearing
        glScissor( OpenGL.ClipMinX, OpenGL.ClipMinY,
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
        // Used for the buffer clearing
        glScissor( OpenGL.ClipMinX, OpenGL.WindowHeight - OpenGL.ClipMaxY,
                   OpenGL.ClipMaxX - OpenGL.ClipMinX,
                   OpenGL.ClipMaxY - OpenGL.ClipMinY );
    }

    glMatrixMode( GL_MODELVIEW );
}

//*************************************************
FX_ENTRY void FX_CALL 
grDisableAllEffects( void )
{

    LOGD(PARTDONE, "grDisableAllEffects( )\n" );


    grAlphaBlendFunction( GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO );
    grAlphaTestFunction( GR_CMP_ALWAYS );
    grChromakeyMode( GR_CHROMAKEY_DISABLE );
    grDepthBufferMode( GR_DEPTHBUFFER_DISABLE );
    grFogMode( GR_FOG_DISABLE );
    grColorCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_ITERATED, FXFALSE);
    grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_NONE, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
}

#ifndef GLIDE3

//*************************************************
FX_ENTRY void FX_CALL
grResetTriStats( void )
{

    LOGD(NOTDONE, "grResetTriStats( )\n" );

}

//*************************************************
FX_ENTRY void FX_CALL
grTriStats( FxU32 *trisProcessed, FxU32 *trisDrawn )
{

    LOGD(NOTDONE, "grTriStats( )\n" );

}

//*************************************************
FX_ENTRY void FX_CALL
grHints( GrHint_t hintType, FxU32 hintMask )
{

    LOGD(PARTDONE, "grHints( %d, %d )\n", hintType, hintMask );


    switch( hintType )
    {
    case GR_HINT_STWHINT:
        Glide.State.STWHint = hintMask;
        break;
    }
}

//*************************************************
FX_ENTRY void FX_CALL 
ConvertAndDownloadRle( GrChipID_t        tmu,
                       FxU32             startAddress,
                       GrLOD_t           thisLod,
                       GrLOD_t           largeLod,
                       GrAspectRatio_t   aspectRatio,
                       GrTextureFormat_t format,
                       FxU32             evenOdd,
                       FxU8              *bm_data,
                       long              bm_h,
                       FxU32             u0,
                       FxU32             v0,
                       FxU32             width,
                       FxU32             height,
                       FxU32             dest_width,
                       FxU32             dest_height,
                       FxU16             *tlut )
{

    LOGD(NOTDONE, "ConvertAndDownloadRle( %d, %lu, %d, %d, %d, %d, %d, ---, %l, %lu, %lu, %lu, %lu, %lu, %lu, --- )\n",
        tmu, startAddress, thisLod, largeLod, aspectRatio, format, evenOdd, bm_h, u0, v0, width, height,
        dest_width, dest_height );

}


//*************************************************
FX_ENTRY void FX_CALL 
grCheckForRoom( FxI32 n )
{

    LOGD(NOTDONE, "grCheckForRoom( %l )\n", n );

}

//*************************************************
FX_ENTRY void FX_CALL
grParameterData( FxU32 param, FxU32 components, FxU32 type, FxI32 offset )
{

    LOGD(NOTDONE, "grParameterData( %lu, %lu, %lu, %l )\n",
        param, components, type, offset );

}

//*************************************************
FX_ENTRY int FX_CALL
guEncodeRLE16( void *dst, 
               void *src, 
               FxU32 width, 
               FxU32 height )
{

    LOGD(NOTDONE, "guEncodeRLE16( ---, ---, %lu, %lu ) = 1\n", width, height ); 


    return 1; 
}

//*************************************************
FX_ENTRY FxU32 FX_CALL
guEndianSwapWords( FxU32 value )
{

    LOGD(DONE, "guEndianSwapWords( %lu )\n", value );


    return ( value << 16 ) | ( value >> 16 );
}

//*************************************************
FX_ENTRY FxU16 FX_CALL
guEndianSwapBytes( FxU16 value )
{

    LOGD(DONE, "guEndianSwapBytes( %u )\n", value );


    return ( value << 8 ) | ( value >> 8 );
}

#endif //ifndef GLIDE3

FX_ENTRY void FX_CALL
guMovieStart( void )
{

    LOGD(NOTDONE, "guMovieStart( ) - Not Supported\n" );

}

FX_ENTRY void FX_CALL
guMovieStop( void )
{

    LOGD(NOTDONE, "guMovieStop( ) - Not Supported\n" );

}

FX_ENTRY void FX_CALL
guMovieSetName( const char *name )
{

    LOGD(NOTDONE, "guMovieSetName( ) - Not Supported\n" );

}


#ifdef GLIDE3

FX_ENTRY void FX_CALL 
grViewport( FxI32 x, FxI32 y, FxI32 width, FxI32 height )
{
    LOGE(MISC, "grViewport not implemented.\n");
}

FX_ENTRY void FX_CALL 
grStippleMode( GrStippleMode_t mode )
{
    LOGW(NOTDONE|MISC|DEFAULT, "grStippleMode not implemented.\n" );
}

FX_ENTRY void FX_CALL 
grStipplePattern( GrStipplePattern_t mode )
{
    LOGE(NOTDONE|MISC|DEFAULT, "grStipplePattern not implemented.\n" );
}

FX_ENTRY void FX_CALL 
grCoordinateSpace( GrCoordinateSpaceMode_t mode )
{
    LOGE(MISC|DEFAULT, "grCoordinateSpace not implemented.\n");
    Glide.State.v3.CS = mode;   
}

#endif