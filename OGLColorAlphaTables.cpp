
#include "OpenGlide.h"
#include "GLRender.h"
#include "OGLTables.h"

void OGLTables_Init()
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

// Prototypes for the color combining
#if OG_INTVERTEXCOLOR
GLicolor AlphaFactorZero( GLicolor LocalAlpha, GLicolor OtherAlpha );
GLicolor AlphaFactorLocal( GLicolor LocalAlpha, GLicolor OtherAlpha );
GLicolor AlphaFactorOther( GLicolor LocalAlpha, GLicolor OtherAlpha );
GLicolor AlphaFactorOneMinusLocal( GLicolor LocalAlpha, GLicolor OtherAlpha );
GLicolor AlphaFactorOneMinusOther( GLicolor LocalAlpha, GLicolor OtherAlpha );
GLicolor AlphaFactorOne( GLicolor LocalAlpha, GLicolor OtherAlpha );
#else
float AlphaFactorZero( float LocalAlpha, float OtherAlpha );
float AlphaFactorLocal( float LocalAlpha, float OtherAlpha );
float AlphaFactorOther( float LocalAlpha, float OtherAlpha );
float AlphaFactorOneMinusLocal( float LocalAlpha, float OtherAlpha );
float AlphaFactorOneMinusOther( float LocalAlpha, float OtherAlpha );
float AlphaFactorOne( float LocalAlpha, float OtherAlpha );
#endif

void FASTCALL ColorFactor3Zero( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha );
void FASTCALL ColorFactor3Local( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha );
void FASTCALL ColorFactor3LocalAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha );
void FASTCALL ColorFactor3OneMinusLocal( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha );
void FASTCALL ColorFactor3OneMinusLocalAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha );
void FASTCALL ColorFactor3OtherAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha );
void FASTCALL ColorFactor3OneMinusOtherAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha );
void FASTCALL ColorFactor3One( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha );

void ColorFunctionZero( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );
void ColorFunctionLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );
void ColorFunctionLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );
void ColorFunctionScaleOther( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );
void ColorFunctionScaleOtherAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );
void ColorFunctionScaleOtherAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );
void ColorFunctionScaleOtherMinusLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );
void ColorFunctionScaleOtherMinusLocalAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );
void ColorFunctionScaleOtherMinusLocalAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );
void ColorFunctionMinusLocalAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );
void ColorFunctionMinusLocalAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other );



OGLColorTable colorCombineTable[ 14 ][ 17 ] =
{
    { // GR_COMBINE_FACTOR_ZERO          0x0
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3Zero, ColorFunctionLocal },                               // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3Zero, ColorFunctionLocalAlpha },                          // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false, false, false, false, ColorFactor3Zero, ColorFunctionScaleOther },                          // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true, false, false, false, ColorFactor3Zero, ColorFunctionScaleOtherAddLocal },                  // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false, false,  true, false, ColorFactor3Zero, ColorFunctionScaleOtherAddLocalAlpha },             // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        { false, false, false, false, ColorFactor3Zero, ColorFunctionScaleOtherMinusLocal },                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true, false, false, false, ColorFactor3Zero, ColorFunctionScaleOtherMinusLocalAddLocal },        // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        { false, false,  true, false, ColorFactor3Zero, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactor3Zero, ColorFunctionMinusLocalAddLocal },                  // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xa
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xb
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xc
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xd
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xe
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xf
        { false, false,  true, false, ColorFactor3Zero, ColorFunctionMinusLocalAddLocalAlpha }              // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_LOCAL         0x1
        { false, false, false, false, ColorFactor3Local, ColorFunctionZero },                               // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3Local, ColorFunctionLocal },                              // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3Local, ColorFunctionLocalAlpha },                         // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        {  true,  true, false, false, ColorFactor3Local, ColorFunctionScaleOther },                         // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactor3Local, ColorFunctionScaleOtherAddLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true,  true, false, ColorFactor3Local, ColorFunctionScaleOtherAddLocalAlpha },            // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactor3Local, ColorFunctionScaleOtherMinusLocal },               // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactor3Local, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactor3Local, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactor3Local, ColorFunctionMinusLocalAddLocal },                 // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3Local, ColorFunctionZero },                               // 0xa
        { false, false, false, false, ColorFactor3Local, ColorFunctionZero },                               // 0xb
        { false, false, false, false, ColorFactor3Local, ColorFunctionZero },                               // 0xc
        { false, false, false, false, ColorFactor3Local, ColorFunctionZero },                               // 0xd
        { false, false, false, false, ColorFactor3Local, ColorFunctionZero },                               // 0xe
        { false, false, false, false, ColorFactor3Local, ColorFunctionZero },                               // 0xf
        {  true, false,  true, false, ColorFactor3Local, ColorFunctionMinusLocalAddLocalAlpha }             // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_OTHER_ALPHA   0x2
        { false, false, false, false, ColorFactor3OtherAlpha, ColorFunctionZero },                          // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3OtherAlpha, ColorFunctionLocal },                         // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3OtherAlpha, ColorFunctionLocalAlpha },                    // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false,  true, ColorFactor3OtherAlpha, ColorFunctionScaleOther },                    // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false,  true, ColorFactor3OtherAlpha, ColorFunctionScaleOtherAddLocal },            // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true,  true, ColorFactor3OtherAlpha, ColorFunctionScaleOtherAddLocalAlpha },       // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false,  true, ColorFactor3OtherAlpha, ColorFunctionScaleOtherMinusLocal },          // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false,  true, ColorFactor3OtherAlpha, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true,  true, ColorFactor3OtherAlpha, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false,  true, ColorFactor3OtherAlpha, ColorFunctionMinusLocalAddLocal },            // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3OtherAlpha, ColorFunctionZero },                          // 0xa
        { false, false, false, false, ColorFactor3OtherAlpha, ColorFunctionZero },                          // 0xb
        { false, false, false, false, ColorFactor3OtherAlpha, ColorFunctionZero },                          // 0xc
        { false, false, false, false, ColorFactor3OtherAlpha, ColorFunctionZero },                          // 0xd
        { false, false, false, false, ColorFactor3OtherAlpha, ColorFunctionZero },                          // 0xe
        { false, false, false, false, ColorFactor3OtherAlpha, ColorFunctionZero },                          // 0xf
        {  true, false,  true,  true, ColorFactor3OtherAlpha, ColorFunctionMinusLocalAddLocalAlpha }        // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_LOCAL_ALPHA   0x3
        { false, false, false, false, ColorFactor3LocalAlpha, ColorFunctionZero },                          // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3LocalAlpha, ColorFunctionLocal },                         // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3LocalAlpha, ColorFunctionLocalAlpha },                    // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true,  true, false, ColorFactor3LocalAlpha, ColorFunctionScaleOther },                    // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true,  true, false, ColorFactor3LocalAlpha, ColorFunctionScaleOtherAddLocal },            // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactor3LocalAlpha, ColorFunctionScaleOtherAddLocalAlpha },       // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true,  true, false, ColorFactor3LocalAlpha, ColorFunctionScaleOtherMinusLocal },          // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true,  true, false, ColorFactor3LocalAlpha, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactor3LocalAlpha, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false,  true, false, ColorFactor3LocalAlpha, ColorFunctionMinusLocalAddLocal },            // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3LocalAlpha, ColorFunctionZero },                          // 0xa
        { false, false, false, false, ColorFactor3LocalAlpha, ColorFunctionZero },                          // 0xb
        { false, false, false, false, ColorFactor3LocalAlpha, ColorFunctionZero },                          // 0xc
        { false, false, false, false, ColorFactor3LocalAlpha, ColorFunctionZero },                          // 0xd
        { false, false, false, false, ColorFactor3LocalAlpha, ColorFunctionZero },                          // 0xe
        { false, false, false, false, ColorFactor3LocalAlpha, ColorFunctionZero },                          // 0xf
        {  true, false,  true, false, ColorFactor3LocalAlpha, ColorFunctionMinusLocalAddLocalAlpha }        // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_TEXTURE_ALPHA 0x4
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3One, ColorFunctionLocal },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3One, ColorFunctionLocalAlpha },                           // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false, false, ColorFactor3One, ColorFunctionScaleOther },                           // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactor3One, ColorFunctionScaleOtherAddLocalAlpha },              // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactor3One, ColorFunctionMinusLocalAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xa
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xb
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xc
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xd
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xe
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xf
        {  true, false,  true, false, ColorFactor3One, ColorFunctionMinusLocalAddLocalAlpha }               // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_TEXTURE_RGB   0x5
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3One, ColorFunctionLocal },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3One, ColorFunctionLocalAlpha },                           // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false, false, ColorFactor3One, ColorFunctionScaleOther },                           // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactor3One, ColorFunctionScaleOtherAddLocalAlpha },              // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactor3One, ColorFunctionMinusLocalAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xa
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xb
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xc
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xd
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xe
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xf
        {  true, false,  true, false, ColorFactor3One, ColorFunctionMinusLocalAddLocalAlpha }               // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // 6
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_ZERO        0x0
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xa
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xb
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xc
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xd
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xe
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xf
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero }                                 // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // 7
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_ZERO        0x0
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xa
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xb
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xc
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xd
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xe
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero },                                // 0xf
        { false, false, false, false, ColorFactor3Zero, ColorFunctionZero }                                 // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE           0x8
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3One, ColorFunctionLocal },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3One, ColorFunctionLocalAlpha },                           // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false, false, ColorFactor3One, ColorFunctionScaleOther },                           // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactor3One, ColorFunctionScaleOtherAddLocalAlpha },              // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactor3One, ColorFunctionMinusLocalAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xa
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xb
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xc
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xd
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xe
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xf
        {  true, false,  true, false, ColorFactor3One, ColorFunctionMinusLocalAddLocalAlpha }               // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_LOCAL 0x9
        { false, false, false, false, ColorFactor3OneMinusLocal, ColorFunctionZero },                       // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3OneMinusLocal, ColorFunctionLocal },                      // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3OneMinusLocal, ColorFunctionLocalAlpha },                 // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        {  true,  true, false, false, ColorFactor3OneMinusLocal, ColorFunctionScaleOther },                 // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactor3OneMinusLocal, ColorFunctionScaleOtherAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true,  true, false, ColorFactor3OneMinusLocal, ColorFunctionScaleOtherAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactor3OneMinusLocal, ColorFunctionScaleOtherMinusLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactor3OneMinusLocal, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactor3OneMinusLocal, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactor3OneMinusLocal, ColorFunctionMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3OneMinusLocal, ColorFunctionZero },                       // 0xa
        { false, false, false, false, ColorFactor3OneMinusLocal, ColorFunctionZero },                       // 0xb
        { false, false, false, false, ColorFactor3OneMinusLocal, ColorFunctionZero },                       // 0xc
        { false, false, false, false, ColorFactor3OneMinusLocal, ColorFunctionZero },                       // 0xd
        { false, false, false, false, ColorFactor3OneMinusLocal, ColorFunctionZero },                       // 0xe
        { false, false, false, false, ColorFactor3OneMinusLocal, ColorFunctionZero },                       // 0xf
        {  true, false,  true, false, ColorFactor3OneMinusLocal, ColorFunctionMinusLocalAddLocalAlpha }     // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_OTHER_ALPHA 0xa
        { false, false, false, false, ColorFactor3OneMinusOtherAlpha, ColorFunctionZero },                  // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3OneMinusOtherAlpha, ColorFunctionLocal },                 // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3OneMinusOtherAlpha, ColorFunctionLocalAlpha },            // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false,  true, ColorFactor3OneMinusOtherAlpha, ColorFunctionScaleOther },            // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false,  true, ColorFactor3OneMinusOtherAlpha, ColorFunctionScaleOtherAddLocal },    // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true,  true, ColorFactor3OneMinusOtherAlpha, ColorFunctionScaleOtherAddLocalAlpha },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false,  true, ColorFactor3OneMinusOtherAlpha, ColorFunctionScaleOtherMinusLocal },      // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false,  true, ColorFactor3OneMinusOtherAlpha, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true,  true, ColorFactor3OneMinusOtherAlpha, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false,  true, ColorFactor3OneMinusOtherAlpha, ColorFunctionMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3OneMinusOtherAlpha, ColorFunctionZero },                  // 0xa
        { false, false, false, false, ColorFactor3OneMinusOtherAlpha, ColorFunctionZero },                  // 0xb
        { false, false, false, false, ColorFactor3OneMinusOtherAlpha, ColorFunctionZero },                  // 0xc
        { false, false, false, false, ColorFactor3OneMinusOtherAlpha, ColorFunctionZero },                  // 0xd
        { false, false, false, false, ColorFactor3OneMinusOtherAlpha, ColorFunctionZero },                  // 0xe
        { false, false, false, false, ColorFactor3OneMinusOtherAlpha, ColorFunctionZero },                  // 0xf
        {  true, false,  true,  true, ColorFactor3OneMinusOtherAlpha, ColorFunctionMinusLocalAddLocalAlpha }     // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_LOCAL_ALPHA 0xb
        { false, false, false, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionZero },                  // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionLocal },                 // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionLocalAlpha },            // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true,  true, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionScaleOther },            // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true,  true, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionScaleOtherAddLocal },    // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionScaleOtherAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true,  true, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionScaleOtherMinusLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true,  true, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false,  true, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionZero },                  // 0xa
        { false, false, false, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionZero },                  // 0xb
        { false, false, false, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionZero },                  // 0xc
        { false, false, false, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionZero },                  // 0xd
        { false, false, false, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionZero },                  // 0xe
        { false, false, false, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionZero },                  // 0xf
        {  true, false,  true, false, ColorFactor3OneMinusLocalAlpha, ColorFunctionMinusLocalAddLocalAlpha }     // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_TEXTURE_ALPHA 0xc
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3One, ColorFunctionLocal },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3One, ColorFunctionLocalAlpha },                           // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false, false, ColorFactor3One, ColorFunctionScaleOther },                           // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactor3One, ColorFunctionScaleOtherAddLocalAlpha },              // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactor3One, ColorFunctionMinusLocalAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xa
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xb
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xc
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xd
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xe
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xf
        {  true, false,  true, false, ColorFactor3One, ColorFunctionMinusLocalAddLocalAlpha }               // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_LOD_FRACTION 0xd
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactor3One, ColorFunctionLocal },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactor3One, ColorFunctionLocalAlpha },                           // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false, false, ColorFactor3One, ColorFunctionScaleOther },                           // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactor3One, ColorFunctionScaleOtherAddLocalAlpha },              // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactor3One, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactor3One, ColorFunctionMinusLocalAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xa
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xb
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xc
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xd
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xe
        { false, false, false, false, ColorFactor3One, ColorFunctionZero },                                 // 0xf
        {  true, false,  true, false, ColorFactor3One, ColorFunctionMinusLocalAddLocalAlpha }               // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    }
};

