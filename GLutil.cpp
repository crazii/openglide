//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                      Utility File
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************
#include <stdlib.h>

#include "wrapper_config.h"
#include "OpenGlide.h"
#include "GLExtensions.h"
#include "OGLTables.h"

#include "platform/window.h"


// Extern prototypes
extern unsigned long    NumberOfErrors;

// Functions

void ConvertColorB( GrColor_t GlideColor, FxU8 &R, FxU8 &G, FxU8 &B, FxU8 &A )
{
    switch ( Glide.State.ColorFormat )
    {
    case GR_COLORFORMAT_ARGB:   //0xAARRGGBB
        A = (FxU8)( ( GlideColor & 0xFF000000 ) >> 24 );
        R = (FxU8)( ( GlideColor & 0x00FF0000 ) >> 16 );
        G = (FxU8)( ( GlideColor & 0x0000FF00 ) >>  8 );
        B = (FxU8)( ( GlideColor & 0x000000FF )       );
        break;

    case GR_COLORFORMAT_ABGR:   //0xAABBGGRR
        A = (FxU8)( ( GlideColor & 0xFF000000 ) >> 24 );
        B = (FxU8)( ( GlideColor & 0x00FF0000 ) >> 16 );
        G = (FxU8)( ( GlideColor & 0x0000FF00 ) >>  8 );
        R = (FxU8)( ( GlideColor & 0x000000FF )       );
        break;

    case GR_COLORFORMAT_RGBA:   //0xRRGGBBAA
        R = (FxU8)( ( GlideColor & 0xFF000000 ) >> 24 );
        G = (FxU8)( ( GlideColor & 0x00FF0000 ) >> 16 );
        B = (FxU8)( ( GlideColor & 0x0000FF00 ) >>  8 );
        A = (FxU8)( ( GlideColor & 0x000000FF )       );
        break;

    case GR_COLORFORMAT_BGRA:   //0xBBGGRRAA
        B = (FxU8)( ( GlideColor & 0xFF000000 ) >> 24 );
        G = (FxU8)( ( GlideColor & 0x00FF0000 ) >> 16 );
        R = (FxU8)( ( GlideColor & 0x0000FF00 ) >>  8 );
        A = (FxU8)( ( GlideColor & 0x000000FF )       );
        break;
    }
}

FxU32 ConvertColor2ARGB( GrColor_t C,  GrColorFormat_t inputFmt)
{
    FxU32 ret;
    switch ( inputFmt )
    {
    case GR_COLORFORMAT_ARGB:   //0xAARRGGBB
        ret = C;
        break;

    case GR_COLORFORMAT_ABGR:   //0xAABBGGRR
        ret = ( ( C & 0xFF00FF00 ) |
              ( ( C & 0x00FF0000 ) >> 16 ) |
              ( ( C & 0x000000FF ) <<  16 ) );
        break;

    case GR_COLORFORMAT_RGBA:   //0xRRGGBBAA
        ret = ( ( C >> 8 ) | ( C << 24 ) );
        //LOGD(COLORS|DEFAULT, "ConvertColor2ARGB color=%x RGB=%x A=%x result=%x\n", GlideColor, ( GlideColor >> 8 ), ( GlideColor << 24 ), C);
        break;

    case GR_COLORFORMAT_BGRA:   //0xBBGGRRAA
        ret = ( ( ( C ) >> 24 )             |   //B
              ( ( C & 0x00FF0000 ) >>  8 )  |   //G
              ( ( C & 0x0000FF00 ) <<  8 )  |   //R
               (C << 24) );                     //A
        break;
    default:
        LOGE(DEFAULT, "ConvertColor2ARGB: invalid input format.\n");
        break;
    }
    return ret;
}

GrColor_t ConvertColor(FxU32 C, GrColorFormat_t inputFmt)
{
    C = ConvertColor2ARGB(C, inputFmt);

    GrColor_t GlideColor;
    switch ( Glide.State.ColorFormat )
    {
    case GR_COLORFORMAT_ARGB:   //0xAARRGGBB
        GlideColor = C;
        break;
    case GR_COLORFORMAT_ABGR:   //0xAABBGGRR
        GlideColor = ( ( C & 0xFF00FF00 ) |
              ( ( C & 0x00FF0000 ) >> 16 ) |
              ( ( C & 0x000000FF ) <<  16 ) );
        break;

    case GR_COLORFORMAT_RGBA:   //0xRRGGBBAA
        GlideColor = ( ( C >> 24 ) | //A
               ( ( C) << 8 ) ); //RGB
        break;

    case GR_COLORFORMAT_BGRA:   //0xBBGGRRAA
        GlideColor = ( (C >> 24)            |   //A
              ( ( C & 0x00FF0000 ) >>  8 )  |   //R
              ( ( C & 0x0000FF00 ) <<  8 )  |   //G
              ( C  << 24 ));                    //B
        break;
    }
    return GlideColor;
}

