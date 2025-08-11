//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                  Color and Alpha File
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#include <math.h>

#include "OpenGlide.h"
#include "GLRender.h"
#include "GLExtensions.h"
#include "PGTexture.h"
#include "OGLTables.h"
#include "OGLShaders.h"

#include "platform/window.h"


//*************************************************
//* Sets the Dithering Mode 24->16 bits
//*************************************************
FX_ENTRY void FX_CALL
grDitherMode( GrDitherMode_t mode )
{
    LOGD(DONE, "grDitherMode( %d )\n", mode );

    if(Glide.State.DitherMode == mode)
        return;

    RenderDrawPrimitives( );

    Glide.State.DitherMode = mode;

    if ( mode != GR_DITHER_DISABLE )
    {
        // GR_DITHER_2x2 or GR_DITHER_4x4
        glEnable( GL_DITHER );
    }
    else
    {
        glDisable( GL_DITHER );
    }

    LOGD(GLIDE_DEBUG, "grDitherMode" );
}

//*************************************************
//* Sets the Constant color
//*************************************************
FX_ENTRY void FX_CALL
grConstantColorValue( GrColor_t value )
{
    if(Glide.State.ConstantColorValue == value)
        return;

    RenderDrawPrimitives();

    LOGD(DONE, "grConstantColorValue( 0x%X )\n", value );

    Glide.State.ConstantColorValue = value;
    ConvertColorF( value, 
                   OpenGL.ConstantColor[ 0 ], 
                   OpenGL.ConstantColor[ 1 ], 
                   OpenGL.ConstantColor[ 2 ], 
                   OpenGL.ConstantColor[ 3 ] );

    OGLShaders_UpdateUniform(SU_CONST_COLOR);
}


//*************************************************
//* Sets the Constant color
//*************************************************
#ifndef GLIDE3
FX_ENTRY void FX_CALL
grConstantColorValue4( float a, float r, float g, float b )
{
    LOGD(DONE, "grConstantColorValue4( %f, %f, %f, %f )\n", a, r, g, b );

    RenderDrawPrimitives();

    Glide.State.ConstantColorValue = ConvertConstantColor( r, g, b, a );
    OpenGL.ConstantColor[ 0 ] = r * D1OVER255;
    OpenGL.ConstantColor[ 1 ] = g * D1OVER255;
    OpenGL.ConstantColor[ 2 ] = b * D1OVER255;
    OpenGL.ConstantColor[ 3 ] = a * D1OVER255;
    
    OGLShaders_UpdateUniform(SU_CONST_COLOR);
}
#endif

//*************************************************
//* Sets the Color and Alpha mask
//*************************************************
FX_ENTRY void FX_CALL
grColorMask( FxBool rgb, FxBool a )
{
    if(Glide.State.ColorMask == rgb && Glide.State.AlphaMask == a)
        return;

    LOGD(DONE, "grColorMask( %s, %s )\n", 
        rgb ? "TRUE" : "FALSE", a  ? "TRUE" : "FALSE" );

    RenderDrawPrimitives( );

    Glide.State.ColorMask = rgb;
    Glide.State.AlphaMask = a;
    OpenGL.ColorMask = rgb || a;

    glColorMask( rgb, rgb, rgb, a );

    LOGD(GLIDE_DEBUG, "grColorMask" );
}