OGLAlphaTable alphaCombineTable[ 14 ][ 17 ] =
{
    { // GR_COMBINE_FACTOR_ZERO          0x0
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorZero },  // 0xa
        { false, false, AlphaFactorZero },  // 0xb
        { false, false, AlphaFactorZero },  // 0xc
        { false, false, AlphaFactorZero },  // 0xd
        { false, false, AlphaFactorZero },  // 0xe
        { false, false, AlphaFactorZero },  // 0xf
        {  true, false, AlphaFactorZero }   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_LOCAL         0x1
        { false, false, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorLocal }, // 0xa
        { false, false, AlphaFactorLocal }, // 0xb
        { false, false, AlphaFactorLocal }, // 0xc
        { false, false, AlphaFactorLocal }, // 0xd
        { false, false, AlphaFactorLocal }, // 0xe
        { false, false, AlphaFactorLocal }, // 0xf
        {  true, false, AlphaFactorLocal }  // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_OTHER_ALPHA   0x2
        { false, false, AlphaFactorOther }, // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorOther }, // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorOther }, // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, AlphaFactorOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, AlphaFactorOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true, AlphaFactorOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, AlphaFactorOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, AlphaFactorOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true, AlphaFactorOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true,  true, AlphaFactorOther }, // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorOther }, // 0xa
        { false, false, AlphaFactorOther }, // 0xb
        { false, false, AlphaFactorOther }, // 0xc
        { false, false, AlphaFactorOther }, // 0xd
        { false, false, AlphaFactorOther }, // 0xe
        { false, false, AlphaFactorOther }, // 0xf
        {  true,  true, AlphaFactorOther }  // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_LOCAL_ALPHA   0x3
        { false, false, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, AlphaFactorLocal }, // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorLocal }, // 0xa
        { false, false, AlphaFactorLocal }, // 0xb
        { false, false, AlphaFactorLocal }, // 0xc
        { false, false, AlphaFactorLocal }, // 0xd
        { false, false, AlphaFactorLocal }, // 0xe
        { false, false, AlphaFactorLocal }, // 0xf
        {  true, false, AlphaFactorLocal }  // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_TEXTURE_ALPHA 0x4
        { false, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorOne },   // 0xa
        { false, false, AlphaFactorOne },   // 0xb
        { false, false, AlphaFactorOne },   // 0xc
        { false, false, AlphaFactorOne },   // 0xd
        { false, false, AlphaFactorOne },   // 0xe
        { false, false, AlphaFactorOne },   // 0xf
        {  true, false, AlphaFactorOne }    // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_TEXTURE_RGB   0x5
        { false, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorOne },   // 0xa
        { false, false, AlphaFactorOne },   // 0xb
        { false, false, AlphaFactorOne },   // 0xc
        { false, false, AlphaFactorOne },   // 0xd
        { false, false, AlphaFactorOne },   // 0xe
        { false, false, AlphaFactorOne },   // 0xf
        {  true, false, AlphaFactorOne }    // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // 6
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_ZERO        0x0
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorZero },  // 0xa
        { false, false, AlphaFactorZero },  // 0xb
        { false, false, AlphaFactorZero },  // 0xc
        { false, false, AlphaFactorZero },  // 0xd
        { false, false, AlphaFactorZero },  // 0xe
        { false, false, AlphaFactorZero },  // 0xf
        { false, false, AlphaFactorZero }   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // 7
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_ZERO        0x0
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        { false, false, AlphaFactorZero },  // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorZero },  // 0xa
        { false, false, AlphaFactorZero },  // 0xb
        { false, false, AlphaFactorZero },  // 0xc
        { false, false, AlphaFactorZero },  // 0xd
        { false, false, AlphaFactorZero },  // 0xe
        { false, false, AlphaFactorZero },  // 0xf
        { false, false, AlphaFactorZero }   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE           0x8
        { false, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorOne },   // 0xa
        { false, false, AlphaFactorOne },   // 0xb
        { false, false, AlphaFactorOne },   // 0xc
        { false, false, AlphaFactorOne },   // 0xd
        { false, false, AlphaFactorOne },   // 0xe
        { false, false, AlphaFactorOne },   // 0xf
        {  true, false, AlphaFactorOne }    // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_LOCAL 0x9
        { false, false, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorOneMinusLocal }, // 0xa
        { false, false, AlphaFactorOneMinusLocal }, // 0xb
        { false, false, AlphaFactorOneMinusLocal }, // 0xc
        { false, false, AlphaFactorOneMinusLocal }, // 0xd
        { false, false, AlphaFactorOneMinusLocal }, // 0xe
        { false, false, AlphaFactorOneMinusLocal }, // 0xf
        {  true, false, AlphaFactorOneMinusLocal }  // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_OTHER_ALPHA 0xa
        { false, false, AlphaFactorOneMinusOther }, // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorOneMinusOther }, // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorOneMinusOther }, // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, AlphaFactorOneMinusOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, AlphaFactorOneMinusOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true, AlphaFactorOneMinusOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, AlphaFactorOneMinusOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, AlphaFactorOneMinusOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true, AlphaFactorOneMinusOther }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true,  true, AlphaFactorOneMinusOther }, // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorOneMinusOther }, // 0xa
        { false, false, AlphaFactorOneMinusOther }, // 0xb
        { false, false, AlphaFactorOneMinusOther }, // 0xc
        { false, false, AlphaFactorOneMinusOther }, // 0xd
        { false, false, AlphaFactorOneMinusOther }, // 0xe
        { false, false, AlphaFactorOneMinusOther }, // 0xf
        {  true,  true, AlphaFactorOneMinusOther }  // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_LOCAL_ALPHA 0xb
        { false, false, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, AlphaFactorOneMinusLocal }, // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorOneMinusLocal }, // 0xa
        { false, false, AlphaFactorOneMinusLocal }, // 0xb
        { false, false, AlphaFactorOneMinusLocal }, // 0xc
        { false, false, AlphaFactorOneMinusLocal }, // 0xd
        { false, false, AlphaFactorOneMinusLocal }, // 0xe
        { false, false, AlphaFactorOneMinusLocal }, // 0xf
        {  true, false, AlphaFactorOneMinusLocal }  // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_TEXTURE_ALPHA 0xc
        { false, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorOne },   // 0xa
        { false, false, AlphaFactorOne },   // 0xb
        { false, false, AlphaFactorOne },   // 0xc
        { false, false, AlphaFactorOne },   // 0xd
        { false, false, AlphaFactorOne },   // 0xe
        { false, false, AlphaFactorOne },   // 0xf
        {  true, false, AlphaFactorOne }    // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_LOD_FRACTION 0xd
        { false, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_LOCAL       0x1
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, AlphaFactorOne },   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, AlphaFactorOne },   // 0xa
        { false, false, AlphaFactorOne },   // 0xb
        { false, false, AlphaFactorOne },   // 0xc
        { false, false, AlphaFactorOne },   // 0xd
        { false, false, AlphaFactorOne },   // 0xe
        { false, false, AlphaFactorOne },   // 0xf
        {  true, false, AlphaFactorOne }    // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    }
};


bool alphaCombineIterated[14][17][3][3];
bool colorCombineIterated[14][17][3][3];

// Alpha Factor functions
#if !OG_INTVERTEXCOLOR

float AlphaFactorZero( float LocalAlpha, float OtherAlpha )
{
    return 0.0f;
}

float AlphaFactorLocal( float LocalAlpha, float OtherAlpha )
{
    return LocalAlpha;
}

float AlphaFactorOther( float LocalAlpha, float OtherAlpha )
{
    return OtherAlpha;
}

float AlphaFactorOneMinusLocal( float LocalAlpha, float OtherAlpha )
{
    return 1.0f - LocalAlpha;
}

float AlphaFactorOneMinusOther( float LocalAlpha, float OtherAlpha )
{
    return 1.0f - OtherAlpha;
}

float AlphaFactorOne( float LocalAlpha, float OtherAlpha )
{
    return 1.0f;
}

// Color Factor functions

void FASTCALL ColorFactor3Zero( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = 0.0f;
    Result->br = Result->bg = Result->bb = 0.0f;
    Result->cr = Result->cg = Result->cb = 0.0f;
}

void FASTCALL ColorFactor3Local( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = ColorComponent->ar;
    Result->ag = ColorComponent->ag;
    Result->ab = ColorComponent->ab;
    Result->br = ColorComponent->br;
    Result->bg = ColorComponent->bg;
    Result->bb = ColorComponent->bb;
    Result->cr = ColorComponent->cr;
    Result->cg = ColorComponent->cg;
    Result->cb = ColorComponent->cb;
}

void FASTCALL ColorFactor3OtherAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = OtherAlpha->aa;
    Result->br = Result->bg = Result->bb = OtherAlpha->ba;
    Result->cr = Result->cg = Result->cb = OtherAlpha->ca;
}

void FASTCALL ColorFactor3LocalAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = ColorComponent->aa;
    Result->br = Result->bg = Result->bb = ColorComponent->ba;
    Result->cr = Result->cg = Result->cb = ColorComponent->ca;
}

void FASTCALL ColorFactor3OneMinusLocal( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = 1.0f - ColorComponent->ar;
    Result->ag = 1.0f - ColorComponent->ag;
    Result->ab = 1.0f - ColorComponent->ab;
    Result->br = 1.0f - ColorComponent->br;
    Result->bg = 1.0f - ColorComponent->bg;
    Result->bb = 1.0f - ColorComponent->bb;
    Result->cr = 1.0f - ColorComponent->cr;
    Result->cg = 1.0f - ColorComponent->cg;
    Result->cb = 1.0f - ColorComponent->cb;
}

void FASTCALL ColorFactor3OneMinusOtherAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = 1.0f - OtherAlpha->aa;
    Result->br = Result->bg = Result->bb = 1.0f - OtherAlpha->ba;
    Result->cr = Result->cg = Result->cb = 1.0f - OtherAlpha->ca;
}

void FASTCALL ColorFactor3OneMinusLocalAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = 1.0f - ColorComponent->aa;
    Result->br = Result->bg = Result->bb = 1.0f - ColorComponent->ba;
    Result->cr = Result->cg = Result->cb = 1.0f - ColorComponent->ca;
}

void FASTCALL ColorFactor3One( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = 1.0f;
    Result->br = Result->bg = Result->bb = 1.0f;
    Result->cr = Result->cg = Result->cb = 1.0f;
}

// Color functions

