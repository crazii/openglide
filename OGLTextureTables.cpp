//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*               Linear Frame Buffer Functions
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//*              Napalm adaption by crazii
//**************************************************************

#include "OGLTables.h"


OGLAspect texAspects[ 7 ] =
{
    { D8OVER256, D1OVER256 }, // GR_ASPECT_8x1
    { D4OVER256, D1OVER256 }, // GR_ASPECT_4x1
    { D2OVER256, D1OVER256 }, // GR_ASPECT_2x1
    { D1OVER256, D1OVER256 }, // GR_ASPECT_1x1
    { D1OVER256, D2OVER256 }, // GR_ASPECT_1x2
    { D1OVER256, D4OVER256 }, // GR_ASPECT_1x4
    { D1OVER256, D8OVER256 }  // GR_ASPECT_1x8
};

OGLTexInfo texInfo[ 7 ][ 12 ] =
{
    { // GR_ASPECT_8x1
        { 2048, 256, 524288,1.0f/2048,  1.0f/256, },{ 1024, 128,131072, 1.0f/1024,  1.0f/128,}, { 512,  64, 32768,  1.0f/512,   1.0f/64,},
        { 256,  32,  8192,  1.0f/256,   1.0f/32, }, { 128,  16, 2048,   1.0f/128,   1.0f/16, }, { 64,   8,  512,    1.0f/64,    1.0f/8, },
        {  32,   4,   128,  1.0f/32,    1.0f/4, },  {  16,   2, 32,     1.0f/16,    1.0f/2, },  {  8,   1,  8,      1.0f/8,     1, },
        {   4,   1,     4,  1.0f/4,     1, },       {   2,   1, 2,      1.0f/2,     1, },       {  1,   1,  1,      1.0,        1, }
    },
    { // GR_ASPECT_4x1
        { 2048, 512,1048576,1.0f/2048,  1.0f/512,}, { 1024, 256,262144, 1.0f/1024,  1.0f/256,}, { 512,  128,65536,  1.0f/512,   1.0f/128,},
        { 256,  64, 16384,  1.0f/256,   1.0f/64, }, { 128,  32, 4096,   1.0f/128,   1.0f/32, }, { 64,   16, 1024,   1.0f/64,    1.0f/16, },
        {  32,   8,   256,  1.0f/32,    1.0f/8, },  {  16,   4, 64,     1.0f/16,    1.0f/4, },  {  8,   2,  16,     1.0f/8,     1.0f/2, },
        {   4,   1,     4,  1.0f/4,     1, },       {   2,   1, 2,      1.0f/2,     1, },       {  1,   1,  1,      1,          1,  }
    },
    { // GR_ASPECT_2x1
        { 2048, 1024,   2097152,1.0f/2048,  1.0f/1024,},{ 1024, 512,524288, 1.0f/1024,  1.0f/512,}, { 512,  256,131072, 1.0f/512,   1.0f/256,},
        { 256,  128,    32768,  1.0f/256,   1.0f/128, },{ 128,  64, 8192,   1.0f/128,   1.0f/64, }, { 64,   32, 2048,   1.0f/64,    1.0f/32, },
        {  32,  16,     512,    1.0f/32,    1.0f/16, }, {  16,  8,  128,    1.0f/16,    1.0f/8, },  { 8,    4,  32,     1.0f/8,     1.0f/4, },
        {   4,  2,      8,      1.0f/4,     1.0f/2, },  {   2,  1,  2,      1.0f/2,     1, },       { 1,    1,  1,      1,          1,  }
    },
    { // GR_ASPECT_1x1
        { 2048, 2048,   4194304,1.0f/2048,  1.0f/2048,},{ 1024, 1024,1048576, 1.0f/1024, 1.0f/1024,},   { 512,  512,262144, 1.0f/512,   1.0f/512, },
        { 256,  256,    65536,  1.0f/256,   1.0f/256, },{ 128, 128, 16384, 1.0f/128, 1.0f/128, },       { 64,   64, 4096,   1.0f/64,    1.0f/64, },
        {  32,  32,     1024,   1.0f/32,    1.0f/32, }, {  16,  16,   256, 1.0f/16,  1.0f/16, },        {  8,   8,  64,     1.0f/8,     1.0f/8, },
        {   4,   4,     16,     1.0f/4,     1.0f/4, },  {   2,   2,     4, 1.0f/2,   1.0f/2, },         {  1,   1,  1,      1,          1, }
    },
    { // GR_ASPECT_1x2
        { 1024, 2048,   2097152,1.0f/1024,  1.0f/2048,},{ 512,  1024,   524288, 1.0f/512,   1.0f/1024,},{ 256,  512,131072, 1.0f/256,   1.0f/512,},
        { 128,  256,    32768,  1.0f/128,   1.0f/256, },{  64,  128,    8192,   1.0f/64,    1.0f/128, },{ 32,   64, 2048,   1.0f/32,    1.0f/64, },
        {  16,  32,     512,    1.0f/16,    1.0f/32, }, {   8,  16,     128,    1.0f/8,     1.0f/16, }, {  4,   8,  32,     1.0f/4,     1.0f/8, },
        {   2,  4,      8,      1.0f/2,     1.0f/4, },  {   1,  2,      2,      1,          1.0f/2, },  {  1,   1,  1,      1,          1, }
    },
    { // GR_ASPECT_1x4
        { 512, 2048,    1048576,1.0f/512,   1.0f/2048,},{ 256,  1024,   262144, 1.0f/256,   1.0f/1024,},{ 128,  512,65536,  1.0f/128,   1.0f/512,},
        {  64, 256,     16384,  1.0f/64,    1.0f/256, },{  32,  128,    4096,   1.0f/32,    1.0f/128, },{ 16,   64, 1024,   1.0f/16,    1.0f/64, },
        {   8,  32,     256,    1.0f/8,     1.0f/32, }, {   4,  16,     64,     1.0f/4,     1.0f/16, }, {  2,   8,  16,     1.0f/2,     1.0f/8, },
        {   1,   4,     4,      1,          1.0f/4, },  {   1,  2,      2,      1,          1.0f/2, },  {  1,   1,  1,      1,          1, }
    },
    { // GR_ASPECT_1x8
        { 256, 2048,    524288, 1.0f/256,   1.0f/2048,},{ 128,  1024,   131072, 1.0f/128,   1.0f/1024,},{ 64,   512,32768,  1.0f/64,    1.0f/512,},
        {  32, 256,     8192,   1.0f/32,    1.0f/256, },{  16,  128,    2048,   1.0f/16,    1.0f/128, },{  8,   64, 512,    1.0f/8,     1.0f/64, },
        {   4,  32,     128,    1.0f/4,     1.0f/32, }, {   2,  16,     32,     1.0f/2,     1.0f/16, }, {  1,   8,  8,      1,          1.0f/8, },
        {   1,   4,     4,      1,          1.0f/4, },  {   1,  2,      2,      1,          1.0f/2, },  {  1,   1,  1,      1,          1, }
    }
};