FX_ENTRY void FX_CALL
grColorCombine( GrCombineFunction_t function, GrCombineFactor_t factor,
                GrCombineLocal_t local, GrCombineOther_t other,
                FxBool invert )
{
    RenderDrawPrimitives( );

    LOGD(PARTDONE|COMBINE, "grColorCombine( %d, %d, %d, %d, %s )\n",
        function, factor, local, other, invert ? "TRUE" : "FALSE" );

    Glide.State.ColorCombineFunction    = function;
    Glide.State.ColorCombineFactor      = factor;
    Glide.State.ColorCombineLocal       = local;
    Glide.State.ColorCombineOther       = other;
    Glide.State.ColorCombineInvert      = invert;

    if(GLExt.ShaderEnabled)
    {
        OGLShaders_UpdateUniform(SU_COLORCOMBINE);
    }
    else
    {
        Glide.CLocal = CombineFloat::colorCombineTable[ factor ][ function ].local;
        Glide.COther = CombineFloat::colorCombineTable[ factor ][ function ].other;
        if ( CombineFloat::colorCombineTable[ factor ][ function ].alocal )
        {
            Glide.ALocal = true;
        }
        if ( CombineFloat::colorCombineTable[ factor ][ function ].aother )
        {
            Glide.AOther = true;
        }

        Glide.iteratedRGB = colorCombineIterated[factor][function][local][other];
        CombineFloat::ColorFunctionFunc = CombineFloat::colorCombineTable[ factor ][ function ].func;
        CombineFloat::ColorFactorFunc = CombineFloat::colorCombineTable[ factor ][ function ].factorfunc;
        CombinePacked::ColorFunctionFunc = CombinePacked::colorCombineTable[ factor ][ function ].func;
        CombinePacked::ColorFactorFunc = CombinePacked::colorCombineTable[ factor ][ function ].factorfunc;

        // Need to verify the statement below because of the factor will only be used if there
        // is need, so we may need not to enable the texture

        if ( ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) &&
            ( Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL );
        }
        else
        if ( ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB ) &&
            ( Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_BLEND );
        }
        else
    /*    if (( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_ONE ) &&
            ( Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) &&
            ( ( Glide.State.ColorCombineFunction == GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA ) || 
            ( Glide.State.ColorCombineFunction == GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL ) ) )
        {
            glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ADD );
        }
        else*/
        {
            glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
        }
    }

    if ( ( (function >= GR_COMBINE_FUNCTION_SCALE_OTHER && function <= GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA) /*other*/ &&
            ( other == GR_COMBINE_OTHER_TEXTURE ) &&
            ( Glide.State.TextureCombineCFunction != GR_COMBINE_FUNCTION_ZERO )
         )
        || ( factor == GR_COMBINE_FACTOR_TEXTURE_ALPHA )
        || ( factor == GR_COMBINE_FACTOR_ONE_MINUS_TEXTURE_ALPHA )
        || ( factor == GR_COMBINE_FACTOR_TEXTURE_RGB ) 
    )
    {
        OpenGL.ColorTexture = true;
    }
    else
    {
        OpenGL.ColorTexture = false;
    }

    LOGD(COMBINE, "color combine ctex=%d blend=%d, atex=%d\n", OpenGL.ColorTexture, (bool)OpenGL.Blend, OpenGL.AlphaTexture);

    OpenGL_EnableTMU(0, OpenGL.ColorTexture || ( OpenGL.Blend && OpenGL.AlphaTexture ) );
}