void ColorFunctionZero( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    pC->ar = pC->ag = pC->ab = 0.0f; 
    pC->br = pC->bg = pC->bb = 0.0f; 
    pC->cr = pC->cg = pC->cb = 0.0f; 
}

void ColorFunctionLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    pC->ar = Local->ar;
    pC->ag = Local->ag;
    pC->ab = Local->ab;
    pC->br = Local->br;
    pC->bg = Local->bg;
    pC->bb = Local->bb;
    pC->cr = Local->cr;
    pC->cg = Local->cg;
    pC->cb = Local->cb;
}

void ColorFunctionLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    pC->ar = pC->ag = pC->ab = Local->aa;
    pC->br = pC->bg = pC->bb = Local->ba;
    pC->cr = pC->cg = pC->cb = Local->ca;
}

void ColorFunctionScaleOther( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = CFactor.ar * Other->ar;
    pC->ag = CFactor.ag * Other->ag;
    pC->ab = CFactor.ab * Other->ab;
    pC->br = CFactor.br * Other->br;
    pC->bg = CFactor.bg * Other->bg;
    pC->bb = CFactor.bb * Other->bb;
    pC->cr = CFactor.cr * Other->cr;
    pC->cg = CFactor.cg * Other->cg;
    pC->cb = CFactor.cb * Other->cb;
}

void ColorFunctionScaleOtherAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = CFactor.ar * Other->ar;
    pC->ag = CFactor.ag * Other->ag;
    pC->ab = CFactor.ab * Other->ab;
    pC->br = CFactor.br * Other->br;
    pC->bg = CFactor.bg * Other->bg;
    pC->bb = CFactor.bb * Other->bb;
    pC->cr = CFactor.cr * Other->cr;
    pC->cg = CFactor.cg * Other->cg;
    pC->cb = CFactor.cb * Other->cb;
    pC2->ar = Local->ar;
    pC2->ag = Local->ag;
    pC2->ab = Local->ab;
    pC2->br = Local->br;
    pC2->bg = Local->bg;
    pC2->bb = Local->bb;
    pC2->cr = Local->cr;
    pC2->cg = Local->cg;
    pC2->cb = Local->cb;
}

void ColorFunctionScaleOtherAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = CFactor.ar * Other->ar;
    pC->ag = CFactor.ag * Other->ag;
    pC->ab = CFactor.ab * Other->ab;
    pC->br = CFactor.br * Other->br;
    pC->bg = CFactor.bg * Other->bg;
    pC->bb = CFactor.bb * Other->bb;
    pC->cr = CFactor.cr * Other->cr;
    pC->cg = CFactor.cg * Other->cg;
    pC->cb = CFactor.cb * Other->cb;
    pC2->ar = pC2->ag = pC2->ab = Local->aa;
    pC2->br = pC2->bg = pC2->bb = Local->ba;
    pC2->cr = pC2->cg = pC2->cb = Local->ca;
}

void ColorFunctionScaleOtherMinusLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = CFactor.ar * (Other->ar - Local->ar);
    pC->ag = CFactor.ag * (Other->ag - Local->ag);
    pC->ab = CFactor.ab * (Other->ab - Local->ab);
    pC->br = CFactor.br * (Other->br - Local->br);
    pC->bg = CFactor.bg * (Other->bg - Local->bg);
    pC->bb = CFactor.bb * (Other->bb - Local->bb);
    pC->cr = CFactor.cr * (Other->cr - Local->cr);
    pC->cg = CFactor.cg * (Other->cg - Local->cg);
    pC->cb = CFactor.cb * (Other->cb - Local->cb);
}

void ColorFunctionScaleOtherMinusLocalAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
        ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
        (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
    {
        pC->ar = Local->ar;
        pC->ag = Local->ag;
        pC->ab = Local->ab;
        pC->br = Local->br;
        pC->bg = Local->bg;
        pC->bb = Local->bb;
        pC->cr = Local->cr;
        pC->cg = Local->cg;
        pC->cb = Local->cb;
    }
    else
    {
		TColorStruct CFactor;
        ColorFactor3Func( &CFactor, Local, Other );
        pC->ar = CFactor.ar * (Other->ar - Local->ar);
        pC->ag = CFactor.ag * (Other->ag - Local->ag);
        pC->ab = CFactor.ab * (Other->ab - Local->ab);
        pC->br = CFactor.br * (Other->br - Local->br);
        pC->bg = CFactor.bg * (Other->bg - Local->bg);
        pC->bb = CFactor.bb * (Other->bb - Local->bb);
        pC->cr = CFactor.cr * (Other->cr - Local->cr);
        pC->cg = CFactor.cg * (Other->cg - Local->cg);
        pC->cb = CFactor.cb * (Other->cb - Local->cb);
        pC2->ar = Local->ar;
        pC2->ag = Local->ag;
        pC2->ab = Local->ab;
        pC2->br = Local->br;
        pC2->bg = Local->bg;
        pC2->bb = Local->bb;
        pC2->cr = Local->cr;
        pC2->cg = Local->cg;
        pC2->cb = Local->cb;
    }
}

void ColorFunctionScaleOtherMinusLocalAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
        ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
        (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
    {
        pC->ar = pC->ag = pC->ab = Local->aa;
        pC->br = pC->bg = pC->bb = Local->ba;
        pC->cr = pC->cg = pC->cb = Local->ca;
    }
    else
    {
		TColorStruct CFactor;
        ColorFactor3Func( &CFactor, Local, Other );
        pC->ar = CFactor.ar * (Other->ar - Local->ar);
        pC->ag = CFactor.ag * (Other->ag - Local->ag);
        pC->ab = CFactor.ab * (Other->ab - Local->ab);
        pC->br = CFactor.br * (Other->br - Local->br);
        pC->bg = CFactor.bg * (Other->bg - Local->bg);
        pC->bb = CFactor.bb * (Other->bb - Local->bb);
        pC->cr = CFactor.cr * (Other->cr - Local->cr);
        pC->cg = CFactor.cg * (Other->cg - Local->cg);
        pC->cb = CFactor.cb * (Other->cb - Local->cb);
        pC2->ar = pC2->ag = pC2->ab = Local->aa;
        pC2->br = pC2->bg = pC2->bb = Local->ba;
        pC2->cr = pC2->cg = pC2->cb = Local->ca;
    }
}

void ColorFunctionMinusLocalAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = ( 1.0f - CFactor.ar ) * Local->ar;
    pC->ag = ( 1.0f - CFactor.ag ) * Local->ag;
    pC->ab = ( 1.0f - CFactor.ab ) * Local->ab;
    pC->br = ( 1.0f - CFactor.br ) * Local->br;
    pC->bg = ( 1.0f - CFactor.bg ) * Local->bg;
    pC->bb = ( 1.0f - CFactor.bb ) * Local->bb;
    pC->cr = ( 1.0f - CFactor.cr ) * Local->cr;
    pC->cg = ( 1.0f - CFactor.cg ) * Local->cg;
    pC->cb = ( 1.0f - CFactor.cb ) * Local->cb;
    pC2->ar = Local->ar;
    pC2->ag = Local->ag;
    pC2->ab = Local->ab;
    pC2->br = Local->br;
    pC2->bg = Local->bg;
    pC2->bb = Local->bb;
    pC2->cr = Local->cr;
    pC2->cg = Local->cg;
    pC2->cb = Local->cb;
}

void ColorFunctionMinusLocalAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = CFactor.ar * -Local->ar;
    pC->ag = CFactor.ag * -Local->ag;
    pC->ab = CFactor.ab * -Local->ab;
    pC->br = CFactor.br * -Local->br;
    pC->bg = CFactor.bg * -Local->bg;
    pC->bb = CFactor.bb * -Local->bb;
    pC->cr = CFactor.cr * -Local->cr;
    pC->cg = CFactor.cg * -Local->cg;
    pC->cb = CFactor.cb * -Local->cb;
    pC2->ar = pC2->ag = pC2->ab = Local->aa;
    pC2->br = pC2->bg = pC2->bb = Local->ba;
    pC2->cr = pC2->cg = pC2->cb = Local->ca;
}


void ColorAlphaCombine3(TColorStruct* pC, TColorStruct* pC2, TColorStruct* iterated, float z[3])
{
    TColorStruct Local, Other;

    iterated->ar *= D1OVER255; iterated->ag *= D1OVER255; iterated->ab *= D1OVER255; iterated->aa *= D1OVER255;
    iterated->br *= D1OVER255; iterated->bg *= D1OVER255; iterated->bb *= D1OVER255; iterated->ba *= D1OVER255;
    iterated->cr *= D1OVER255; iterated->cg *= D1OVER255; iterated->cb *= D1OVER255; iterated->ca *= D1OVER255;

    //fast memcpy path
    if(Glide.iteratedRGB)
    {
        memcpy(pC, iterated, sizeof(TColorStruct));
        if(Glide.iteratedA)
        {
            if ( Glide.State.ColorCombineInvert )
            {
                pC->ar = 1.0f - pC->ar;
                pC->ag = 1.0f - pC->ag;
                pC->ab = 1.0f - pC->ab;
                pC->br = 1.0f - pC->br;
                pC->bg = 1.0f - pC->bg;
                pC->bb = 1.0f - pC->bb;
                pC->cr = 1.0f - pC->cr;
                pC->cg = 1.0f - pC->cg;
                pC->cb = 1.0f - pC->cb;
            }

            if ( Glide.State.AlphaInvert )
            {
                pC->aa = 1.0f - pC->aa;
                pC->ba = 1.0f - pC->ba;
                pC->ca = 1.0f - pC->ca;
            }
            return;
        }
    }

    if ( Glide.ALocal )
    {
        switch ( Glide.State.AlphaLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.aa = iterated->aa;
            Local.ba = iterated->ba;
            Local.ca = iterated->ca;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.aa = Local.ba = Local.ca = OpenGL.ConstantColor[ 3 ];
            break;

        case GR_COMBINE_LOCAL_DEPTH:
            Local.aa = z[0];
            Local.ba = z[1];
            Local.ca = z[2];
            break;
        }
    }

    if ( Glide.AOther )
    {
        switch ( Glide.State.AlphaOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.aa = iterated->aa;
            Other.ba = iterated->ba;
            Other.ca = iterated->ca;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.aa = Other.ba = Other.ca = OpenGL.ConstantColor[ 3 ];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            if ( OpenGL.ActiveTMUs )
            {
                Other.aa = Other.ba = Other.ca = 1.0f;
            }
            else
            {
                Other.aa = Other.ba = Other.ca = 0.0f;
            }
            break;
        }
    }

    if ( Glide.CLocal )
    {
        switch ( Glide.State.ColorCombineLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.ar = iterated->ar;
            Local.ag = iterated->ag;
            Local.ab = iterated->ab;
            Local.br = iterated->br;
            Local.bg = iterated->bg;
            Local.bb = iterated->bb;
            Local.cr = iterated->cr;
            Local.cg = iterated->cg;
            Local.cb = iterated->cb;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.ar = Local.br = Local.cr = OpenGL.ConstantColor[ 0 ];
            Local.ag = Local.bg = Local.cg = OpenGL.ConstantColor[ 1 ];
            Local.ab = Local.bb = Local.cb = OpenGL.ConstantColor[ 2 ];
            break;
        }
    }

    if ( Glide.COther )
    {
        switch ( Glide.State.ColorCombineOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.ar = iterated->ar;
            Other.ag = iterated->ag;
            Other.ab = iterated->ab;
            Other.br = iterated->br;
            Other.bg = iterated->bg;
            Other.bb = iterated->bb;
            Other.cr = iterated->cr;
            Other.cg = iterated->cg;
            Other.cb = iterated->cb;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.ar = Other.br = Other.cr = OpenGL.ConstantColor[ 0 ];
            Other.ag = Other.bg = Other.cg = OpenGL.ConstantColor[ 1 ];
            Other.ab = Other.bb = Other.cb = OpenGL.ConstantColor[ 2 ];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            if ( OpenGL.ActiveTMUs )
            {
                Other.ar = Other.ag = Other.ab = 1.0f;
                Other.br = Other.bg = Other.bb = 1.0f;
                Other.cr = Other.cg = Other.cb = 1.0f;
            }
            else
            {
                Other.ar = Other.ag = Other.ab = 0.0f;
                Other.br = Other.bg = Other.bb = 0.0f;
                Other.cr = Other.cg = Other.cb = 0.0f;
            }
            break;
        }
    }

    if(!Glide.iteratedRGB)
        ColorFunctionFunc( pC, pC2, &Local, &Other );

    if(!Glide.iteratedA)
    {
        switch ( Glide.State.AlphaFunction )
        {
        case GR_COMBINE_FUNCTION_ZERO:
            pC->aa = pC->ba = pC->ca = 0.0f;
            break;

        case GR_COMBINE_FUNCTION_LOCAL:
        case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
            pC->aa = Local.aa;
            pC->ba = Local.ba;
            pC->ca = Local.ca;
            break;

        case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
        case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
            pC->aa = ( 1.0f - AlphaFactorFunc( Local.aa, Other.aa ) ) * Local.aa;
            pC->ba = ( 1.0f - AlphaFactorFunc( Local.ba, Other.ba ) ) * Local.ba;
            pC->ca = ( 1.0f - AlphaFactorFunc( Local.ca, Other.ca ) ) * Local.ca;
            break;

        case GR_COMBINE_FUNCTION_SCALE_OTHER:
            pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa;
            pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba;
            pC->ca = AlphaFactorFunc( Local.ca, Other.ca ) * Other.ca;
            break;

        case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
        case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
            pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa + Local.aa;
            pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba + Local.ba;
            pC->ca = AlphaFactorFunc( Local.ca, Other.ca ) * Other.ca + Local.ca;
            break;

        case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
            pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa );
            pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * ( Other.ba - Local.ba );
            pC->ca = AlphaFactorFunc( Local.ca, Other.ca ) * ( Other.ca - Local.ca );
            break;

        case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
        case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
            pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ) + Local.aa;
            pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * ( Other.ba - Local.ba ) + Local.ba;
            pC->ca = AlphaFactorFunc( Local.ca, Other.ca ) * ( Other.ca - Local.ca ) + Local.ca;
            break;
        }
    }

    if ( Glide.State.ColorCombineInvert )
    {
        pC->ar = 1.0f - pC->ar - pC2->ar;
        pC->ag = 1.0f - pC->ag - pC2->ag;
        pC->ab = 1.0f - pC->ab - pC2->ab;
        pC->br = 1.0f - pC->br - pC2->br;
        pC->bg = 1.0f - pC->bg - pC2->bg;
        pC->bb = 1.0f - pC->bb - pC2->bb;
        pC->cr = 1.0f - pC->cr - pC2->cr;
        pC->cg = 1.0f - pC->cg - pC2->cg;
        pC->cb = 1.0f - pC->cb - pC2->cb;
        pC2->ar = pC2->ag = pC2->ab = 0.0f;
        pC2->br = pC2->bg = pC2->bb = 0.0f;
        pC2->cr = pC2->cg = pC2->cb = 0.0f;
    }

    if ( Glide.State.AlphaInvert )
    {
        pC->aa = 1.0f - pC->aa - pC2->aa;
        pC->ba = 1.0f - pC->ba - pC2->ba;
        pC->ca = 1.0f - pC->ca - pC2->ca;
        pC2->aa = pC2->ba = pC2->ca = 0.0f;
    }
}

