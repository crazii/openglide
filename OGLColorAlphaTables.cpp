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
//*              modified by crazii to support packed color
//**************************************************************

#include "OpenGlide.h"
#include "GLRender.h"
#include "OGLTables.h"

bool alphaCombineIterated[14][17][3][3];
bool colorCombineIterated[14][17][3][3];

void OGLTables_InitCombine()
{
    for(int fa = 0; fa < 14; ++fa)
    {
        for(int fn = 0; fn < 17; ++fn)
        {
            for(int l = 0; l < 3; ++l)
            {
                for(int o = 0; o < 3; ++o)
                {
                    if(l == GR_COMBINE_LOCAL_ITERATED)
                    {
                        if(fn == GR_COMBINE_FUNCTION_LOCAL || fn == GR_COMBINE_FUNCTION_LOCAL_ALPHA)
                            alphaCombineIterated[fa][fn][l][o] = true;
                        else if((fn == GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 
                            || fn == GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA
                            || fn == GR_COMBINE_FUNCTION_BLEND
                            || fn == GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA
                            || fn == GR_COMBINE_FUNCTION_BLEND_LOCAL
                            || fn == GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA
                            ) 
                            && fa == GR_COMBINE_FACTOR_ZERO)
                            alphaCombineIterated[fa][fn][l][o] = true;
                        
                        else if( (fa == GR_COMBINE_FACTOR_LOCAL || fa == GR_COMBINE_FACTOR_LOCAL_ALPHA) && fn == GR_COMBINE_FUNCTION_SCALE_OTHER && o == GR_COMBINE_OTHER_TEXTURE )
                            alphaCombineIterated[fa][fn][l][o] = true;


                        if(fn == GR_COMBINE_FUNCTION_LOCAL)
                            colorCombineIterated[fa][fn][l][o] = true;
                        else if((fn == GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 
                            || fn == GR_COMBINE_FUNCTION_BLEND
                            || fn == GR_COMBINE_FUNCTION_BLEND_LOCAL
                            ) 
                            && fa == GR_COMBINE_FACTOR_ZERO)
                            colorCombineIterated[fa][fn][l][o] = true;
                        
                        else if( fa == GR_COMBINE_FACTOR_LOCAL && fn == GR_COMBINE_FUNCTION_SCALE_OTHER && o == GR_COMBINE_OTHER_TEXTURE )
                            colorCombineIterated[fa][fn][l][o] = true;
                    }
                    if( o == GR_COMBINE_OTHER_ITERATED)
                    {
                        if(fa == GR_COMBINE_FACTOR_ONE)
                        {
                            if(fn == GR_COMBINE_FUNCTION_SCALE_OTHER)
                                alphaCombineIterated[fa][fn][l][o] = true;
                            else if(fn == GR_COMBINE_FUNCTION_BLEND)
                                alphaCombineIterated[fa][fn][l][o] = true;
                            else if(fn == GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA)
                                alphaCombineIterated[fa][fn][l][o] = true;
                        }
                        else if( fn == GR_COMBINE_FUNCTION_SCALE_OTHER && fa == GR_COMBINE_FACTOR_TEXTURE_ALPHA)
                            alphaCombineIterated[fa][fn][l][o] = true;

                        
                        if(fa == GR_COMBINE_FACTOR_ONE)
                        {
                            if(fn == GR_COMBINE_FUNCTION_SCALE_OTHER)
                                colorCombineIterated[fa][fn][l][o] = true;
                            else if(fn == GR_COMBINE_FUNCTION_BLEND)
                                colorCombineIterated[fa][fn][l][o] = true;
                        }
                    }

                }
            }
        }
    }
}

namespace CombineFloat
{
    ALPHAFACTORFUNCPROC AlphaFactorFunc;
    COLORFACTORFUNCPROC ColorFactorFunc;
    COLORFUNCTIONPROC   ColorFunctionFunc;

    typedef float color_t;
    #include "OGLColorAlphaTables.h"
}

namespace CombinePacked
{
    ALPHAFACTORFUNCPROC AlphaFactorFunc;
    COLORFACTORFUNCPROC ColorFactorFunc;
    COLORFUNCTIONPROC   ColorFunctionFunc;

#define INTVERTEXCOLOR GL_UNSIGNED_BYTE
    typedef GLubyte color_t;
    #include "OGLColorAlphaTables.h"
}