#ifndef GLIDE3
//*************************************************
FX_ENTRY void FX_CALL
guColorCombineFunction( GrColorCombineFnc_t fnc )
{
    LOGD(PARTDONE|COMBINE, "guColorCombineFunction( %d )\n", fnc );

    switch ( fnc )
    {
        case GR_COLORCOMBINE_ZERO:                              //0x0
            grColorCombine( GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_NONE,
                        GR_COMBINE_LOCAL_NONE, GR_COMBINE_OTHER_NONE, FXFALSE );
            break;

        case GR_COLORCOMBINE_CCRGB:                             //0x1
            grColorCombine( GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, 
                GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_NONE, FXFALSE );
            break;

        case GR_COLORCOMBINE_ITRGB:                             //0x2
            grColorCombine( GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE,
                        GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_NONE, FXFALSE );
            break;

        case GR_COLORCOMBINE_DECAL_TEXTURE:                     //0x4
            grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, 
                GR_COMBINE_LOCAL_NONE, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
            break;

        case GR_COLORCOMBINE_TEXTURE_TIMES_CCRGB:               //0x5
            grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, 
                GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
            break;

        case GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB:               //0x6
            grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, 
                GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
            break;

        case GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB_ADD_ALPHA:     //0x8
            grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA, GR_COMBINE_FACTOR_LOCAL, 
                GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
            break;

        case GR_COLORCOMBINE_TEXTURE_TIMES_ALPHA:               //0x9
            grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL_ALPHA, 
                GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
            break;

        case GR_COLORCOMBINE_TEXTURE_TIMES_ALPHA_ADD_ITRGB:     //0xa
            grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL, GR_COMBINE_FACTOR_LOCAL_ALPHA, 
                GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
            break;

        case GR_COLORCOMBINE_TEXTURE_ADD_ITRGB:                 //0xb
            grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL, GR_COMBINE_FACTOR_ONE, 
                GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
            break;

        case GR_COLORCOMBINE_TEXTURE_SUB_ITRGB:                 //0xc
            grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL, GR_COMBINE_FACTOR_ONE, 
                GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
            break;

        case GR_COLORCOMBINE_DIFF_SPEC_A:                       //0xe
            grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL, GR_COMBINE_FACTOR_LOCAL_ALPHA, 
                GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
            break;

        case GR_COLORCOMBINE_DIFF_SPEC_B:                       //0xf
            grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA, GR_COMBINE_FACTOR_LOCAL, 
                GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
            break;

        case GR_COLORCOMBINE_ONE:                               //0x10
            grColorCombine( GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_ONE,
                        GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_NONE, FXTRUE );
            break;

        case GR_COLORCOMBINE_ITRGB_DELTA0:                      //0x3
            grColorCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE,
                        GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
            break;

        case GR_COLORCOMBINE_TEXTURE_TIMES_ITRGB_DELTA0:        //0x7
        case GR_COLORCOMBINE_CCRGB_BLEND_ITRGB_ON_TEXALPHA:     //0xd
            break;
    }
}
#endif

//*************************************************
//* Sets the Alpha Test Reference Value
//*************************************************
FX_ENTRY void FX_CALL
grAlphaTestReferenceValue( GrAlpha_t value )
{
    if(Glide.State.AlphaReferenceValue == value)
        return;

    RenderDrawPrimitives( );

    LOGD(DONE, "grAlphaTestReferenceValue( %d )\n", value );
    Glide.State.AlphaReferenceValue = value;
    OpenGL.AlphaReferenceValue = value * D1OVER255;
    glAlphaFunc( OpenGL.AlphaTestFunction, OpenGL.AlphaReferenceValue );

    LOGD(COLORS, "Alpha Test Val %d %f\n", Glide.State.AlphaReferenceValue, OpenGL.AlphaReferenceValue);
    LOGD(GLIDE_DEBUG, "grAlphaTestReferenceValue" );
}

//*************************************************
//* Sets the Alpha Test Function
//*************************************************
FX_ENTRY void FX_CALL
grAlphaTestFunction( GrCmpFnc_t function )
{
    // We can do this just because we know the constant values for both OpenGL and Glide
    // To port it to anything else than OpenGL we NEED to change this code
    OpenGL.AlphaTestFunction = GL_NEVER + function;

    if(!OpenGL.AlphaTestFunction.changed())
      return;

    RenderDrawPrimitives( );

    LOGD(DONE, "grAlphaTestFunction( %d )\n", function );

    Glide.State.AlphaTestFunction = function;

    glAlphaFunc( OpenGL.AlphaTestFunction, OpenGL.AlphaReferenceValue );

    if(OpenGL_IsAlphaTest_Enable())
        glEnable(GL_ALPHA_TEST);
    else
        glDisable(GL_ALPHA_TEST);

    LOGD(GLIDE_DEBUG, "grAlphaTestFunction" );
}