void ColorAlphaCombine2(TColorStruct* pC, TColorStruct* pC2, TColorStruct* iterated, float z[2])
{
    TColorStruct Local, Other, CFactor;

    if ( Glide.ALocal )
    {
        switch ( Glide.State.AlphaLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.aa = iterated->aa * D1OVER255;
            Local.ba = iterated->ba * D1OVER255;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.aa = Local.ba = OpenGL.ConstantColor[3];
            break;

        case GR_COMBINE_LOCAL_DEPTH:
            Local.aa = z[0];
            Local.ba = z[1];
            break;
        }
    }

    if ( Glide.AOther )
    {
        switch ( Glide.State.AlphaOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.aa = iterated->aa * D1OVER255;
            Other.ba = iterated->ba * D1OVER255;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.aa = Other.ba = OpenGL.ConstantColor[3];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.aa = Other.ba = 1.0f;
            break;
        }
    }

    if ( Glide.CLocal )
    {
        switch ( Glide.State.ColorCombineLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.ar = iterated->ar * D1OVER255;
            Local.ag = iterated->ag * D1OVER255;
            Local.ab = iterated->ab * D1OVER255;
            Local.br = iterated->br * D1OVER255;
            Local.bg = iterated->bg * D1OVER255;
            Local.bb = iterated->bb * D1OVER255;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.ar = Local.br = OpenGL.ConstantColor[0];
            Local.ag = Local.bg = OpenGL.ConstantColor[1];
            Local.ab = Local.bb = OpenGL.ConstantColor[2];
            break;
        }
    }

    if ( Glide.COther )
    {
        switch ( Glide.State.ColorCombineOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.ar = iterated->ar * D1OVER255;
            Other.ag = iterated->ag * D1OVER255;
            Other.ab = iterated->ab * D1OVER255;
            Other.br = iterated->br * D1OVER255;
            Other.bg = iterated->bg * D1OVER255;
            Other.bb = iterated->bb * D1OVER255;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.ar = Other.br = OpenGL.ConstantColor[0];
            Other.ag = Other.bg = OpenGL.ConstantColor[1];
            Other.ab = Other.bb = OpenGL.ConstantColor[2];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.ar = Other.ag = Other.ab = 1.0f;
            Other.br = Other.bg = Other.bb = 1.0f;
            break;
        }
    }

    switch ( Glide.State.ColorCombineFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->ar = pC->ag = pC->ab = 0.0f; 
        pC->br = pC->bg = pC->bb = 0.0f; 
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
        pC->ar = Local.ar;
        pC->ag = Local.ag;
        pC->ab = Local.ab;
        pC->br = Local.br;
        pC->bg = Local.bg;
        pC->bb = Local.bb;
        break;

    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->ar = pC->ag = pC->ab = Local.aa;
        pC->br = pC->bg = pC->bb = Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        pC->br = CFactor.br * Other.br;
        pC->bg = CFactor.bg * Other.bg;
        pC->bb = CFactor.bb * Other.bb;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        pC->br = CFactor.br * Other.br;
        pC->bg = CFactor.bg * Other.bg;
        pC->bb = CFactor.bb * Other.bb;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        pC2->br = Local.br;
        pC2->bg = Local.bg;
        pC2->bb = Local.bb;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        pC->br = CFactor.br * Other.br;
        pC->bg = CFactor.bg * Other.bg;
        pC->bb = CFactor.bb * Other.bb;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        pC2->br = pC2->bg = pC2->bb = Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * (Other.ar - Local.ar);
        pC->ag = CFactor.ag * (Other.ag - Local.ag);
        pC->ab = CFactor.ab * (Other.ab - Local.ab);
        pC->br = CFactor.br * (Other.br - Local.br);
        pC->bg = CFactor.bg * (Other.bg - Local.bg);
        pC->bb = CFactor.bb * (Other.bb - Local.bb);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = Local.ar;
            pC->ag = Local.ag;
            pC->ab = Local.ab;
            pC->br = Local.br;
            pC->bg = Local.bg;
            pC->bb = Local.bb;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = CFactor.ar * (Other.ar - Local.ar);
            pC->ag = CFactor.ag * (Other.ag - Local.ag);
            pC->ab = CFactor.ab * (Other.ab - Local.ab);
            pC->br = CFactor.br * (Other.br - Local.br);
            pC->bg = CFactor.bg * (Other.bg - Local.bg);
            pC->bb = CFactor.bb * (Other.bb - Local.bb);
            pC2->ar = Local.ar;
            pC2->ag = Local.ag;
            pC2->ab = Local.ab;
            pC2->br = Local.br;
            pC2->bg = Local.bg;
            pC2->bb = Local.bb;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = pC->ag = pC->ab = Local.aa;
            pC->br = pC->bg = pC->bb = Local.ba;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = CFactor.ar * (Other.ar - Local.ar);
            pC->ag = CFactor.ag * (Other.ag - Local.ag);
            pC->ab = CFactor.ab * (Other.ab - Local.ab);
            pC->br = CFactor.br * (Other.br - Local.br);
            pC->bg = CFactor.bg * (Other.bg - Local.bg);
            pC->bb = CFactor.bb * (Other.bb - Local.bb);
            pC2->ar = pC2->ag = pC2->ab = Local.aa;
            pC2->br = pC2->bg = pC2->bb = Local.ba;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = ( 1.0f - CFactor.ar ) * Local.ar;
        pC->ag = ( 1.0f - CFactor.ag ) * Local.ag;
        pC->ab = ( 1.0f - CFactor.ab ) * Local.ab;
        pC->br = ( 1.0f - CFactor.br ) * Local.br;
        pC->bg = ( 1.0f - CFactor.bg ) * Local.bg;
        pC->bb = ( 1.0f - CFactor.bb ) * Local.bb;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        pC2->br = Local.br;
        pC2->bg = Local.bg;
        pC2->bb = Local.bb;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * -Local.ar;
        pC->ag = CFactor.ag * -Local.ag;
        pC->ab = CFactor.ab * -Local.ab;
        pC->br = CFactor.br * -Local.br;
        pC->bg = CFactor.bg * -Local.bg;
        pC->bb = CFactor.bb * -Local.bb;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        pC2->br = pC2->bg = pC2->bb = Local.ba;
        break;
    }

    switch ( Glide.State.AlphaFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->aa = pC->ba = 0.0f;
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->aa = Local.aa;
        pC->ba = Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = ((1.0f - AlphaFactorFunc( Local.aa, Other.aa )) * Local.aa);
        pC->ba = ((1.0f - AlphaFactorFunc( Local.ba, Other.ba )) * Local.ba);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa);
        pC->ba = (AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa + Local.aa);
        pC->ba = (AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba + Local.ba);
//      pC2->aa =  Local.aa;
//      pC2->ba =  Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ));
        pC->ba = (AlphaFactorFunc( Local.ba, Other.ba ) * ( Other.ba - Local.ba ));
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ) + Local.aa);
        pC->ba = (AlphaFactorFunc( Local.ba, Other.ba ) * ( Other.ba - Local.ba ) + Local.ba);
//      pC2->aa =  Local.aa;
//      pC2->ba =  Local.ba;
        break;
    }

    if ( Glide.State.ColorCombineInvert )
    {
        pC->ar = 1.0f - pC->ar - pC2->ar;
        pC->ag = 1.0f - pC->ag - pC2->ag;
        pC->ab = 1.0f - pC->ab - pC2->ab;
        pC->br = 1.0f - pC->br - pC2->br;
        pC->bg = 1.0f - pC->bg - pC2->bg;
        pC->bb = 1.0f - pC->bb - pC2->bb;
        pC2->ar = pC2->ag = pC2->ab = 0.0f;
        pC2->br = pC2->bg = pC2->bb = 0.0f;
    }

    if ( Glide.State.AlphaInvert )
    {
        pC->aa = 1.0f - pC->aa - pC2->aa;
        pC->ba = 1.0f - pC->ba - pC2->ba;
        pC2->aa = pC2->ba = 0.0f;
    }
}

