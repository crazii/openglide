
#ifndef __OGL_TABLES_H__
#define __OGL_TABLES_H__

#include "OpenGlide.h"

typedef struct 
{
    float h;
    float w;
} OGLAspect;

typedef struct
{
    int width;
    int height;
    int numPixels;
    float inv_width;
    float inv_height;
} OGLTexInfo;


// OGLTextureTables.cpp
#ifdef GLIDE3
#define ASPECT2INDEX(aspectratio) (3-(aspectratio))
#define LOD2INDEX(lod) (11-(lod))
#else
#define ASPECT2INDEX(aspectratio) (aspectratio)
#define LOD2INDEX(lod) ((lod)+3)
#endif

extern OGLAspect texAspects[ 7 ];
extern OGLTexInfo texInfo[ 7 ][ 12 ];
extern FxU32 FmtBPP[0x1C];
extern FxU32 nSquareLod[ 0x1C ][ 7 ][ 12 ];
extern FxU32 nSquareTexLod[ 0x1C ][ 7 ][ 12 ][ 12 ];

// OGLColorAlphaTables.cpp
namespace CombineFloat
{
    typedef float (*ALPHAFACTORFUNCPROC)( float LocalAlpha, float OtherAlpha );
    typedef void  (FASTCALL *COLORFACTORFUNCPROC)( float* Result, float* ColorComponent, float* OtherAlpha );
    typedef void  (*COLORFUNCTIONPROC)( float* Result, float* Result2, float* Local, float* Other);
    extern ALPHAFACTORFUNCPROC  AlphaFactorFunc;
    extern COLORFACTORFUNCPROC  ColorFactorFunc;
    extern COLORFUNCTIONPROC    ColorFunctionFunc;

    typedef struct
    {
        bool                local;
        bool                other;
        ALPHAFACTORFUNCPROC func;
    } OGLAlphaTable;

    typedef struct
    {
        bool                local;
        bool                other;
        bool                alocal;
        bool                aother;
        COLORFACTORFUNCPROC factorfunc;
        COLORFUNCTIONPROC   func;
    } OGLColorTable;

    extern OGLAlphaTable alphaCombineTable[ 14 ][ 17 ];
    extern OGLColorTable colorCombineTable[ 14 ][ 17 ];

    void ColorAlphaCombine(float* pC, float* pC2, float* z, int n);
}

namespace CombinePacked
{

    typedef GLubyte (*ALPHAFACTORFUNCPROC)( GLubyte LocalAlpha, GLubyte OtherAlpha );
    typedef void  (FASTCALL *COLORFACTORFUNCPROC)( GLubyte* Result, GLubyte* ColorComponent, GLubyte* OtherAlpha );
    typedef void  (*COLORFUNCTIONPROC)( GLubyte* Result, GLubyte* Result2, GLubyte* Local, GLubyte* Other);
    extern ALPHAFACTORFUNCPROC  AlphaFactorFunc;
    extern COLORFACTORFUNCPROC  ColorFactorFunc;
    extern COLORFUNCTIONPROC    ColorFunctionFunc;

    typedef struct
    {
        bool                local;
        bool                other;
        ALPHAFACTORFUNCPROC func;
    } OGLAlphaTable;

    typedef struct
    {
        bool                local;
        bool                other;
        bool                alocal;
        bool                aother;
        COLORFACTORFUNCPROC factorfunc;
        COLORFUNCTIONPROC   func;
    } OGLColorTable;

    extern OGLAlphaTable alphaCombineTable[ 14 ][ 17 ];
    extern OGLColorTable colorCombineTable[ 14 ][ 17 ];

    void ColorAlphaCombine(GLubyte* pC, GLubyte* pC2, float* z, int n);
}

extern bool alphaCombineIterated[14][17][3][3];
extern bool colorCombineIterated[14][17][3][3];

// OGLFogTables.cpp
extern FxU32 intStartEnd[ GR_FOG_TABLE_SIZE + 1 ];
extern FxU32 intEndMinusStart[ GR_FOG_TABLE_SIZE ];
extern float tableIndexToW[ GR_FOG_TABLE_SIZE ];

void OGLTables_InitCombine();
void OGLTables_InitTexture();

#endif