//*************************************************
FX_ENTRY void FX_CALL
grAlphaBlendFunction( GrAlphaBlendFnc_t rgb_sf,   GrAlphaBlendFnc_t rgb_df,
                      GrAlphaBlendFnc_t alpha_sf, GrAlphaBlendFnc_t alpha_df )
{
    Glide.State.AlphaBlendRgbSf     = rgb_sf;
    Glide.State.AlphaBlendRgbDf     = rgb_df;
    Glide.State.AlphaBlendAlphaSf   = alpha_sf;
    Glide.State.AlphaBlendAlphaDf   = alpha_df;

    switch ( rgb_sf )
    {
    case GR_BLEND_ZERO:                 OpenGL.SrcBlend = GL_ZERO;                  break;
    case GR_BLEND_ONE:                  OpenGL.SrcBlend = GL_ONE;                   break;
    case GR_BLEND_DST_COLOR:            OpenGL.SrcBlend = GL_DST_COLOR;             break;
    case GR_BLEND_ONE_MINUS_DST_COLOR:  OpenGL.SrcBlend = GL_ONE_MINUS_DST_COLOR;   break;
    case GR_BLEND_SRC_ALPHA:            OpenGL.SrcBlend = GL_SRC_ALPHA;             break;
    case GR_BLEND_ONE_MINUS_SRC_ALPHA:  OpenGL.SrcBlend = GL_ONE_MINUS_SRC_ALPHA;   break;
    case GR_BLEND_DST_ALPHA:            OpenGL.SrcBlend = GL_DST_ALPHA;             break;
    case GR_BLEND_ONE_MINUS_DST_ALPHA:  OpenGL.SrcBlend = GL_ONE_MINUS_DST_ALPHA;   break;
    case GR_BLEND_ALPHA_SATURATE:       OpenGL.SrcBlend = GL_SRC_ALPHA_SATURATE;    break;

    default:
        if(LOG_ENABLED(GLIDE_DEBUG,'D'))
        {
            LOGD(GLIDE_DEBUG, "grAlphaBlendFunction: Unknow RGB source blend factor.\n" );
            OpenGL.SrcBlend = GL_ONE;
        }
        break;
    }

    switch ( rgb_df )
    {
    case GR_BLEND_ZERO:                 OpenGL.DstBlend = GL_ZERO;                  break;
    case GR_BLEND_ONE:                  OpenGL.DstBlend = GL_ONE;                   break;
    case GR_BLEND_SRC_COLOR:            OpenGL.DstBlend = GL_SRC_COLOR;             break;
    case GR_BLEND_ONE_MINUS_SRC_COLOR:  OpenGL.DstBlend = GL_ONE_MINUS_SRC_COLOR;   break;
    case GR_BLEND_SRC_ALPHA:            OpenGL.DstBlend = GL_SRC_ALPHA;             break;
    case GR_BLEND_ONE_MINUS_SRC_ALPHA:  OpenGL.DstBlend = GL_ONE_MINUS_SRC_ALPHA;   break;
    case GR_BLEND_DST_ALPHA:            OpenGL.DstBlend = GL_DST_ALPHA;             break;
    case GR_BLEND_ONE_MINUS_DST_ALPHA:  OpenGL.DstBlend = GL_ONE_MINUS_DST_ALPHA;   break;
    case GR_BLEND_PREFOG_COLOR:         OpenGL.DstBlend = GL_ONE;                   break;

    default:
        if(LOG_ENABLED(GLIDE_DEBUG,'D'))
        {
            LOGD(GLIDE_DEBUG,  "grAlphaBlendFunction: Unknow RGB destination blend factor.\n" );
            OpenGL.DstBlend = GL_ZERO;
        }
        break;
    }

    switch ( alpha_sf )
    {
    case GR_BLEND_ZERO:                 OpenGL.SrcAlphaBlend = GL_ZERO;                 break;
    case GR_BLEND_ONE:                  OpenGL.SrcAlphaBlend = GL_ONE;                  break;
    case GR_BLEND_DST_COLOR:            OpenGL.SrcAlphaBlend = GL_DST_COLOR;            break;
    case GR_BLEND_ONE_MINUS_DST_COLOR:  OpenGL.SrcAlphaBlend = GL_ONE_MINUS_DST_COLOR;  break;
    case GR_BLEND_SRC_ALPHA:            OpenGL.SrcAlphaBlend = GL_SRC_ALPHA;            break;
    case GR_BLEND_ONE_MINUS_SRC_ALPHA:  OpenGL.SrcAlphaBlend = GL_ONE_MINUS_SRC_ALPHA;  break;
    case GR_BLEND_DST_ALPHA:            OpenGL.SrcAlphaBlend = GL_DST_ALPHA;            break;
    case GR_BLEND_ONE_MINUS_DST_ALPHA:  OpenGL.SrcAlphaBlend = GL_ONE_MINUS_DST_ALPHA;  break;
    case GR_BLEND_ALPHA_SATURATE:       OpenGL.SrcAlphaBlend = GL_SRC_ALPHA_SATURATE;   break;
    }

    switch ( alpha_df )
    {
    case GR_BLEND_ZERO:                 OpenGL.DstAlphaBlend = GL_ZERO;                 break;
    case GR_BLEND_ONE:                  OpenGL.DstAlphaBlend = GL_ONE;                  break;
    case GR_BLEND_SRC_COLOR:            OpenGL.DstAlphaBlend = GL_SRC_COLOR;            break;
    case GR_BLEND_ONE_MINUS_SRC_COLOR:  OpenGL.DstAlphaBlend = GL_ONE_MINUS_SRC_COLOR;  break;
    case GR_BLEND_SRC_ALPHA:            OpenGL.DstAlphaBlend = GL_SRC_ALPHA;            break;
    case GR_BLEND_ONE_MINUS_SRC_ALPHA:  OpenGL.DstAlphaBlend = GL_ONE_MINUS_SRC_ALPHA;  break;
    case GR_BLEND_DST_ALPHA:            OpenGL.DstAlphaBlend = GL_DST_ALPHA;            break;
    case GR_BLEND_ONE_MINUS_DST_ALPHA:  OpenGL.DstAlphaBlend = GL_ONE_MINUS_DST_ALPHA;  break;
    case GR_BLEND_PREFOG_COLOR:         OpenGL.DstAlphaBlend = GL_ONE;                  break;
    }

    OpenGL.Blend = !(( rgb_sf == GR_BLEND_ONE ) && ( rgb_df == GR_BLEND_ZERO ));

    if(!OpenGL.Blend.changed() && !OpenGL.SrcBlend.changed() && !OpenGL.DstBlend.changed() 
        && !OpenGL.SrcAlphaBlend.changed() && !OpenGL.DstAlphaBlend.changed())
    {
        //LOGD(COLORS|DEFAULT, "skip blend %x %x %x %x\n", OpenGL.SrcBlend.mNew, OpenGL.DstBlend.mNew, OpenGL.SrcAlphaBlend.mNew, OpenGL.DstAlphaBlend.mNew);
        //LOGD(COLORS, "srcalphablend: %x %x\n", (GLenum)OpenGL.SrcAlphaBlend.mState, (GLenum)OpenGL.SrcAlphaBlend.mNew);
        return;
    }
    else
    {
        //LOGD(DEFAULT, "glide blend: %x %x\n", rgb_sf, rgb_df);
        //LOGD(COLORS, "blend: %s %x %x %x %x\n", OpenGL.Blend.mNew ? "enable" : "disable", OpenGL.SrcBlend.mNew, OpenGL.DstBlend.mNew, OpenGL.SrcAlphaBlend.mNew, OpenGL.DstAlphaBlend.mNew);
    }

    Glide.AlphaBuffering = (Glide.State.AlphaMask != 0) &&
            ( 
            (Glide.State.AlphaBlendRgbSf == GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendRgbSf == GR_BLEND_ONE_MINUS_DST_ALPHA) ||
            (Glide.State.AlphaBlendRgbDf == GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendRgbDf == GR_BLEND_ONE_MINUS_DST_ALPHA) ||
            (Glide.State.AlphaBlendAlphaSf== GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendAlphaSf == GR_BLEND_ONE_MINUS_DST_ALPHA) ||
            (Glide.State.AlphaBlendAlphaDf == GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendAlphaDf == GR_BLEND_ONE_MINUS_DST_ALPHA)
            );

    RenderDrawPrimitives( );

    LOGD(PARTDONE, "grAlphaBlendFunction( %d, %d, %d, %d )\n",
        rgb_sf, rgb_df, alpha_sf, alpha_df );

    if ( !p_glBlendFuncSeparateEXT )
    {
        glBlendFunc( OpenGL.SrcBlend, OpenGL.DstBlend );
    }
    else
    {
        p_glBlendFuncSeparateEXT( OpenGL.SrcBlend, OpenGL.DstBlend, 
                                  OpenGL.SrcAlphaBlend, OpenGL.DstAlphaBlend );
    }

    //LOGD(COMBINE, "alpha blend ctex=%d blend=%d, atex=%d\n", OpenGL.ColorTexture, (bool)OpenGL.Blend, OpenGL.AlphaTexture);

    OpenGL_EnableTMU(0, OpenGL.ColorTexture || ( OpenGL.Blend && OpenGL.AlphaTexture ) );

    if ( OpenGL.Blend )
        glEnable( GL_BLEND );
    else
        glDisable( GL_BLEND );

    LOGD(GLIDE_DEBUG,  "grAlphaBlendFunction" );
}