void ColorAlphaCombine1(TColorStruct* pC, TColorStruct* pC2, TColorStruct* iterated, float z)
{
    TColorStruct Local, Other, CFactor;
    
    if ( Glide.ALocal )
    {
        switch ( Glide.State.AlphaLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.aa = iterated->aa * D1OVER255;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.aa = OpenGL.ConstantColor[3];
            break;

        case GR_COMBINE_LOCAL_DEPTH:
            Local.aa = z;
            break;
        }
    }

    if ( Glide.AOther )
    {
        switch ( Glide.State.AlphaOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.aa = iterated->aa * D1OVER255;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.aa = OpenGL.ConstantColor[3];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.aa = 1.0f;
            break;
        }
    }

    if ( Glide.CLocal )
    {
        switch ( Glide.State.ColorCombineLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.ar = iterated->ar * D1OVER255;
            Local.ag = iterated->ag * D1OVER255;
            Local.ab = iterated->ab * D1OVER255;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.ar = OpenGL.ConstantColor[0];
            Local.ag = OpenGL.ConstantColor[1];
            Local.ab = OpenGL.ConstantColor[2];
            break;
        }
    }

    if ( Glide.COther )
    {
        switch ( Glide.State.ColorCombineOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.ar = iterated->ar * D1OVER255;
            Other.ag = iterated->ag * D1OVER255;
            Other.ab = iterated->ab * D1OVER255;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.ar = OpenGL.ConstantColor[0];
            Other.ag = OpenGL.ConstantColor[1];
            Other.ab = OpenGL.ConstantColor[2];
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.ar = Other.ag = Other.ab = 1.0f;
            break;
        }
    }

    switch ( Glide.State.ColorCombineFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->ar = pC->ag = pC->ab = 0.0f; 
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
        pC->ar = Local.ar;
        pC->ag = Local.ag;
        pC->ab = Local.ab;
        break;

    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->ar = pC->ag = pC->ab = Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar;
        pC->ag = CFactor.ag * Other.ag;
        pC->ab = CFactor.ab * Other.ab;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * (Other.ar - Local.ar);
        pC->ag = CFactor.ag * (Other.ag - Local.ag);
        pC->ab = CFactor.ab * (Other.ab - Local.ab);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = Local.ar;
            pC->ag = Local.ag;
            pC->ab = Local.ab;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = CFactor.ar * (Other.ar - Local.ar);
            pC->ag = CFactor.ag * (Other.ag - Local.ag);
            pC->ab = CFactor.ab * (Other.ab - Local.ab);
            pC2->ar = Local.ar;
            pC2->ag = Local.ag;
            pC2->ab = Local.ab;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = pC->ag = pC->ab = Local.aa;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = CFactor.ar * (Other.ar - Local.ar);
            pC->ag = CFactor.ag * (Other.ag - Local.ag);
            pC->ab = CFactor.ab * (Other.ab - Local.ab);
            pC2->ar = pC2->ag = pC2->ab = Local.aa;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = ( 1.0f - CFactor.ar ) * Local.ar;
        pC->ag = ( 1.0f - CFactor.ag ) * Local.ag;
        pC->ab = ( 1.0f - CFactor.ab ) * Local.ab;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * -Local.ar;
        pC->ag = CFactor.ag * -Local.ag;
        pC->ab = CFactor.ab * -Local.ab;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        break;
    }

    switch ( Glide.State.AlphaFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->aa = 0.0f;
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->aa = Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = ((1.0f - AlphaFactorFunc( Local.aa, Other.aa )) * Local.aa);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa + Local.aa;
//      pC2->aa =  Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        pC->aa = (AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ));
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ) + Local.aa;
//      pC2->aa =  Local.aa;
        break;
    }

    if ( Glide.State.ColorCombineInvert )
    {
        pC->ar = 1.0f - pC->ar - pC2->ar;
        pC->ag = 1.0f - pC->ag - pC2->ag;
        pC->ab = 1.0f - pC->ab - pC2->ab;
        pC2->ar = pC2->ag = pC2->ab = 0.0f;
    }

    if ( Glide.State.AlphaInvert )
    {
        pC->aa = 1.0f - pC->aa - pC2->aa;
        pC2->aa = 0.0f;
    }
}


////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////



#else //OG_INTVERTEXCOLOR



////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////

#if OG_INTVERTEXCOLOR == GL_BYTE
#define COLOR_MAX ((GLint)0x7F)
//#define DIV_COLOR_MAX COLOR_MAX
#define DIV_COLOR_MAX ((GLint)0x80) //fast, but not precise, never reaches 1.0
#else
#define COLOR_MAX ((GLint)0x7FFF)
//#define DIV_COLOR_MAX COLOR_MAX
#define DIV_COLOR_MAX ((GLint)0x8000) //fast, but not precise, never reaches 1.0
#endif

GLicolor AlphaFactorZero( GLicolor LocalAlpha, GLicolor OtherAlpha )
{
    return 0;
}

GLicolor AlphaFactorLocal( GLicolor LocalAlpha, GLicolor OtherAlpha )
{
    return LocalAlpha;
}

GLicolor AlphaFactorOther( GLicolor LocalAlpha, GLicolor OtherAlpha )
{
    return OtherAlpha;
}

GLicolor AlphaFactorOneMinusLocal( GLicolor LocalAlpha, GLicolor OtherAlpha )
{
    return COLOR_MAX - LocalAlpha;
}

GLicolor AlphaFactorOneMinusOther( GLicolor LocalAlpha, GLicolor OtherAlpha )
{
    return COLOR_MAX - OtherAlpha;
}

GLicolor AlphaFactorOne( GLicolor LocalAlpha, GLicolor OtherAlpha )
{
    return COLOR_MAX;
}


void FASTCALL ColorFactor3Zero( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = (GLint)0;
    Result->br = Result->bg = Result->bb = (GLint)0;
    Result->cr = Result->cg = Result->cb = (GLint)0;
}

void FASTCALL ColorFactor3Local( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = (GLint)ColorComponent->ar;
    Result->ag = (GLint)ColorComponent->ag;
    Result->ab = (GLint)ColorComponent->ab;
    Result->br = (GLint)ColorComponent->br;
    Result->bg = (GLint)ColorComponent->bg;
    Result->bb = (GLint)ColorComponent->bb;
    Result->cr = (GLint)ColorComponent->cr;
    Result->cg = (GLint)ColorComponent->cg;
    Result->cb = (GLint)ColorComponent->cb;
}

void FASTCALL ColorFactor3OtherAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = (GLint)OtherAlpha->aa;
    Result->br = Result->bg = Result->bb = (GLint)OtherAlpha->ba;
    Result->cr = Result->cg = Result->cb = (GLint)OtherAlpha->ca;
}

void FASTCALL ColorFactor3LocalAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = (GLint)ColorComponent->aa;
    Result->br = Result->bg = Result->bb = (GLint)ColorComponent->ba;
    Result->cr = Result->cg = Result->cb = (GLint)ColorComponent->ca;
}

void FASTCALL ColorFactor3OneMinusLocal( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = COLOR_MAX - (GLint)ColorComponent->ar;
    Result->ag = COLOR_MAX - (GLint)ColorComponent->ag;
    Result->ab = COLOR_MAX - (GLint)ColorComponent->ab;
    Result->br = COLOR_MAX - (GLint)ColorComponent->br;
    Result->bg = COLOR_MAX - (GLint)ColorComponent->bg;
    Result->bb = COLOR_MAX - (GLint)ColorComponent->bb;
    Result->cr = COLOR_MAX - (GLint)ColorComponent->cr;
    Result->cg = COLOR_MAX - (GLint)ColorComponent->cg;
    Result->cb = COLOR_MAX - (GLint)ColorComponent->cb;
}

void FASTCALL ColorFactor3OneMinusOtherAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = COLOR_MAX - (GLint)OtherAlpha->aa;
    Result->br = Result->bg = Result->bb = COLOR_MAX - (GLint)OtherAlpha->ba;
    Result->cr = Result->cg = Result->cb = COLOR_MAX - (GLint)OtherAlpha->ca;
}

void FASTCALL ColorFactor3OneMinusLocalAlpha( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = COLOR_MAX - (GLint)ColorComponent->aa;
    Result->br = Result->bg = Result->bb = COLOR_MAX - (GLint)ColorComponent->ba;
    Result->cr = Result->cg = Result->cb = COLOR_MAX - (GLint)ColorComponent->ca;
}

void FASTCALL ColorFactor3One( TColorStruct *Result, TColorStruct *ColorComponent, TColorStruct *OtherAlpha )
{
    Result->ar = Result->ag = Result->ab = COLOR_MAX;
    Result->br = Result->bg = Result->bb = COLOR_MAX;
    Result->cr = Result->cg = Result->cb = COLOR_MAX;
}

// Color functions

void ColorFunctionZero( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    pC->ar = pC->ag = pC->ab = (GLint)0;
    pC->br = pC->bg = pC->bb = (GLint)0;
    pC->cr = pC->cg = pC->cb = (GLint)0;
}

void ColorFunctionLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    pC->ar = (GLint)Local->ar;
    pC->ag = (GLint)Local->ag;
    pC->ab = (GLint)Local->ab;
    pC->br = (GLint)Local->br;
    pC->bg = (GLint)Local->bg;
    pC->bb = (GLint)Local->bb;
    pC->cr = (GLint)Local->cr;
    pC->cg = (GLint)Local->cg;
    pC->cb = (GLint)Local->cb;
}

void ColorFunctionLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    pC->ar = pC->ag = pC->ab = (GLint)Local->aa;
    pC->br = pC->bg = pC->bb = (GLint)Local->ba;
    pC->cr = pC->cg = pC->cb = (GLint)Local->ca;
}

void ColorFunctionScaleOther( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = (GLint)CFactor.ar * (GLint)Other->ar / DIV_COLOR_MAX;
    pC->ag = (GLint)CFactor.ag * (GLint)Other->ag / DIV_COLOR_MAX;
    pC->ab = (GLint)CFactor.ab * (GLint)Other->ab / DIV_COLOR_MAX;
    pC->br = (GLint)CFactor.br * (GLint)Other->br / DIV_COLOR_MAX;
    pC->bg = (GLint)CFactor.bg * (GLint)Other->bg / DIV_COLOR_MAX;
    pC->bb = (GLint)CFactor.bb * (GLint)Other->bb / DIV_COLOR_MAX;
    pC->cr = (GLint)CFactor.cr * (GLint)Other->cr / DIV_COLOR_MAX;
    pC->cg = (GLint)CFactor.cg * (GLint)Other->cg / DIV_COLOR_MAX;
    pC->cb = (GLint)CFactor.cb * (GLint)Other->cb / DIV_COLOR_MAX;
}

void ColorFunctionScaleOtherAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = (GLint)CFactor.ar * (GLint)Other->ar / DIV_COLOR_MAX;
    pC->ag = (GLint)CFactor.ag * (GLint)Other->ag / DIV_COLOR_MAX;
    pC->ab = (GLint)CFactor.ab * (GLint)Other->ab / DIV_COLOR_MAX;
    pC->br = (GLint)CFactor.br * (GLint)Other->br / DIV_COLOR_MAX;
    pC->bg = (GLint)CFactor.bg * (GLint)Other->bg / DIV_COLOR_MAX;
    pC->bb = (GLint)CFactor.bb * (GLint)Other->bb / DIV_COLOR_MAX;
    pC->cr = (GLint)CFactor.cr * (GLint)Other->cr / DIV_COLOR_MAX;
    pC->cg = (GLint)CFactor.cg * (GLint)Other->cg / DIV_COLOR_MAX;
    pC->cb = (GLint)CFactor.cb * (GLint)Other->cb / DIV_COLOR_MAX;
    pC2->ar = (GLint)Local->ar;
    pC2->ag = (GLint)Local->ag;
    pC2->ab = (GLint)Local->ab;
    pC2->br = (GLint)Local->br;
    pC2->bg = (GLint)Local->bg;
    pC2->bb = (GLint)Local->bb;
    pC2->cr = (GLint)Local->cr;
    pC2->cg = (GLint)Local->cg;
    pC2->cb = (GLint)Local->cb;
}

void ColorFunctionScaleOtherAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = (GLint)CFactor.ar * (GLint)Other->ar / DIV_COLOR_MAX;
    pC->ag = (GLint)CFactor.ag * (GLint)Other->ag / DIV_COLOR_MAX;
    pC->ab = (GLint)CFactor.ab * (GLint)Other->ab / DIV_COLOR_MAX;
    pC->br = (GLint)CFactor.br * (GLint)Other->br / DIV_COLOR_MAX;
    pC->bg = (GLint)CFactor.bg * (GLint)Other->bg / DIV_COLOR_MAX;
    pC->bb = (GLint)CFactor.bb * (GLint)Other->bb / DIV_COLOR_MAX;
    pC->cr = (GLint)CFactor.cr * (GLint)Other->cr / DIV_COLOR_MAX;
    pC->cg = (GLint)CFactor.cg * (GLint)Other->cg / DIV_COLOR_MAX;
    pC->cb = (GLint)CFactor.cb * (GLint)Other->cb / DIV_COLOR_MAX;
    pC2->ar = pC2->ag = pC2->ab = (GLint)Local->aa;
    pC2->br = pC2->bg = pC2->bb = (GLint)Local->ba;
    pC2->cr = pC2->cg = pC2->cb = (GLint)Local->ca;
}

void ColorFunctionScaleOtherMinusLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = (GLint)CFactor.ar * ((GLint)Other->ar - (GLint)Local->ar) / DIV_COLOR_MAX;
    pC->ag = (GLint)CFactor.ag * ((GLint)Other->ag - (GLint)Local->ag) / DIV_COLOR_MAX;
    pC->ab = (GLint)CFactor.ab * ((GLint)Other->ab - (GLint)Local->ab) / DIV_COLOR_MAX;
    pC->br = (GLint)CFactor.br * ((GLint)Other->br - (GLint)Local->br) / DIV_COLOR_MAX;
    pC->bg = (GLint)CFactor.bg * ((GLint)Other->bg - (GLint)Local->bg) / DIV_COLOR_MAX;
    pC->bb = (GLint)CFactor.bb * ((GLint)Other->bb - (GLint)Local->bb) / DIV_COLOR_MAX;
    pC->cr = (GLint)CFactor.cr * ((GLint)Other->cr - (GLint)Local->cr) / DIV_COLOR_MAX;
    pC->cg = (GLint)CFactor.cg * ((GLint)Other->cg - (GLint)Local->cg) / DIV_COLOR_MAX;
    pC->cb = (GLint)CFactor.cb * ((GLint)Other->cb - (GLint)Local->cb) / DIV_COLOR_MAX;
}

void ColorFunctionScaleOtherMinusLocalAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
        ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
        (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
    {
        pC->ar = (GLint)Local->ar;
        pC->ag = (GLint)Local->ag;
        pC->ab = (GLint)Local->ab;
        pC->br = (GLint)Local->br;
        pC->bg = (GLint)Local->bg;
        pC->bb = (GLint)Local->bb;
        pC->cr = (GLint)Local->cr;
        pC->cg = (GLint)Local->cg;
        pC->cb = (GLint)Local->cb;
    }
    else
    {
		TColorStruct CFactor;
        ColorFactor3Func( &CFactor, Local, Other );
        pC->ar = (GLint)CFactor.ar * ((GLint)Other->ar - (GLint)Local->ar) / DIV_COLOR_MAX;
        pC->ag = (GLint)CFactor.ag * ((GLint)Other->ag - (GLint)Local->ag) / DIV_COLOR_MAX;
        pC->ab = (GLint)CFactor.ab * ((GLint)Other->ab - (GLint)Local->ab) / DIV_COLOR_MAX;
        pC->br = (GLint)CFactor.br * ((GLint)Other->br - (GLint)Local->br) / DIV_COLOR_MAX;
        pC->bg = (GLint)CFactor.bg * ((GLint)Other->bg - (GLint)Local->bg) / DIV_COLOR_MAX;
        pC->bb = (GLint)CFactor.bb * ((GLint)Other->bb - (GLint)Local->bb) / DIV_COLOR_MAX;
        pC->cr = (GLint)CFactor.cr * ((GLint)Other->cr - (GLint)Local->cr) / DIV_COLOR_MAX;
        pC->cg = (GLint)CFactor.cg * ((GLint)Other->cg - (GLint)Local->cg) / DIV_COLOR_MAX;
        pC->cb = (GLint)CFactor.cb * ((GLint)Other->cb - (GLint)Local->cb) / DIV_COLOR_MAX;
        pC2->ar = (GLint)Local->ar;
        pC2->ag = (GLint)Local->ag;
        pC2->ab = (GLint)Local->ab;
        pC2->br = (GLint)Local->br;
        pC2->bg = (GLint)Local->bg;
        pC2->bb = (GLint)Local->bb;
        pC2->cr = (GLint)Local->cr;
        pC2->cg = (GLint)Local->cg;
        pC2->cb = (GLint)Local->cb;
    }
}

void ColorFunctionScaleOtherMinusLocalAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
    if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
        ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
        (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
    {
        pC->ar = pC->ag = pC->ab = Local->aa;
        pC->br = pC->bg = pC->bb = Local->ba;
        pC->cr = pC->cg = pC->cb = Local->ca;
    }
    else
    {
		TColorStruct CFactor;
        ColorFactor3Func( &CFactor, Local, Other );
        pC->ar = (GLint)CFactor.ar * ((GLint)Other->ar - (GLint)Local->ar) / DIV_COLOR_MAX;
        pC->ag = (GLint)CFactor.ag * ((GLint)Other->ag - (GLint)Local->ag) / DIV_COLOR_MAX;
        pC->ab = (GLint)CFactor.ab * ((GLint)Other->ab - (GLint)Local->ab) / DIV_COLOR_MAX;
        pC->br = (GLint)CFactor.br * ((GLint)Other->br - (GLint)Local->br) / DIV_COLOR_MAX;
        pC->bg = (GLint)CFactor.bg * ((GLint)Other->bg - (GLint)Local->bg) / DIV_COLOR_MAX;
        pC->bb = (GLint)CFactor.bb * ((GLint)Other->bb - (GLint)Local->bb) / DIV_COLOR_MAX;
        pC->cr = (GLint)CFactor.cr * ((GLint)Other->cr - (GLint)Local->cr) / DIV_COLOR_MAX;
        pC->cg = (GLint)CFactor.cg * ((GLint)Other->cg - (GLint)Local->cg) / DIV_COLOR_MAX;
        pC->cb = (GLint)CFactor.cb * ((GLint)Other->cb - (GLint)Local->cb) / DIV_COLOR_MAX;
        pC2->ar = pC2->ag = pC2->ab = (GLint)Local->aa;
        pC2->br = pC2->bg = pC2->bb = (GLint)Local->ba;
        pC2->cr = pC2->cg = pC2->cb = (GLint)Local->ca;
    }
}

void ColorFunctionMinusLocalAddLocal( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = (GLint)( COLOR_MAX - (GLint)CFactor.ar ) * (GLint)Local->ar / DIV_COLOR_MAX;
    pC->ag = (GLint)( COLOR_MAX - (GLint)CFactor.ag ) * (GLint)Local->ag / DIV_COLOR_MAX;
    pC->ab = (GLint)( COLOR_MAX - (GLint)CFactor.ab ) * (GLint)Local->ab / DIV_COLOR_MAX;
    pC->br = (GLint)( COLOR_MAX - (GLint)CFactor.br ) * (GLint)Local->br / DIV_COLOR_MAX;
    pC->bg = (GLint)( COLOR_MAX - (GLint)CFactor.bg ) * (GLint)Local->bg / DIV_COLOR_MAX;
    pC->bb = (GLint)( COLOR_MAX - (GLint)CFactor.bb ) * (GLint)Local->bb / DIV_COLOR_MAX;
    pC->cr = (GLint)( COLOR_MAX - (GLint)CFactor.cr ) * (GLint)Local->cr / DIV_COLOR_MAX;
    pC->cg = (GLint)( COLOR_MAX - (GLint)CFactor.cg ) * (GLint)Local->cg / DIV_COLOR_MAX;
    pC->cb = (GLint)( COLOR_MAX - (GLint)CFactor.cb ) * (GLint)Local->cb / DIV_COLOR_MAX;
    pC2->ar = (GLint)Local->ar;
    pC2->ag = (GLint)Local->ag;
    pC2->ab = (GLint)Local->ab;
    pC2->br = (GLint)Local->br;
    pC2->bg = (GLint)Local->bg;
    pC2->bb = (GLint)Local->bb;
    pC2->cr = (GLint)Local->cr;
    pC2->cg = (GLint)Local->cg;
    pC2->cb = (GLint)Local->cb;
}

void ColorFunctionMinusLocalAddLocalAlpha( TColorStruct * pC, TColorStruct * pC2, TColorStruct * Local, TColorStruct * Other )
{
	TColorStruct CFactor;
    ColorFactor3Func( &CFactor, Local, Other );
    pC->ar = (GLint)CFactor.ar * -(GLint)Local->ar / DIV_COLOR_MAX;
    pC->ag = (GLint)CFactor.ag * -(GLint)Local->ag / DIV_COLOR_MAX;
    pC->ab = (GLint)CFactor.ab * -(GLint)Local->ab / DIV_COLOR_MAX;
    pC->br = (GLint)CFactor.br * -(GLint)Local->br / DIV_COLOR_MAX;
    pC->bg = (GLint)CFactor.bg * -(GLint)Local->bg / DIV_COLOR_MAX;
    pC->bb = (GLint)CFactor.bb * -(GLint)Local->bb / DIV_COLOR_MAX;
    pC->cr = (GLint)CFactor.cr * -(GLint)Local->cr / DIV_COLOR_MAX;
    pC->cg = (GLint)CFactor.cg * -(GLint)Local->cg / DIV_COLOR_MAX;
    pC->cb = (GLint)CFactor.cb * -(GLint)Local->cb / DIV_COLOR_MAX;
    pC2->ar = pC2->ag = pC2->ab = (GLint)Local->aa;
    pC2->br = pC2->bg = pC2->bb = (GLint)Local->ba;
    pC2->cr = pC2->cg = pC2->cb = (GLint)Local->ca;
}