FxU32 FmtBPP[0x1C] = 
{
    24, //GR_TEXTFMT_RGB_888 (0xFF). 0xFF will be converted to -1 ((GrTextureFormat_t)(char)) at runtime
    8,  8,  8,  8,  8,  8,  8,  8,//GR_TEXFMT_8BIT
    16, 16, 16, 16, 16, 16, 16, 16, //GR_TEXFMT_16BIT
    0, //gap
    4, //GR_TEXFMT_ARGB_CMP_FXT1
    32, //GR_TEXFMT_ARGB_8888
    8, //GR_TEXFMT_YUYV_422
    8, //GR_TEXFMT_UYVY_422
    12, //GR_TEXFMT_AYUV_444
    4, //GR_TEXFMT_ARGB_CMP_DXT1
    8, //GR_TEXFMT_ARGB_CMP_DXT2
    8, //GR_TEXFMT_ARGB_CMP_DXT3
    4, //GR_TEXFMT_ARGB_CMP_DXT4
    8, //GR_TEXFMT_ARGB_CMP_DXT5
};

//format, aspect, lod
FxU32 nSquareLod[ 0x1C ][ 7 ][ 12 ];

// Necessary memory for textures
// Big table to minimize calculation
 // Tex type, aspect, largelod, smalllod
FxU32 nSquareTexLod[ 0x1C ][ 7 ][ 12 ][ 12 ];


void OGLTables_InitTexture()
{
    for(int f = 0; f < 0x1C; ++f) //fmt
    {
        for(int a = 0; a < 7; ++a) //aspect
        {
            {for(int l = 0; l < 12; ++l) //lod
            {
#ifndef GLIDE3
                nSquareLod[f][a][l] = max(1, (FmtBPP[f]*texInfo[a][l].numPixels) >> 3);
#else
                int w = texInfo[a][l].width;
                int h = texInfo[a][l].height;
                if(f == GR_TEXFMT_ARGB_CMP_FXT1+1)
                {
                    w = max(8, w);
                    h = max(4, h);
                }
                if(f >= GR_TEXFMT_ARGB_CMP_DXT1+1 && f <= GR_TEXFMT_ARGB_CMP_DXT5+1)
                {
                    w = max(4, w);
                    h = max(4, h);
                }
                nSquareLod[f][a][l] = max(1, (FmtBPP[f]*w*h) >> 3);
#endif
            }}

            for(int l = 0; l < 12; ++l) //lod
            {
                for(int s = l; s < 12; ++s)
                {
                    nSquareTexLod[f][a][l][s] = 0;
                    for(int i = s; i >= l; --i)
                    {
                        nSquareTexLod[f][a][l][s] += nSquareLod[f][a][i];
                    }
                    nSquareTexLod[f][a][l][s] = ALIGN(nSquareTexLod[f][a][l][s], OG_TEXALIGNMENT);
                }
            }
        }
    }
}