//*************************************************
FX_ENTRY void FX_CALL
grAlphaCombine( GrCombineFunction_t function, GrCombineFactor_t factor,
                GrCombineLocal_t local, GrCombineOther_t other,
                FxBool invert )
{
    RenderDrawPrimitives( );

    LOGD(PARTDONE|COMBINE, "grAlphaCombine( %d, %d, %d, %d, %s )\n",
        function, factor, local, other, invert ? "TRUE" : "FALSE" );

    Glide.State.AlphaFunction = function;
    Glide.State.AlphaFactor = factor;
    Glide.State.AlphaLocal = local;
    Glide.State.AlphaOther = other;
    Glide.State.AlphaInvert = invert;

    if(GLExt.ShaderEnabled)
    {
        OGLShaders_UpdateUniform(SU_ALPHACOMBINE);
    }
    else
    {
        Glide.ALocal = CombineFloat::alphaCombineTable[ factor ][ function ].local;
        Glide.AOther = CombineFloat::alphaCombineTable[ factor ][ function ].other;
        CombineFloat::AlphaFactorFunc = CombineFloat::alphaCombineTable[ factor ][ function ].func;
        CombinePacked::AlphaFactorFunc = CombinePacked::alphaCombineTable[ factor ][ function ].func;
        Glide.iteratedA = alphaCombineIterated[factor][function][local][other];
    }

    OpenGL.AlphaTexture = ( (function >= GR_COMBINE_FUNCTION_SCALE_OTHER && function <= GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA) && ( other == GR_COMBINE_OTHER_TEXTURE ) )
        || factor == GR_COMBINE_FACTOR_TEXTURE_ALPHA || factor == GR_COMBINE_FACTOR_ONE_MINUS_TEXTURE_ALPHA;

    if(OpenGL_IsAlphaTest_Enable())
        glEnable(GL_ALPHA_TEST);
    else
        glDisable(GL_ALPHA_TEST);

    LOGD(COMBINE, "alpha combine ctex=%d blend=%d, atex=%d\n", OpenGL.ColorTexture, (bool)OpenGL.Blend, OpenGL.AlphaTexture);

    OpenGL_EnableTMU(0, OpenGL.ColorTexture || ( OpenGL.Blend && OpenGL.AlphaTexture ) );
}