void ColorAlphaCombine3(TColorStruct* pC, TColorStruct* pC2, TColorStruct* iterated, float z[3])
{
    TColorStruct Local, Other;

    #if OG_INTVERTEXCOLOR != GL_UNSIGNED_BYTE
    iterated->ar = (iterated->ar << 7);
    iterated->ag = (iterated->ag << 7);
    iterated->ab = (iterated->ab << 7);
    iterated->aa = (iterated->aa << 7);

    iterated->br = (iterated->br << 7);
    iterated->bg = (iterated->bg << 7);
    iterated->bb = (iterated->bb << 7);
    iterated->ba = (iterated->ba << 7);

    iterated->cr = (iterated->cr << 7);
    iterated->cg = (iterated->cg << 7);
    iterated->cb = (iterated->cb << 7);
    iterated->ca = (iterated->ca << 7);
    #else
    iterated->ar = ((GLuint)iterated->ar >> 1);
    iterated->ag = ((GLuint)iterated->ag >> 1);
    iterated->ab = ((GLuint)iterated->ab >> 1);
    iterated->aa = ((GLuint)iterated->aa >> 1);

    iterated->br = ((GLuint)iterated->br >> 1);
    iterated->bg = ((GLuint)iterated->bg >> 1);
    iterated->bb = ((GLuint)iterated->bb >> 1);
    iterated->ba = ((GLuint)iterated->ba >> 1);

    iterated->cr = ((GLuint)iterated->cr >> 1);
    iterated->cg = ((GLuint)iterated->cg >> 1);
    iterated->cb = ((GLuint)iterated->cb >> 1);
    iterated->ca = ((GLuint)iterated->ca >> 1);
    #endif
    
    if(Glide.iteratedRGB)
    {
        memcpy(pC, iterated, sizeof(TColorStruct));
        if(Glide.iteratedA)
        {
            if ( Glide.State.ColorCombineInvert )
            {
                pC->ar = COLOR_MAX - pC->ar - pC2->ar;
                pC->ag = COLOR_MAX - pC->ag - pC2->ag;
                pC->ab = COLOR_MAX - pC->ab - pC2->ab;
                pC->br = COLOR_MAX - pC->br - pC2->br;
                pC->bg = COLOR_MAX - pC->bg - pC2->bg;
                pC->bb = COLOR_MAX - pC->bb - pC2->bb;
                pC->cr = COLOR_MAX - pC->cr - pC2->cr;
                pC->cg = COLOR_MAX - pC->cg - pC2->cg;
                pC->cb = COLOR_MAX - pC->cb - pC2->cb;
                pC2->ar = pC2->ag = pC2->ab = 0;
                pC2->br = pC2->bg = pC2->bb = 0;
                pC2->cr = pC2->cg = pC2->cb = 0;
            }

            if ( Glide.State.AlphaInvert )
            {
                pC->aa = COLOR_MAX - pC->aa - pC2->aa;
                pC->ba = COLOR_MAX - pC->ba - pC2->ba;
                pC->ca = COLOR_MAX - pC->ca - pC2->ca;
                pC2->aa = pC2->ba = pC2->ca = 0;
            }
            return;
        }
    }

    if ( Glide.ALocal )
    {
        switch ( Glide.State.AlphaLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.aa = iterated->aa;
            Local.ba = iterated->ba;
            Local.ca = iterated->ca;
            break;
        case GR_COMBINE_LOCAL_CONSTANT:
            Local.aa = Local.ba = Local.ca = OpenGL.ConstantColor[ 3 ] * COLOR_MAX;
            break;
        case GR_COMBINE_LOCAL_DEPTH:
            Local.aa = z[0] * COLOR_MAX;
            Local.ba = z[1] * COLOR_MAX;
            Local.ca = z[2] * COLOR_MAX;
            break;
        }
    }

    if ( Glide.AOther )
    {
        switch ( Glide.State.AlphaOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.aa = iterated->aa;
            Other.ba = iterated->ba;
            Other.ca = iterated->ca;
            break;
        case GR_COMBINE_OTHER_CONSTANT:
            Other.aa = Other.ba = Other.ca = OpenGL.ConstantColor[ 3 ] * COLOR_MAX;
            break;
        case GR_COMBINE_OTHER_TEXTURE:
            if ( OpenGL.ActiveTMUs )
            {
                Other.aa = Other.ba = Other.ca = COLOR_MAX;
            }
            else
            {
                Other.aa = Other.ba = Other.ca = 0;
            }
            break;
        }
    }

    if ( Glide.CLocal )
    {
        switch ( Glide.State.ColorCombineLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.ar = iterated->ar;
            Local.ag = iterated->ag;
            Local.ab = iterated->ab;
            Local.br = iterated->br;
            Local.bg = iterated->bg;
            Local.bb = iterated->bb;
            Local.cr = iterated->cr;
            Local.cg = iterated->cg;
            Local.cb = iterated->cb;
            break;
        case GR_COMBINE_LOCAL_CONSTANT:
            Local.ar = Local.br = Local.cr = OpenGL.ConstantColor[ 0 ] * COLOR_MAX;
            Local.ag = Local.bg = Local.cg = OpenGL.ConstantColor[ 1 ] * COLOR_MAX;
            Local.ab = Local.bb = Local.cb = OpenGL.ConstantColor[ 2 ] * COLOR_MAX;
            break;
        }
    }

    if ( Glide.COther )
    {
        switch ( Glide.State.ColorCombineOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.ar = iterated->ar;
            Other.ag = iterated->ag;
            Other.ab = iterated->ab;
            Other.br = iterated->br;
            Other.bg = iterated->bg;
            Other.bb = iterated->bb;
            Other.cr = iterated->cr;
            Other.cg = iterated->cg;
            Other.cb = iterated->cb;
            break;
        case GR_COMBINE_OTHER_CONSTANT:
            Other.ar = Other.br = Other.cr = OpenGL.ConstantColor[ 0 ] * COLOR_MAX;
            Other.ag = Other.bg = Other.cg = OpenGL.ConstantColor[ 1 ] * COLOR_MAX;
            Other.ab = Other.bb = Other.cb = OpenGL.ConstantColor[ 2 ] * COLOR_MAX;
            break;
        case GR_COMBINE_OTHER_TEXTURE:
            if ( OpenGL.ActiveTMUs )
            {
                Other.ar = Other.ag = Other.ab = COLOR_MAX;
                Other.br = Other.bg = Other.bb = COLOR_MAX;
                Other.cr = Other.cg = Other.cb = COLOR_MAX;
            }
            else
            {
                Other.ar = Other.ag = Other.ab = 0;
                Other.br = Other.bg = Other.bb = 0;
                Other.cr = Other.cg = Other.cb = 0;
            }
            break;
        }
    }

    if(!Glide.iteratedRGB)
        ColorFunctionFunc( pC, pC2, &Local, &Other );

    if(!Glide.iteratedA)
    {
        switch ( Glide.State.AlphaFunction )
        {
        case GR_COMBINE_FUNCTION_ZERO:
            pC->aa = pC->ba = pC->ca = 0;
            break;

        case GR_COMBINE_FUNCTION_LOCAL:
        case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
            pC->aa = Local.aa;
            pC->ba = Local.ba;
            pC->ca = Local.ca;
            break;

        case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
        case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
            pC->aa = (GLint)( COLOR_MAX - AlphaFactorFunc( Local.aa, Other.aa ) ) * Local.aa / DIV_COLOR_MAX;
            pC->ba = (GLint)( COLOR_MAX - AlphaFactorFunc( Local.ba, Other.ba ) ) * Local.ba / DIV_COLOR_MAX;
            pC->ca = (GLint)( COLOR_MAX - AlphaFactorFunc( Local.ca, Other.ca ) ) * Local.ca / DIV_COLOR_MAX;
            break;

        case GR_COMBINE_FUNCTION_SCALE_OTHER:
            pC->aa = (GLint)AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa / DIV_COLOR_MAX;
            pC->ba = (GLint)AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba / DIV_COLOR_MAX;
            pC->ca = (GLint)AlphaFactorFunc( Local.ca, Other.ca ) * Other.ca / DIV_COLOR_MAX;
            break;

        case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
        case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
            pC->aa = (GLint)AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa / DIV_COLOR_MAX + Local.aa;
            pC->ba = (GLint)AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba / DIV_COLOR_MAX + Local.ba;
            pC->ca = (GLint)AlphaFactorFunc( Local.ca, Other.ca ) * Other.ca / DIV_COLOR_MAX + Local.ca;
            break;

        case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
            pC->aa = (GLint)AlphaFactorFunc( Local.aa, Other.aa ) * ((GLint)Other.aa - Local.aa) / DIV_COLOR_MAX;
            pC->ba = (GLint)AlphaFactorFunc( Local.ba, Other.ba ) * ((GLint)Other.ba - Local.ba) / DIV_COLOR_MAX;
            pC->ca = (GLint)AlphaFactorFunc( Local.ca, Other.ca ) * ((GLint)Other.ca - Local.ca) / DIV_COLOR_MAX;
            break;

        case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
        case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
            pC->aa = (GLint)AlphaFactorFunc( Local.aa, Other.aa ) * ((GLint)Other.aa - Local.aa) / DIV_COLOR_MAX + Local.aa;
            pC->ba = (GLint)AlphaFactorFunc( Local.ba, Other.ba ) * ((GLint)Other.ba - Local.ba) / DIV_COLOR_MAX + Local.ba;
            pC->ca = (GLint)AlphaFactorFunc( Local.ca, Other.ca ) * ((GLint)Other.ca - Local.ca) / DIV_COLOR_MAX + Local.ca;
            break;
        }
    }

    if ( Glide.State.ColorCombineInvert )
    {
        pC->ar = COLOR_MAX - pC->ar - pC2->ar;
        pC->ag = COLOR_MAX - pC->ag - pC2->ag;
        pC->ab = COLOR_MAX - pC->ab - pC2->ab;
        pC->br = COLOR_MAX - pC->br - pC2->br;
        pC->bg = COLOR_MAX - pC->bg - pC2->bg;
        pC->bb = COLOR_MAX - pC->bb - pC2->bb;
        pC->cr = COLOR_MAX - pC->cr - pC2->cr;
        pC->cg = COLOR_MAX - pC->cg - pC2->cg;
        pC->cb = COLOR_MAX - pC->cb - pC2->cb;
        pC2->ar = pC2->ag = pC2->ab = 0;
        pC2->br = pC2->bg = pC2->bb = 0;
        pC2->cr = pC2->cg = pC2->cb = 0;
    }

    if ( Glide.State.AlphaInvert )
    {
        pC->aa = COLOR_MAX - pC->aa - pC2->aa;
        pC->ba = COLOR_MAX - pC->ba - pC2->ba;
        pC->ca = COLOR_MAX - pC->ca - pC2->ca;
        pC2->aa = pC2->ba = pC2->ca = 0;
    }

    //TODO: probably need clamp on final values for substraction overflow.
}

void ColorAlphaCombine2(TColorStruct* pC, TColorStruct* pC2, TColorStruct* iterated, float z[2])
{
    TColorStruct Local, Other, CFactor;

    #if OG_INTVERTEXCOLOR != GL_UNSIGNED_BYTE
    iterated->ar = (iterated->ar << 7);
    iterated->ag = (iterated->ag << 7);
    iterated->ab = (iterated->ab << 7);
    iterated->aa = (iterated->aa << 7);

    iterated->br = (iterated->br << 7);
    iterated->bg = (iterated->bg << 7);
    iterated->bb = (iterated->bb << 7);
    iterated->ba = (iterated->ba << 7);
    #else
    iterated->ar = ((GLuint)iterated->ar >> 1);
    iterated->ag = ((GLuint)iterated->ag >> 1);
    iterated->ab = ((GLuint)iterated->ab >> 1);
    iterated->aa = ((GLuint)iterated->aa >> 1);

    iterated->br = ((GLuint)iterated->br >> 1);
    iterated->bg = ((GLuint)iterated->bg >> 1);
    iterated->bb = ((GLuint)iterated->bb >> 1);
    iterated->ba = ((GLuint)iterated->ba >> 1);
    #endif

    if ( Glide.ALocal )
    {
        switch ( Glide.State.AlphaLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.aa = iterated->aa;
            Local.ba = iterated->ba;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.aa = Local.ba = OpenGL.ConstantColor[3] * COLOR_MAX;
            break;

        case GR_COMBINE_LOCAL_DEPTH:
            Local.aa = z[0] * COLOR_MAX;
            Local.ba = z[1] * COLOR_MAX;
            break;
        }
    }

    if ( Glide.AOther )
    {
        switch ( Glide.State.AlphaOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.aa = iterated->aa;
            Other.ba = iterated->ba;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.aa = Other.ba = OpenGL.ConstantColor[3] * COLOR_MAX;
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.aa = Other.ba = COLOR_MAX;
            break;
        }
    }

    if ( Glide.CLocal )
    {
        switch ( Glide.State.ColorCombineLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.ar = iterated->ar;
            Local.ag = iterated->ag;
            Local.ab = iterated->ab;
            Local.br = iterated->br;
            Local.bg = iterated->bg;
            Local.bb = iterated->bb;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.ar = Local.br = OpenGL.ConstantColor[0] * COLOR_MAX;
            Local.ag = Local.bg = OpenGL.ConstantColor[1] * COLOR_MAX;
            Local.ab = Local.bb = OpenGL.ConstantColor[2] * COLOR_MAX;
            break;
        }
    }

    if ( Glide.COther )
    {
        switch ( Glide.State.ColorCombineOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.ar = iterated->ar;
            Other.ag = iterated->ag;
            Other.ab = iterated->ab;
            Other.br = iterated->br;
            Other.bg = iterated->bg;
            Other.bb = iterated->bb;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.ar = Other.br = OpenGL.ConstantColor[0] * COLOR_MAX;
            Other.ag = Other.bg = OpenGL.ConstantColor[1] * COLOR_MAX;
            Other.ab = Other.bb = OpenGL.ConstantColor[2] * COLOR_MAX;
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.ar = Other.ag = Other.ab = COLOR_MAX;
            Other.br = Other.bg = Other.bb = COLOR_MAX;
            break;
        }
    }

    switch ( Glide.State.ColorCombineFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->ar = pC->ag = pC->ab = 0; 
        pC->br = pC->bg = pC->bb = 0; 
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
        pC->ar = Local.ar;
        pC->ag = Local.ag;
        pC->ab = Local.ab;
        pC->br = Local.br;
        pC->bg = Local.bg;
        pC->bb = Local.bb;
        break;

    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->ar = pC->ag = pC->ab = Local.aa;
        pC->br = pC->bg = pC->bb = Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = (GLint)CFactor.ar * Other.ar / DIV_COLOR_MAX;
        pC->ag = (GLint)CFactor.ag * Other.ag / DIV_COLOR_MAX;
        pC->ab = (GLint)CFactor.ab * Other.ab / DIV_COLOR_MAX;
        pC->br = (GLint)CFactor.br * Other.br / DIV_COLOR_MAX;
        pC->bg = (GLint)CFactor.bg * Other.bg / DIV_COLOR_MAX;
        pC->bb = (GLint)CFactor.bb * Other.bb / DIV_COLOR_MAX;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = (GLint)CFactor.ar * Other.ar / DIV_COLOR_MAX;
        pC->ag = (GLint)CFactor.ag * Other.ag / DIV_COLOR_MAX;
        pC->ab = (GLint)CFactor.ab * Other.ab / DIV_COLOR_MAX;
        pC->br = (GLint)CFactor.br * Other.br / DIV_COLOR_MAX;
        pC->bg = (GLint)CFactor.bg * Other.bg / DIV_COLOR_MAX;
        pC->bb = (GLint)CFactor.bb * Other.bb / DIV_COLOR_MAX;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        pC2->br = Local.br;
        pC2->bg = Local.bg;
        pC2->bb = Local.bb;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = (GLint)CFactor.ar * Other.ar / DIV_COLOR_MAX;
        pC->ag = (GLint)CFactor.ag * Other.ag / DIV_COLOR_MAX;
        pC->ab = (GLint)CFactor.ab * Other.ab / DIV_COLOR_MAX;
        pC->br = (GLint)CFactor.br * Other.br / DIV_COLOR_MAX;
        pC->bg = (GLint)CFactor.bg * Other.bg / DIV_COLOR_MAX;
        pC->bb = (GLint)CFactor.bb * Other.bb / DIV_COLOR_MAX;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        pC2->br = pC2->bg = pC2->bb = Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = (GLint)CFactor.ar * (Other.ar - (GLint)Local.ar) / DIV_COLOR_MAX;
        pC->ag = (GLint)CFactor.ag * (Other.ag - (GLint)Local.ag) / DIV_COLOR_MAX;
        pC->ab = (GLint)CFactor.ab * (Other.ab - (GLint)Local.ab) / DIV_COLOR_MAX;
        pC->br = (GLint)CFactor.br * (Other.br - (GLint)Local.br) / DIV_COLOR_MAX;
        pC->bg = (GLint)CFactor.bg * (Other.bg - (GLint)Local.bg) / DIV_COLOR_MAX;
        pC->bb = (GLint)CFactor.bb * (Other.bb - (GLint)Local.bb) / DIV_COLOR_MAX;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = Local.ar;
            pC->ag = Local.ag;
            pC->ab = Local.ab;
            pC->br = Local.br;
            pC->bg = Local.bg;
            pC->bb = Local.bb;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = (GLint)CFactor.ar * (Other.ar - (GLint)Local.ar) / DIV_COLOR_MAX;
            pC->ag = (GLint)CFactor.ag * (Other.ag - (GLint)Local.ag) / DIV_COLOR_MAX;
            pC->ab = (GLint)CFactor.ab * (Other.ab - (GLint)Local.ab) / DIV_COLOR_MAX;
            pC->br = (GLint)CFactor.br * (Other.br - (GLint)Local.br) / DIV_COLOR_MAX;
            pC->bg = (GLint)CFactor.bg * (Other.bg - (GLint)Local.bg) / DIV_COLOR_MAX;
            pC->bb = (GLint)CFactor.bb * (Other.bb - (GLint)Local.bb) / DIV_COLOR_MAX;
            pC2->ar = Local.ar;
            pC2->ag = Local.ag;
            pC2->ab = Local.ab;
            pC2->br = Local.br;
            pC2->bg = Local.bg;
            pC2->bb = Local.bb;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = pC->ag = pC->ab = Local.aa;
            pC->br = pC->bg = pC->bb = Local.ba;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = (GLint)CFactor.ar * (Other.ar - (GLint)Local.ar) / DIV_COLOR_MAX;
            pC->ag = (GLint)CFactor.ag * (Other.ag - (GLint)Local.ag) / DIV_COLOR_MAX;
            pC->ab = (GLint)CFactor.ab * (Other.ab - (GLint)Local.ab) / DIV_COLOR_MAX;
            pC->br = (GLint)CFactor.br * (Other.br - (GLint)Local.br) / DIV_COLOR_MAX;
            pC->bg = (GLint)CFactor.bg * (Other.bg - (GLint)Local.bg) / DIV_COLOR_MAX;
            pC->bb = (GLint)CFactor.bb * (Other.bb - (GLint)Local.bb) / DIV_COLOR_MAX;
            pC2->ar = pC2->ag = pC2->ab = Local.aa;
            pC2->br = pC2->bg = pC2->bb = Local.ba;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = (GLint)( COLOR_MAX - CFactor.ar ) * Local.ar / DIV_COLOR_MAX;
        pC->ag = (GLint)( COLOR_MAX - CFactor.ag ) * Local.ag / DIV_COLOR_MAX;
        pC->ab = (GLint)( COLOR_MAX - CFactor.ab ) * Local.ab / DIV_COLOR_MAX;
        pC->br = (GLint)( COLOR_MAX - CFactor.br ) * Local.br / DIV_COLOR_MAX;
        pC->bg = (GLint)( COLOR_MAX - CFactor.bg ) * Local.bg / DIV_COLOR_MAX;
        pC->bb = (GLint)( COLOR_MAX - CFactor.bb ) * Local.bb / DIV_COLOR_MAX;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        pC2->br = Local.br;
        pC2->bg = Local.bg;
        pC2->bb = Local.bb;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * -(GLint)Local.ar / DIV_COLOR_MAX;
        pC->ag = CFactor.ag * -(GLint)Local.ag / DIV_COLOR_MAX;
        pC->ab = CFactor.ab * -(GLint)Local.ab / DIV_COLOR_MAX;
        pC->br = CFactor.br * -(GLint)Local.br / DIV_COLOR_MAX;
        pC->bg = CFactor.bg * -(GLint)Local.bg / DIV_COLOR_MAX;
        pC->bb = CFactor.bb * -(GLint)Local.bb / DIV_COLOR_MAX;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        pC2->br = pC2->bg = pC2->bb = Local.ba;
        break;
    }

    switch ( Glide.State.AlphaFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->aa = pC->ba = 0;
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->aa = Local.aa;
        pC->ba = Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = (COLOR_MAX - AlphaFactorFunc( Local.aa, Other.aa ) * Local.aa / DIV_COLOR_MAX);
        pC->ba = (COLOR_MAX - AlphaFactorFunc( Local.ba, Other.ba ) * Local.ba / DIV_COLOR_MAX);
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa / DIV_COLOR_MAX;
        pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba / DIV_COLOR_MAX;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa / DIV_COLOR_MAX + Local.aa;
        pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * Other.ba / DIV_COLOR_MAX + Local.ba;
//      pC2->aa =  Local.aa;
//      pC2->ba =  Local.ba;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - (GLint)Local.aa ) / DIV_COLOR_MAX;
        pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * ( Other.ba - (GLint)Local.ba ) / DIV_COLOR_MAX;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - (GLint)Local.aa ) / DIV_COLOR_MAX + Local.aa;
        pC->ba = AlphaFactorFunc( Local.ba, Other.ba ) * ( Other.ba - (GLint)Local.ba ) / DIV_COLOR_MAX + Local.ba;
//      pC2->aa =  Local.aa;
//      pC2->ba =  Local.ba;
        break;
    }

    if ( Glide.State.ColorCombineInvert )
    {
        pC->ar = COLOR_MAX - pC->ar - pC2->ar;
        pC->ag = COLOR_MAX - pC->ag - pC2->ag;
        pC->ab = COLOR_MAX - pC->ab - pC2->ab;
        pC->br = COLOR_MAX - pC->br - pC2->br;
        pC->bg = COLOR_MAX - pC->bg - pC2->bg;
        pC->bb = COLOR_MAX - pC->bb - pC2->bb;
        pC2->ar = pC2->ag = pC2->ab = 0;
        pC2->br = pC2->bg = pC2->bb = 0;
    }

    if ( Glide.State.AlphaInvert )
    {
        pC->aa = COLOR_MAX - pC->aa - pC2->aa;
        pC->ba = COLOR_MAX - pC->ba - pC2->ba;
        pC2->aa = pC2->ba = 0;
    }
}