GrColor_t ConvertConstantColor( float R, float G, float B, float A )
{
    GrColor_t r = (GrColor_t) R;
    GrColor_t g = (GrColor_t) G;
    GrColor_t b = (GrColor_t) B;
    GrColor_t a = (GrColor_t) A;

    switch ( Glide.State.ColorFormat )
    {
    case GR_COLORFORMAT_ARGB:   //0xAARRGGBB
        return ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b;

    case GR_COLORFORMAT_ABGR:   //0xAABBGGRR
        return ( a << 24 ) | ( b << 16 ) | ( g << 8 ) | r;

    case GR_COLORFORMAT_RGBA:   //0xRRGGBBAA
        return ( r << 24 ) | ( g << 16 ) | ( b << 8 ) | a;

    case GR_COLORFORMAT_BGRA:   //0xBBGGRRAA
        return ( b << 24 ) | ( g << 16 ) | ( r << 8 ) | a;
    }

    return 0;
}

void ConvertColorF( GrColor_t GlideColor, float &R, float &G, float &B, float &A )
{
    switch ( Glide.State.ColorFormat )
    {
    case GR_COLORFORMAT_ARGB:   //0xAARRGGBB
        A = (float)( ( GlideColor              ) >> 24 ) * D1OVER255;
        R = (float)( ( GlideColor & 0x00FF0000 ) >> 16 ) * D1OVER255;
        G = (float)( ( GlideColor & 0x0000FF00 ) >>  8 ) * D1OVER255;
        B = (float)( ( GlideColor & 0x000000FF )       ) * D1OVER255;
        break;

    case GR_COLORFORMAT_ABGR:   //0xAABBGGRR
        A = (float)( ( GlideColor              ) >> 24 ) * D1OVER255;
        B = (float)( ( GlideColor & 0x00FF0000 ) >> 16 ) * D1OVER255;
        G = (float)( ( GlideColor & 0x0000FF00 ) >>  8 ) * D1OVER255;
        R = (float)( ( GlideColor & 0x000000FF )       ) * D1OVER255;
        break;

    case GR_COLORFORMAT_RGBA:   //0xRRGGBBAA
        R = (float)( ( GlideColor              ) >> 24 ) * D1OVER255;
        G = (float)( ( GlideColor & 0x00FF0000 ) >> 16 ) * D1OVER255;
        B = (float)( ( GlideColor & 0x0000FF00 ) >>  8 ) * D1OVER255;
        A = (float)( ( GlideColor & 0x000000FF )       ) * D1OVER255;
        break;

    case GR_COLORFORMAT_BGRA:   //0xBBGGRRAA
        B = (float)( ( GlideColor              ) >> 24 ) * D1OVER255;
        G = (float)( ( GlideColor & 0x00FF0000 ) >> 16 ) * D1OVER255;
        R = (float)( ( GlideColor & 0x0000FF00 ) >>  8 ) * D1OVER255;
        A = (float)( ( GlideColor & 0x000000FF )       ) * D1OVER255;
        break;
    }
}

//*************************************************
FxU32 GetTexSize( const int Lod, const int aspectRatio, const int format )
{
    /*
    ** If the format is one of these:
    ** GR_TEXFMT_RGB_332
    ** GR_TEXFMT_YIQ_422
    ** GR_TEXFMT_ALPHA_8
    ** GR_TEXFMT_INTENSITY_8
    ** GR_TEXFMT_ALPHA_INTENSITY_44
    ** GR_TEXFMT_P_8
    ** Reduces the size by 2
    */
    return nSquareLod[ (GrTextureFormat_t)(char)format + 1 ][ ASPECT2INDEX(aspectRatio) ][ LOD2INDEX(Lod) ];
}

FX_ENTRY int FX_CALL getConfigCount(void)
{
    return CFG_GetCount();
}

FX_ENTRY ConfigMeta* FX_CALL getConfig(int index)
{
    const char* name = NULL;
    const char* val = NULL;
    if( CFG_GetEntry(index, &name, &val) )
        return CFG_GetMetadata(name);

    static ConfigMeta s;
    return &s;
}

FX_ENTRY void FX_CALL setConfig(const char* name, int val)
{
    CFG_SetInt(name, val);
}

FX_ENTRY void FX_CALL saveConfig()
{
    CFG_Save();
}

//SGD2FreeRes support
FX_ENTRY void FX_CALL setCustomScreenSize(FxU32 width, FxU32 height)
{
    LOGD(INIT, "OG: set custom resolution: %d %d\n", width, height);
    Glide.WindowWidth = width;
    Glide.WindowHeight = height;

    //OpenGL.ScaleX = OpenGL.WindowWidth / (float)Glide.WindowWidth;
    //OpenGL.ScaleY = OpenGL.WindowHeight / (float)Glide.WindowHeight;
    //grClipWindow(0, 0, width, height); //GL not inited yet.
}

// Detect if Processor has MMX Instructions
int DetectMMX( void )
{
#ifdef HAVE_MMX
    FxU32 Result;

#ifdef _MSC_VER
    __asm
    {
        push EAX
        push EDX
        mov EAX, 1
        CPUID
        mov Result, EDX
        pop EDX
        pop EAX
    }
    return Result & 0x00800000;
#endif

#ifdef __GNUC__
	return __builtin_cpu_supports("mmx");

#endif

#else
    return 0;
#endif
}