//*************************************************
FX_ENTRY void FX_CALL
grAlphaControlsITRGBLighting( FxBool enable )
{
    LOGD(NOTDONE, "grAlphaControlsTGBALighting( %s )\n", enable ? "TRUE" : "FALSE" );
}

#ifndef GLIDE3
//*************************************************
FX_ENTRY void FX_CALL
guAlphaSource( GrAlphaSource_t dwMode )
{
    LOGD(PARTDONE|COMBINE, "guAlphaSource( %d )\n", dwMode );

    switch ( dwMode )
    {
        case GR_ALPHASOURCE_CC_ALPHA:                               //0x00
            grAlphaCombine( GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, 
                GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_NONE, FXFALSE );
            break;

        case GR_ALPHASOURCE_ITERATED_ALPHA:                         //0x01
            grAlphaCombine( GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, 
                GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_NONE, FXFALSE );
            break;

        case GR_ALPHASOURCE_TEXTURE_ALPHA:                          //0x02
            grAlphaCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, 
                GR_COMBINE_LOCAL_NONE, GR_COMBINE_OTHER_TEXTURE, FXFALSE );
            break;

        case GR_ALPHASOURCE_TEXTURE_ALPHA_TIMES_ITERATED_ALPHA:     //0x03
            grAlphaCombine( GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, 
                GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE ); 
            break;
    }
}
#endif