void ColorAlphaCombine1(TColorStruct* pC, TColorStruct* pC2, TColorStruct* iterated, float z)
{
    TColorStruct Local, Other, CFactor;

    #if OG_INTVERTEXCOLOR != GL_UNSIGNED_BYTE
    iterated->ar = (iterated->ar << 7);
    iterated->ag = (iterated->ag << 7);
    iterated->ab = (iterated->ab << 7);
    iterated->aa = (iterated->aa << 7);
    #else
    iterated->ar = ((GLuint)iterated->ar >> 1);
    iterated->ag = ((GLuint)iterated->ag >> 1);
    iterated->ab = ((GLuint)iterated->ab >> 1);
    iterated->aa = ((GLuint)iterated->aa >> 1);
    #endif

    if ( Glide.ALocal )
    {
        switch ( Glide.State.AlphaLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.aa = iterated->aa;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.aa = OpenGL.ConstantColor[3] * COLOR_MAX;
            break;

        case GR_COMBINE_LOCAL_DEPTH:
            Local.aa = z * COLOR_MAX;
            break;
        }
    }

    if ( Glide.AOther )
    {
        switch ( Glide.State.AlphaOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.aa = iterated->aa;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.aa = OpenGL.ConstantColor[3] * COLOR_MAX;
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.aa = COLOR_MAX;
            break;
        }
    }

    if ( Glide.CLocal )
    {
        switch ( Glide.State.ColorCombineLocal )
        {
        case GR_COMBINE_LOCAL_ITERATED:
            Local.ar = iterated->ar;
            Local.ag = iterated->ag;
            Local.ab = iterated->ab;
            break;

        case GR_COMBINE_LOCAL_CONSTANT:
            Local.ar = OpenGL.ConstantColor[0] * COLOR_MAX;
            Local.ag = OpenGL.ConstantColor[1] * COLOR_MAX;
            Local.ab = OpenGL.ConstantColor[2] * COLOR_MAX;
            break;
        }
    }

    if ( Glide.COther )
    {
        switch ( Glide.State.ColorCombineOther )
        {
        case GR_COMBINE_OTHER_ITERATED:
            Other.ar = iterated->ar;
            Other.ag = iterated->ag;
            Other.ab = iterated->ab;
            break;

        case GR_COMBINE_OTHER_CONSTANT:
            Other.ar = OpenGL.ConstantColor[0] / D1OVER255;
            Other.ag = OpenGL.ConstantColor[1] / D1OVER255;
            Other.ab = OpenGL.ConstantColor[2] / D1OVER255;
            break;

        case GR_COMBINE_OTHER_TEXTURE:
            Other.ar = Other.ag = Other.ab = COLOR_MAX;
            break;
        }
    }

    switch ( Glide.State.ColorCombineFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->ar = pC->ag = pC->ab = 0; 
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
        pC->ar = Local.ar;
        pC->ag = Local.ag;
        pC->ab = Local.ab;
        break;

    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->ar = pC->ag = pC->ab = Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar / DIV_COLOR_MAX;
        pC->ag = CFactor.ag * Other.ag / DIV_COLOR_MAX;
        pC->ab = CFactor.ab * Other.ab / DIV_COLOR_MAX;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar / DIV_COLOR_MAX;
        pC->ag = CFactor.ag * Other.ag / DIV_COLOR_MAX;
        pC->ab = CFactor.ab * Other.ab / DIV_COLOR_MAX;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * Other.ar / DIV_COLOR_MAX;
        pC->ag = CFactor.ag * Other.ag / DIV_COLOR_MAX;
        pC->ab = CFactor.ab * Other.ab / DIV_COLOR_MAX;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * (Other.ar - Local.ar) / DIV_COLOR_MAX;
        pC->ag = CFactor.ag * (Other.ag - Local.ag) / DIV_COLOR_MAX;
        pC->ab = CFactor.ab * (Other.ab - Local.ab) / DIV_COLOR_MAX;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = Local.ar;
            pC->ag = Local.ag;
            pC->ab = Local.ab;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = CFactor.ar * (Other.ar - Local.ar) / DIV_COLOR_MAX;
            pC->ag = CFactor.ag * (Other.ag - Local.ag) / DIV_COLOR_MAX;
            pC->ab = CFactor.ab * (Other.ab - Local.ab) / DIV_COLOR_MAX;
            pC2->ar = Local.ar;
            pC2->ag = Local.ag;
            pC2->ab = Local.ab;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
            ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
            (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
        {
            pC->ar = pC->ag = pC->ab = Local.aa;
        }
        else
        {
            ColorFactor3Func( &CFactor, &Local, &Other );
            pC->ar = CFactor.ar * (Other.ar - Local.ar) / DIV_COLOR_MAX;
            pC->ag = CFactor.ag * (Other.ag - Local.ag) / DIV_COLOR_MAX;
            pC->ab = CFactor.ab * (Other.ab - Local.ab) / DIV_COLOR_MAX;
            pC2->ar = pC2->ag = pC2->ab = Local.aa;
        }
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = ( COLOR_MAX - CFactor.ar ) * Local.ar;
        pC->ag = ( COLOR_MAX - CFactor.ag ) * Local.ag;
        pC->ab = ( COLOR_MAX - CFactor.ab ) * Local.ab;
        pC2->ar = Local.ar;
        pC2->ag = Local.ag;
        pC2->ab = Local.ab;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        ColorFactor3Func( &CFactor, &Local, &Other );
        pC->ar = CFactor.ar * -Local.ar / DIV_COLOR_MAX;
        pC->ag = CFactor.ag * -Local.ag / DIV_COLOR_MAX;
        pC->ab = CFactor.ab * -Local.ab / DIV_COLOR_MAX;
        pC2->ar = pC2->ag = pC2->ab = Local.aa;
        break;
    }

    switch ( Glide.State.AlphaFunction )
    {
    case GR_COMBINE_FUNCTION_ZERO:
        pC->aa = 0;
        break;

    case GR_COMBINE_FUNCTION_LOCAL:
    case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
        pC->aa = Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = (COLOR_MAX - AlphaFactorFunc( Local.aa, Other.aa )) * Local.aa / DIV_COLOR_MAX;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa / DIV_COLOR_MAX;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * Other.aa / DIV_COLOR_MAX + Local.aa;
//      pC2->aa =  Local.aa;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ) / DIV_COLOR_MAX;
        break;

    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
    case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
        pC->aa = AlphaFactorFunc( Local.aa, Other.aa ) * ( Other.aa - Local.aa ) / DIV_COLOR_MAX + Local.aa;
//      pC2->aa =  Local.aa;
        break;
    }

    if ( Glide.State.ColorCombineInvert )
    {
        pC->ar = COLOR_MAX - pC->ar - pC2->ar;
        pC->ag = COLOR_MAX - pC->ag - pC2->ag;
        pC->ab = COLOR_MAX - pC->ab - pC2->ab;
        pC2->ar = pC2->ag = pC2->ab = 0;
    }

    if ( Glide.State.AlphaInvert )
    {
        pC->aa = COLOR_MAX - pC->aa - pC2->aa;
        pC2->aa = 0;
    }
}



#endif //OG_INTVERTEXCOLOR