//*************************************************
//* Sets the ChromaKey Value for comparison
//*************************************************
FX_ENTRY void FX_CALL
grChromakeyValue( GrColor_t value )
{
    if(Glide.State.ChromakeyValue == value)
        return;

    LOGD(DONE|COLORS, "grChromakeyValue( 0x%X )\n", value );

    RenderDrawPrimitives( );

    OGLByteColor ChromaColorARGB = ConvertColor2ARGB( value, Glide.State.ColorFormat);

    for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
        Textures[i]->ChromakeyValue( ChromaColorARGB );

    Glide.State.ChromakeyValue = value;

    OGLShaders_UpdateUniform(SU_CHROMAKEYVALUE);
}

//*************************************************
//* Sets the ChromaKey Mode
//*************************************************
FX_ENTRY void FX_CALL
grChromakeyMode( GrChromakeyMode_t mode )
{
    if(Glide.State.ChromaKeyMode == mode)
        return;

    RenderDrawPrimitives( );

    LOGD(DONE|COLORS, "grChromakeyMode( %s )\n", mode ? "TRUE" : "FALSE" );

    for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
        Textures[i]->ChromakeyMode( mode );

    Glide.State.ChromaKeyMode = mode;

    OpenGL.ChromaKey = (mode == GR_CHROMAKEY_ENABLE);

    OGLShaders_UpdateUniform(SU_CHROMAKEY);
}

#ifndef GLIDE3
//*************************************************
FX_ENTRY void FX_CALL
grGammaCorrectionValue( float value )
{
    LOGD(COLORS|PARTDONE, "grGammaCorrectionValue( %f )\n", value );
    RenderDrawPrimitives();

    OpenGL.Gamma[2] = OpenGL.Gamma[1] = OpenGL.Gamma[0] = value;
    OpenGL.GammaCorretion = (value != 1.0f);

#if OG_SHADER_GAMMA_CORRECTION
    if(GLExt.ShaderEnabled)
        OGLShaders_UpdateUniform(SU_GAMMA);
    else
#endif
    {
        SetGamma(OpenGL.Gamma);
    }

    LOGD(GLIDE_DEBUG, "grGammaCorrectionValue" );
}
#else

FX_ENTRY void FX_CALL 
guGammaCorrectionRGB( FxFloat red, FxFloat green, FxFloat blue )
{
    LOGD(COLORS, "guGammaCorrectionRGB %f %f %f.\n", red, green, blue);

    OpenGL.Gamma[0] = red;
    OpenGL.Gamma[1] = green;
    OpenGL.Gamma[2] = blue;
    OpenGL.GammaCorretion = (red != 1.0f || green != 1.0f || blue != 1.0f);

#if OG_SHADER_GAMMA_CORRECTION
    if(GLExt.ShaderEnabled)
        OGLShaders_UpdateUniform(SU_GAMMA);
    else
#endif
    {
        SetGamma(OpenGL.Gamma);
    }
}

FX_ENTRY void FX_CALL 
grLoadGammaTable( FxU32 nentries, FxU32 *red, FxU32 *green, FxU32 *blue)
{
    LOGW(NOTDONE|MISC|DEFAULT, "grLoadGammaTable not implemented\n" );
}


#endif
