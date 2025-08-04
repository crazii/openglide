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

// Prototypes for the color combining
color_t AlphaFactorZero( color_t LocalAlpha, color_t OtherAlpha );
color_t AlphaFactorLocal( color_t LocalAlpha, color_t OtherAlpha );
color_t AlphaFactorOther( color_t LocalAlpha, color_t OtherAlpha );
color_t AlphaFactorOneMinusLocal( color_t LocalAlpha, color_t OtherAlpha );
color_t AlphaFactorOneMinusOther( color_t LocalAlpha, color_t OtherAlpha );
color_t AlphaFactorOne( color_t LocalAlpha, color_t OtherAlpha );

void FASTCALL ColorFactorZero( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha );
void FASTCALL ColorFactorLocal( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha );
void FASTCALL ColorFactorLocalAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha );
void FASTCALL ColorFactorOneMinusLocal( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha );
void FASTCALL ColorFactorOneMinusLocalAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha );
void FASTCALL ColorFactorOtherAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha );
void FASTCALL ColorFactorOneMinusOtherAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha );
void FASTCALL ColorFactorOne( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha );

void ColorFunctionZero( color_t * pC, color_t * pC2, color_t * Local, color_t * Other );
void ColorFunctionLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other );
void ColorFunctionLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other );
void ColorFunctionScaleOther( color_t * pC, color_t * pC2, color_t * Local, color_t * Other );
void ColorFunctionScaleOtherAddLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other );
void ColorFunctionScaleOtherAddLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other );
void ColorFunctionScaleOtherMinusLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other );
void ColorFunctionScaleOtherMinusLocalAddLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other );
void ColorFunctionScaleOtherMinusLocalAddLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other );
void ColorFunctionMinusLocalAddLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other );
void ColorFunctionMinusLocalAddLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other );


OGLColorTable colorCombineTable[ 14 ][ 17 ] =
{
    { // GR_COMBINE_FACTOR_ZERO          0x0
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorZero, ColorFunctionLocal },                               // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorZero, ColorFunctionLocalAlpha },                          // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false, false, false, false, ColorFactorZero, ColorFunctionScaleOther },                          // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true, false, false, false, ColorFactorZero, ColorFunctionScaleOtherAddLocal },                  // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false, false,  true, false, ColorFactorZero, ColorFunctionScaleOtherAddLocalAlpha },             // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        { false, false, false, false, ColorFactorZero, ColorFunctionScaleOtherMinusLocal },                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true, false, false, false, ColorFactorZero, ColorFunctionScaleOtherMinusLocalAddLocal },        // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        { false, false,  true, false, ColorFactorZero, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },   // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactorZero, ColorFunctionMinusLocalAddLocal },                  // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xa
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xb
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xc
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xd
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xe
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xf
        { false, false,  true, false, ColorFactorZero, ColorFunctionMinusLocalAddLocalAlpha }              // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_LOCAL         0x1
        { false, false, false, false, ColorFactorLocal, ColorFunctionZero },                               // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorLocal, ColorFunctionLocal },                              // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorLocal, ColorFunctionLocalAlpha },                         // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        {  true,  true, false, false, ColorFactorLocal, ColorFunctionScaleOther },                         // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactorLocal, ColorFunctionScaleOtherAddLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true,  true, false, ColorFactorLocal, ColorFunctionScaleOtherAddLocalAlpha },            // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactorLocal, ColorFunctionScaleOtherMinusLocal },               // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactorLocal, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactorLocal, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactorLocal, ColorFunctionMinusLocalAddLocal },                 // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorLocal, ColorFunctionZero },                               // 0xa
        { false, false, false, false, ColorFactorLocal, ColorFunctionZero },                               // 0xb
        { false, false, false, false, ColorFactorLocal, ColorFunctionZero },                               // 0xc
        { false, false, false, false, ColorFactorLocal, ColorFunctionZero },                               // 0xd
        { false, false, false, false, ColorFactorLocal, ColorFunctionZero },                               // 0xe
        { false, false, false, false, ColorFactorLocal, ColorFunctionZero },                               // 0xf
        {  true, false,  true, false, ColorFactorLocal, ColorFunctionMinusLocalAddLocalAlpha }             // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_OTHER_ALPHA   0x2
        { false, false, false, false, ColorFactorOtherAlpha, ColorFunctionZero },                          // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorOtherAlpha, ColorFunctionLocal },                         // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorOtherAlpha, ColorFunctionLocalAlpha },                    // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false,  true, ColorFactorOtherAlpha, ColorFunctionScaleOther },                    // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false,  true, ColorFactorOtherAlpha, ColorFunctionScaleOtherAddLocal },            // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true,  true, ColorFactorOtherAlpha, ColorFunctionScaleOtherAddLocalAlpha },       // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false,  true, ColorFactorOtherAlpha, ColorFunctionScaleOtherMinusLocal },          // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false,  true, ColorFactorOtherAlpha, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true,  true, ColorFactorOtherAlpha, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false,  true, ColorFactorOtherAlpha, ColorFunctionMinusLocalAddLocal },            // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorOtherAlpha, ColorFunctionZero },                          // 0xa
        { false, false, false, false, ColorFactorOtherAlpha, ColorFunctionZero },                          // 0xb
        { false, false, false, false, ColorFactorOtherAlpha, ColorFunctionZero },                          // 0xc
        { false, false, false, false, ColorFactorOtherAlpha, ColorFunctionZero },                          // 0xd
        { false, false, false, false, ColorFactorOtherAlpha, ColorFunctionZero },                          // 0xe
        { false, false, false, false, ColorFactorOtherAlpha, ColorFunctionZero },                          // 0xf
        {  true, false,  true,  true, ColorFactorOtherAlpha, ColorFunctionMinusLocalAddLocalAlpha }        // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_LOCAL_ALPHA   0x3
        { false, false, false, false, ColorFactorLocalAlpha, ColorFunctionZero },                          // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorLocalAlpha, ColorFunctionLocal },                         // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorLocalAlpha, ColorFunctionLocalAlpha },                    // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true,  true, false, ColorFactorLocalAlpha, ColorFunctionScaleOther },                    // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true,  true, false, ColorFactorLocalAlpha, ColorFunctionScaleOtherAddLocal },            // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactorLocalAlpha, ColorFunctionScaleOtherAddLocalAlpha },       // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true,  true, false, ColorFactorLocalAlpha, ColorFunctionScaleOtherMinusLocal },          // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true,  true, false, ColorFactorLocalAlpha, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactorLocalAlpha, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false,  true, false, ColorFactorLocalAlpha, ColorFunctionMinusLocalAddLocal },            // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorLocalAlpha, ColorFunctionZero },                          // 0xa
        { false, false, false, false, ColorFactorLocalAlpha, ColorFunctionZero },                          // 0xb
        { false, false, false, false, ColorFactorLocalAlpha, ColorFunctionZero },                          // 0xc
        { false, false, false, false, ColorFactorLocalAlpha, ColorFunctionZero },                          // 0xd
        { false, false, false, false, ColorFactorLocalAlpha, ColorFunctionZero },                          // 0xe
        { false, false, false, false, ColorFactorLocalAlpha, ColorFunctionZero },                          // 0xf
        {  true, false,  true, false, ColorFactorLocalAlpha, ColorFunctionMinusLocalAddLocalAlpha }        // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_TEXTURE_ALPHA 0x4
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorOne, ColorFunctionLocal },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorOne, ColorFunctionLocalAlpha },                           // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false, false, ColorFactorOne, ColorFunctionScaleOther },                           // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactorOne, ColorFunctionScaleOtherAddLocalAlpha },              // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactorOne, ColorFunctionMinusLocalAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xa
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xb
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xc
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xd
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xe
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xf
        {  true, false,  true, false, ColorFactorOne, ColorFunctionMinusLocalAddLocalAlpha }               // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_TEXTURE_RGB   0x5
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorOne, ColorFunctionLocal },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorOne, ColorFunctionLocalAlpha },                           // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false, false, ColorFactorOne, ColorFunctionScaleOther },                           // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactorOne, ColorFunctionScaleOtherAddLocalAlpha },              // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactorOne, ColorFunctionMinusLocalAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xa
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xb
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xc
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xd
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xe
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xf
        {  true, false,  true, false, ColorFactorOne, ColorFunctionMinusLocalAddLocalAlpha }               // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // 6
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_ZERO        0x0
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xa
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xb
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xc
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xd
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xe
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xf
        { false, false, false, false, ColorFactorZero, ColorFunctionZero }                                 // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // 7
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_ZERO        0x0
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xa
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xb
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xc
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xd
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xe
        { false, false, false, false, ColorFactorZero, ColorFunctionZero },                                // 0xf
        { false, false, false, false, ColorFactorZero, ColorFunctionZero }                                 // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE           0x8
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorOne, ColorFunctionLocal },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorOne, ColorFunctionLocalAlpha },                           // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false, false, ColorFactorOne, ColorFunctionScaleOther },                           // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactorOne, ColorFunctionScaleOtherAddLocalAlpha },              // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactorOne, ColorFunctionMinusLocalAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xa
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xb
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xc
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xd
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xe
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xf
        {  true, false,  true, false, ColorFactorOne, ColorFunctionMinusLocalAddLocalAlpha }               // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_LOCAL 0x9
        { false, false, false, false, ColorFactorOneMinusLocal, ColorFunctionZero },                       // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorOneMinusLocal, ColorFunctionLocal },                      // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorOneMinusLocal, ColorFunctionLocalAlpha },                 // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        {  true,  true, false, false, ColorFactorOneMinusLocal, ColorFunctionScaleOther },                 // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactorOneMinusLocal, ColorFunctionScaleOtherAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        {  true,  true,  true, false, ColorFactorOneMinusLocal, ColorFunctionScaleOtherAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactorOneMinusLocal, ColorFunctionScaleOtherMinusLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactorOneMinusLocal, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactorOneMinusLocal, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactorOneMinusLocal, ColorFunctionMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorOneMinusLocal, ColorFunctionZero },                       // 0xa
        { false, false, false, false, ColorFactorOneMinusLocal, ColorFunctionZero },                       // 0xb
        { false, false, false, false, ColorFactorOneMinusLocal, ColorFunctionZero },                       // 0xc
        { false, false, false, false, ColorFactorOneMinusLocal, ColorFunctionZero },                       // 0xd
        { false, false, false, false, ColorFactorOneMinusLocal, ColorFunctionZero },                       // 0xe
        { false, false, false, false, ColorFactorOneMinusLocal, ColorFunctionZero },                       // 0xf
        {  true, false,  true, false, ColorFactorOneMinusLocal, ColorFunctionMinusLocalAddLocalAlpha }     // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_OTHER_ALPHA 0xa
        { false, false, false, false, ColorFactorOneMinusOtherAlpha, ColorFunctionZero },                  // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorOneMinusOtherAlpha, ColorFunctionLocal },                 // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorOneMinusOtherAlpha, ColorFunctionLocalAlpha },            // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false,  true, ColorFactorOneMinusOtherAlpha, ColorFunctionScaleOther },            // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false,  true, ColorFactorOneMinusOtherAlpha, ColorFunctionScaleOtherAddLocal },    // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true,  true, ColorFactorOneMinusOtherAlpha, ColorFunctionScaleOtherAddLocalAlpha },   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false,  true, ColorFactorOneMinusOtherAlpha, ColorFunctionScaleOtherMinusLocal },      // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false,  true, ColorFactorOneMinusOtherAlpha, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true,  true, ColorFactorOneMinusOtherAlpha, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false,  true, ColorFactorOneMinusOtherAlpha, ColorFunctionMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorOneMinusOtherAlpha, ColorFunctionZero },                  // 0xa
        { false, false, false, false, ColorFactorOneMinusOtherAlpha, ColorFunctionZero },                  // 0xb
        { false, false, false, false, ColorFactorOneMinusOtherAlpha, ColorFunctionZero },                  // 0xc
        { false, false, false, false, ColorFactorOneMinusOtherAlpha, ColorFunctionZero },                  // 0xd
        { false, false, false, false, ColorFactorOneMinusOtherAlpha, ColorFunctionZero },                  // 0xe
        { false, false, false, false, ColorFactorOneMinusOtherAlpha, ColorFunctionZero },                  // 0xf
        {  true, false,  true,  true, ColorFactorOneMinusOtherAlpha, ColorFunctionMinusLocalAddLocalAlpha }     // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_LOCAL_ALPHA 0xb
        { false, false, false, false, ColorFactorOneMinusLocalAlpha, ColorFunctionZero },                  // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorOneMinusLocalAlpha, ColorFunctionLocal },                 // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorOneMinusLocalAlpha, ColorFunctionLocalAlpha },            // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true,  true, false, ColorFactorOneMinusLocalAlpha, ColorFunctionScaleOther },            // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true,  true, false, ColorFactorOneMinusLocalAlpha, ColorFunctionScaleOtherAddLocal },    // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactorOneMinusLocalAlpha, ColorFunctionScaleOtherAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true,  true, false, ColorFactorOneMinusLocalAlpha, ColorFunctionScaleOtherMinusLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true,  true, false, ColorFactorOneMinusLocalAlpha, ColorFunctionScaleOtherMinusLocalAddLocal },       // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactorOneMinusLocalAlpha, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },  // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false,  true, false, ColorFactorOneMinusLocalAlpha, ColorFunctionMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorOneMinusLocalAlpha, ColorFunctionZero },                  // 0xa
        { false, false, false, false, ColorFactorOneMinusLocalAlpha, ColorFunctionZero },                  // 0xb
        { false, false, false, false, ColorFactorOneMinusLocalAlpha, ColorFunctionZero },                  // 0xc
        { false, false, false, false, ColorFactorOneMinusLocalAlpha, ColorFunctionZero },                  // 0xd
        { false, false, false, false, ColorFactorOneMinusLocalAlpha, ColorFunctionZero },                  // 0xe
        { false, false, false, false, ColorFactorOneMinusLocalAlpha, ColorFunctionZero },                  // 0xf
        {  true, false,  true, false, ColorFactorOneMinusLocalAlpha, ColorFunctionMinusLocalAddLocalAlpha }     // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_TEXTURE_ALPHA 0xc
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorOne, ColorFunctionLocal },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorOne, ColorFunctionLocalAlpha },                           // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false, false, ColorFactorOne, ColorFunctionScaleOther },                           // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactorOne, ColorFunctionScaleOtherAddLocalAlpha },              // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactorOne, ColorFunctionMinusLocalAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xa
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xb
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xc
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xd
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xe
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xf
        {  true, false,  true, false, ColorFactorOne, ColorFunctionMinusLocalAddLocalAlpha }               // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
    },
    { // GR_COMBINE_FACTOR_ONE_MINUS_LOD_FRACTION 0xd
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // GR_COMBINE_FUNCTION_ZERO        0x0
        {  true, false, false, false, ColorFactorOne, ColorFunctionLocal },                                // GR_COMBINE_FUNCTION_LOCAL       0x1
        { false, false,  true, false, ColorFactorOne, ColorFunctionLocalAlpha },                           // GR_COMBINE_FUNCTION_LOCAL_ALPHA 0x2
        { false,  true, false, false, ColorFactorOne, ColorFunctionScaleOther },                           // GR_COMBINE_FUNCTION_SCALE_OTHER 0x3
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL 0x4
        { false,  true,  true, false, ColorFactorOne, ColorFunctionScaleOtherAddLocalAlpha },              // GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA 0x5 
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocal },                 // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL 0x6
        {  true,  true, false, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocalAddLocal },         // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL 0x7
        {  true,  true,  true, false, ColorFactorOne, ColorFunctionScaleOtherMinusLocalAddLocalAlpha },    // GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x8
        {  true, false, false, false, ColorFactorOne, ColorFunctionMinusLocalAddLocal },                   // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL 0x9
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xa
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xb
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xc
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xd
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xe
        { false, false, false, false, ColorFactorOne, ColorFunctionZero },                                 // 0xf
        {  true, false,  true, false, ColorFactorOne, ColorFunctionMinusLocalAddLocalAlpha }               // GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA 0x10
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
#if !INTVERTEXCOLOR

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

void FASTCALL ColorFactorZero( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = 0.0f;
}

void FASTCALL ColorFactorLocal( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = ColorComponent[0];
    Result[1] = ColorComponent[1];
    Result[2] = ColorComponent[2];
}

void FASTCALL ColorFactorOtherAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = OtherAlpha[3];
}

void FASTCALL ColorFactorLocalAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = ColorComponent[3];
}

void FASTCALL ColorFactorOneMinusLocal( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = 1.0f - ColorComponent[0];
    Result[1] = 1.0f - ColorComponent[1];
    Result[2] = 1.0f - ColorComponent[2];
}

void FASTCALL ColorFactorOneMinusOtherAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = 1.0f - OtherAlpha[3];
}

void FASTCALL ColorFactorOneMinusLocalAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = 1.0f - ColorComponent[3];
}

void FASTCALL ColorFactorOne( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = 1.0f;
}

// Color functions

void ColorFunctionZero( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
    pC[0] = pC[1] = pC[2] = 0.0f; 
}

void ColorFunctionLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
    pC[0] = Local[0];
    pC[1] = Local[1];
    pC[2] = Local[2];
}

void ColorFunctionLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
    pC[0] = pC[1] = pC[2] = Local[3];
}

void ColorFunctionScaleOther( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = CFactor[0] * Other[0];
    pC[1] = CFactor[1] * Other[1];
    pC[2] = CFactor[2] * Other[2];
}

void ColorFunctionScaleOtherAddLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = CFactor[0] * Other[0];
    pC[1] = CFactor[1] * Other[1];
    pC[2] = CFactor[2] * Other[2];
    pC2[0] = Local[0];
    pC2[1] = Local[1];
    pC2[2] = Local[2];
}

void ColorFunctionScaleOtherAddLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = CFactor[0] * Other[0];
    pC[1] = CFactor[1] * Other[1];
    pC[2] = CFactor[2] * Other[2];
    pC2[0] = pC2[1] = pC2[2] = Local[3];
}

void ColorFunctionScaleOtherMinusLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = CFactor[0] * (Other[0] - Local[0]);
    pC[1] = CFactor[1] * (Other[1] - Local[1]);
    pC[2] = CFactor[2] * (Other[2] - Local[2]);
}

void ColorFunctionScaleOtherMinusLocalAddLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
    if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
        ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
        (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
    {
        pC[0] = Local[0];
        pC[1] = Local[1];
        pC[2] = Local[2];
    }
    else
    {
		color_t CFactor[4];
        ColorFactorFunc( CFactor, Local, Other );
        pC[0] = CFactor[0] * (Other[0] - Local[0]);
        pC[1] = CFactor[1] * (Other[1] - Local[1]);
        pC[2] = CFactor[2] * (Other[2] - Local[2]);

        pC2[0] = Local[0];
        pC2[1] = Local[1];
        pC2[2] = Local[2];
    }
}

void ColorFunctionScaleOtherMinusLocalAddLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
    if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
        ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
        (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
    {
        pC[0] = pC[1] = pC[2] = Local[3];
    }
    else
    {
		color_t CFactor[4];
        ColorFactorFunc( CFactor, Local, Other );
        pC[0] = CFactor[0] * (Other[0] - Local[0]);
        pC[1] = CFactor[1] * (Other[1] - Local[1]);
        pC[2] = CFactor[2] * (Other[2] - Local[2]);
        pC2[0] = pC2[1] = pC2[2] = Local[3];
    }
}

void ColorFunctionMinusLocalAddLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = ( 1.0f - CFactor[0] ) * Local[0];
    pC[1] = ( 1.0f - CFactor[1] ) * Local[1];
    pC[2] = ( 1.0f - CFactor[2] ) * Local[2];
    pC2[0] = Local[0];
    pC2[1] = Local[1];
    pC2[2] = Local[2];
}

void ColorFunctionMinusLocalAddLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = CFactor[0] * -Local[0];
    pC[1] = CFactor[1] * -Local[1];
    pC[2] = CFactor[2] * -Local[2];
    pC2[0] = pC2[1] = pC2[2] = Local[3];
}


void ColorAlphaCombine(color_t* pC, color_t* pC2, float* z, int n)
{
    memset(pC2, 0, sizeof(color_t)*4*n);

    if(Glide.iteratedRGB && Glide.iteratedA && !Glide.State.ColorCombineInvert && !Glide.State.AlphaInvert)
        return;

    color_t Local[4], Other[4];

    if ( Glide.CLocal && !Glide.iteratedRGB )
    {
        switch ( Glide.State.ColorCombineLocal )
        {
        case GR_COMBINE_LOCAL_CONSTANT:
            Local[0] = OpenGL.ConstantColor[ 0 ];
            Local[1] = OpenGL.ConstantColor[ 1 ];
            Local[2] = OpenGL.ConstantColor[ 2 ];
            break;
        }
    }

    if ( Glide.COther && !Glide.iteratedRGB )
    {
        switch ( Glide.State.ColorCombineOther )
        {
        case GR_COMBINE_OTHER_CONSTANT:
            Other[0] = OpenGL.ConstantColor[ 0 ];
            Other[1] = OpenGL.ConstantColor[ 1 ];
            Other[2] = OpenGL.ConstantColor[ 2 ];
            break;
        case GR_COMBINE_OTHER_TEXTURE:
            if ( OpenGL.ActiveTMUs )
                Other[0] = Other[1] = Other[2] = 1.0f;
            else
                Other[0] = Other[1] = Other[2] = 0.0f;
            break;
        }
    }

    if ( Glide.ALocal && !Glide.iteratedA )
    {
        switch ( Glide.State.AlphaLocal )
        {
        case GR_COMBINE_LOCAL_CONSTANT:
            Local[3] = OpenGL.ConstantColor[ 3 ];
            break;
        }
    }

    if ( Glide.AOther && !Glide.iteratedA )
    {
        switch ( Glide.State.AlphaOther )
        {
        case GR_COMBINE_OTHER_CONSTANT:
            Other[3] = OpenGL.ConstantColor[ 3 ];
            break;
        case GR_COMBINE_OTHER_TEXTURE:
            if ( OpenGL.ActiveTMUs )
                Other[3] = 1.0f;
            else
                Other[3] = 0.0f;
            break;
        }
    }

    for(int i = 0; i < n; ++i)
    {
        //fast path
        if(Glide.iteratedRGB && Glide.iteratedA)
        {
            if ( Glide.State.ColorCombineInvert )
            {
                pC[0] = 1.0f - pC[0];
                pC[1] = 1.0f - pC[1];
                pC[2] = 1.0f - pC[2];
            }
            if ( Glide.State.AlphaInvert )
                pC[3] = 1.0f - pC[3];
            //hack for ChromaKey
            if(Glide.State.ChromaKeyMode)
                pC[3] = 1.0f;

            pC += 4;
            pC2 += 4;
            z += 4;
            continue;
        }

        if ( Glide.ALocal)
        {
            if(Glide.State.AlphaLocal == GR_COMBINE_LOCAL_ITERATED)
                Local[3] = pC[3];
            else if(Glide.State.AlphaLocal == GR_COMBINE_LOCAL_DEPTH)
                Local[3] = *z;
        }

        if ( Glide.AOther && Glide.State.AlphaOther == GR_COMBINE_OTHER_ITERATED)
            Other[3] = pC[3];

        if ( Glide.CLocal && Glide.State.ColorCombineLocal == GR_COMBINE_LOCAL_ITERATED)
        {
            Local[0] = pC[0];
            Local[1] = pC[1];
            Local[2] = pC[2];
        }

        if ( Glide.COther && Glide.State.ColorCombineOther == GR_COMBINE_OTHER_ITERATED)
        {
            Other[0] = pC[0];
            Other[1] = pC[1];
            Other[2] = pC[2];
        }
        
        if(!Glide.iteratedRGB)
            ColorFunctionFunc( pC, pC2, Local, Other );

        if(!Glide.iteratedA)
        {
            switch ( Glide.State.AlphaFunction )
            {
            case GR_COMBINE_FUNCTION_ZERO:
                pC[3] = 0;
                break;

            case GR_COMBINE_FUNCTION_LOCAL:
            case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
                pC[3] = Local[3];
                break;

            case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
            case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
                pC[3] = ( 1.0f - AlphaFactorFunc( Local[3], Other[3] ) ) * Local[3];
                break;

            case GR_COMBINE_FUNCTION_SCALE_OTHER:
                pC[3] = AlphaFactorFunc( Local[3], Other[3] ) * Other[3];
                break;

            case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
            case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
                pC[3] = AlphaFactorFunc( Local[3], Other[3] ) * Other[3] + Local[3];
                break;

            case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
                pC[3] = AlphaFactorFunc( Local[3], Other[3] ) * ( Other[3] - Local[3] );
                break;

            case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
            case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
                pC[3] = AlphaFactorFunc( Local[3], Other[3] ) * ( Other[3] - Local[3] ) + Local[3];
                break;
            }
        }

        if ( Glide.State.ColorCombineInvert )
        {
            pC[0] = 1.0f - pC[0] - pC2[0];
            pC[1] = 1.0f - pC[1] - pC2[1];
            pC[2] = 1.0f - pC[2] - pC2[2];

            pC2[0] = pC2[1] = pC2[2] = 0.0f;
        }

        if ( Glide.State.AlphaInvert )
        {
            pC[3] = 1.0f - pC[3] - pC2[3];

            pC2[3] = 0.0f;
        }

        //hack for ChromaKey
        if(Glide.State.ChromaKeyMode)
            pC[3] = 1.0f;

        pC += 4;
        pC2 += 4;
        z += 4;
    }//for
}



////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////



#else //INTVERTEXCOLOR



////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////

#if INTVERTEXCOLOR == GL_UNSIGNED_BYTE
#define COLOR_MAX ((GLint)0xFF)
//#define DIV_COLOR_MAX COLOR_MAX
#define DIV_COLOR_MAX ((GLint)0x100) //fast, but not precise, never reaches 1.0
#elif INTVERTEXCOLOR == GL_SHORT
#define COLOR_MAX ((GLint)0x7FFF)
//#define DIV_COLOR_MAX COLOR_MAX
#define DIV_COLOR_MAX ((GLint)0x8000) //fast, but not precise, never reaches 1.0
#else
#error invalid define.
#endif

color_t AlphaFactorZero( color_t LocalAlpha, color_t OtherAlpha )
{
    return 0;
}

color_t AlphaFactorLocal( color_t LocalAlpha, color_t OtherAlpha )
{
    return LocalAlpha;
}

color_t AlphaFactorOther( color_t LocalAlpha, color_t OtherAlpha )
{
    return OtherAlpha;
}

color_t AlphaFactorOneMinusLocal( color_t LocalAlpha, color_t OtherAlpha )
{
    return COLOR_MAX - LocalAlpha;
}

color_t AlphaFactorOneMinusOther( color_t LocalAlpha, color_t OtherAlpha )
{
    return COLOR_MAX - OtherAlpha;
}

color_t AlphaFactorOne( color_t LocalAlpha, color_t OtherAlpha )
{
    return COLOR_MAX;
}


void FASTCALL ColorFactorZero( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = (GLint)0;
}

void FASTCALL ColorFactorLocal( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = (GLint)ColorComponent[0];
    Result[1] = (GLint)ColorComponent[1];
    Result[2] = (GLint)ColorComponent[2];
}

void FASTCALL ColorFactorOtherAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = (GLint)OtherAlpha[3];
}

void FASTCALL ColorFactorLocalAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = (GLint)ColorComponent[3];
}

void FASTCALL ColorFactorOneMinusLocal( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = COLOR_MAX - (GLint)ColorComponent[0];
    Result[1] = COLOR_MAX - (GLint)ColorComponent[1];
    Result[2] = COLOR_MAX - (GLint)ColorComponent[2];
}

void FASTCALL ColorFactorOneMinusOtherAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = COLOR_MAX - (GLint)OtherAlpha[3];
}

void FASTCALL ColorFactorOneMinusLocalAlpha( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = COLOR_MAX - (GLint)ColorComponent[3];
}

void FASTCALL ColorFactorOne( color_t *Result, color_t *ColorComponent, color_t *OtherAlpha )
{
    Result[0] = Result[1] = Result[2] = COLOR_MAX;
}

// Color functions

void ColorFunctionZero( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
    pC[0] = pC[1] = pC[2] = (GLint)0;
}

void ColorFunctionLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
    pC[0] = (GLint)Local[0];
    pC[1] = (GLint)Local[1];
    pC[2] = (GLint)Local[2];
}

void ColorFunctionLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
    pC[0] = pC[1] = pC[2] = (GLint)Local[3];
}

void ColorFunctionScaleOther( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = (GLint)CFactor[0] * (GLint)Other[0] / DIV_COLOR_MAX;
    pC[1] = (GLint)CFactor[1] * (GLint)Other[1] / DIV_COLOR_MAX;
    pC[2] = (GLint)CFactor[2] * (GLint)Other[2] / DIV_COLOR_MAX;
}

void ColorFunctionScaleOtherAddLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = (GLint)CFactor[0] * (GLint)Other[0] / DIV_COLOR_MAX;
    pC[1] = (GLint)CFactor[1] * (GLint)Other[1] / DIV_COLOR_MAX;
    pC[2] = (GLint)CFactor[2] * (GLint)Other[2] / DIV_COLOR_MAX;
    pC2[0] = (GLint)Local[0];
    pC2[1] = (GLint)Local[1];
    pC2[2] = (GLint)Local[2];
}

void ColorFunctionScaleOtherAddLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = (GLint)CFactor[0] * (GLint)Other[0] / DIV_COLOR_MAX;
    pC[1] = (GLint)CFactor[1] * (GLint)Other[1] / DIV_COLOR_MAX;
    pC[2] = (GLint)CFactor[2] * (GLint)Other[2] / DIV_COLOR_MAX;

    pC2[0] = pC2[1] = pC2[2] = (GLint)Local[3];
}

void ColorFunctionScaleOtherMinusLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = (GLint)CFactor[0] * ((GLint)Other[0] - (GLint)Local[0]) / DIV_COLOR_MAX;
    pC[1] = (GLint)CFactor[1] * ((GLint)Other[1] - (GLint)Local[1]) / DIV_COLOR_MAX;
    pC[2] = (GLint)CFactor[2] * ((GLint)Other[2] - (GLint)Local[2]) / DIV_COLOR_MAX;
}

void ColorFunctionScaleOtherMinusLocalAddLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
    if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
        ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
        (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
    {
        pC[0] = (GLint)Local[0];
        pC[1] = (GLint)Local[1];
        pC[2] = (GLint)Local[2];
    }
    else
    {
		color_t CFactor[4];
        ColorFactorFunc( CFactor, Local, Other );
        pC[0] = (GLint)CFactor[0] * ((GLint)Other[0] - (GLint)Local[0]) / DIV_COLOR_MAX;
        pC[1] = (GLint)CFactor[1] * ((GLint)Other[1] - (GLint)Local[1]) / DIV_COLOR_MAX;
        pC[2] = (GLint)CFactor[2] * ((GLint)Other[2] - (GLint)Local[2]) / DIV_COLOR_MAX;
        pC2[0] = (GLint)Local[0];
        pC2[1] = (GLint)Local[1];
        pC2[2] = (GLint)Local[2];
    }
}

void ColorFunctionScaleOtherMinusLocalAddLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
    if ((( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_ALPHA ) ||
        ( Glide.State.ColorCombineFactor == GR_COMBINE_FACTOR_TEXTURE_RGB )) &&
        (  Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE ) )
    {
        pC[0] = pC[1] = pC[2] = Local[3];
    }
    else
    {
		color_t CFactor[4];
        ColorFactorFunc( CFactor, Local, Other );
        pC[0] = (GLint)CFactor[0] * ((GLint)Other[0] - (GLint)Local[0]) / DIV_COLOR_MAX;
        pC[1] = (GLint)CFactor[1] * ((GLint)Other[1] - (GLint)Local[1]) / DIV_COLOR_MAX;
        pC[2] = (GLint)CFactor[2] * ((GLint)Other[2] - (GLint)Local[2]) / DIV_COLOR_MAX;
        pC2[0] = pC2[1] = pC2[2] = (GLint)Local[3];
    }
}

void ColorFunctionMinusLocalAddLocal( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = (GLint)( COLOR_MAX - (GLint)CFactor[0] ) * (GLint)Local[0] / DIV_COLOR_MAX;
    pC[1] = (GLint)( COLOR_MAX - (GLint)CFactor[1] ) * (GLint)Local[1] / DIV_COLOR_MAX;
    pC[2] = (GLint)( COLOR_MAX - (GLint)CFactor[2] ) * (GLint)Local[2] / DIV_COLOR_MAX;
    pC2[0] = (GLint)Local[0];
    pC2[1] = (GLint)Local[1];
    pC2[2] = (GLint)Local[2];
}

void ColorFunctionMinusLocalAddLocalAlpha( color_t * pC, color_t * pC2, color_t * Local, color_t * Other )
{
	color_t CFactor[4];
    ColorFactorFunc( CFactor, Local, Other );
    pC[0] = (GLint)CFactor[0] * -(GLint)Local[0] / DIV_COLOR_MAX;
    pC[1] = (GLint)CFactor[1] * -(GLint)Local[1] / DIV_COLOR_MAX;
    pC[2] = (GLint)CFactor[2] * -(GLint)Local[2] / DIV_COLOR_MAX;

    pC2[0] = pC2[1] = pC2[2] = (GLint)Local[3];
}


void ColorAlphaCombine(color_t* pC, color_t* pC2, float* z, int n)
{
    color_t Local[4] = {0,0,0,0}, Other[4] = {0,0,0,0};

    memset(pC2, 0, sizeof(color_t)*4*n);

    if ( Glide.CLocal && !Glide.iteratedRGB )
    {
        switch ( Glide.State.ColorCombineLocal )
        {
        case GR_COMBINE_LOCAL_CONSTANT:
            Local[0] = OpenGL.ConstantColor[ 0 ] * COLOR_MAX;
            Local[1] = OpenGL.ConstantColor[ 1 ] * COLOR_MAX;
            Local[2] = OpenGL.ConstantColor[ 2 ] * COLOR_MAX;
            break;
        }
    }

    if ( Glide.COther && !Glide.iteratedRGB )
    {
        switch ( Glide.State.ColorCombineOther )
        {
        case GR_COMBINE_OTHER_CONSTANT:
            Other[0] = OpenGL.ConstantColor[ 0 ] * COLOR_MAX;
            Other[1] = OpenGL.ConstantColor[ 1 ] * COLOR_MAX;
            Other[2] = OpenGL.ConstantColor[ 2 ] * COLOR_MAX;
            break;
        case GR_COMBINE_OTHER_TEXTURE:
            if ( OpenGL.ActiveTMUs )
                Other[0] = Other[1] = Other[2] = COLOR_MAX;
            else
                Other[0] = Other[1] = Other[2] = 0;
            break;
        }
    }

    if ( Glide.ALocal && !Glide.iteratedA )
    {
        switch ( Glide.State.AlphaLocal )
        {
        case GR_COMBINE_LOCAL_CONSTANT:
            Local[3] = OpenGL.ConstantColor[ 3 ] * COLOR_MAX;
            break;
        }
    }

    if ( Glide.AOther && !Glide.iteratedA )
    {
        switch ( Glide.State.AlphaOther )
        {
        case GR_COMBINE_OTHER_CONSTANT:
            Other[3] = OpenGL.ConstantColor[ 3 ] * COLOR_MAX;
            break;
        case GR_COMBINE_OTHER_TEXTURE:
            if ( OpenGL.ActiveTMUs )
                Other[3] = COLOR_MAX;
            else
                Other[3] = 0;
            break;
        }
    }

    for(int i = 0; i < n; ++i)
    {
        #if INTVERTEXCOLOR != GL_UNSIGNED_BYTE
        pC[0] = (pC[0] << 7);
        pC[1] = (pC[1] << 7);
        pC[2] = (pC[2] << 7);
        pC[3] = (pC[3] << 7);
        #endif

        //fast path
        if(Glide.iteratedRGB)
        {
            if(Glide.iteratedA)
            {
                if ( Glide.State.ColorCombineInvert )
                {
                    pC[0] = COLOR_MAX - pC[0];
                    pC[1] = COLOR_MAX - pC[1];
                    pC[2] = COLOR_MAX - pC[2];
                }
                if ( Glide.State.AlphaInvert )
                    pC[3] = COLOR_MAX - pC[3];

                //hack for ChromaKey
                if(Glide.State.ChromaKeyMode)
                    pC[3] = COLOR_MAX;

                pC += 4;
                pC2 += 4;
                z += 4;
                continue;
            }
        }

        if ( Glide.ALocal)
        {
            if(Glide.State.AlphaLocal == GR_COMBINE_LOCAL_ITERATED)
                Local[3] = pC[3];
            else if(Glide.State.AlphaLocal == GR_COMBINE_LOCAL_DEPTH)
                Local[3] = *z * COLOR_MAX;
        }

        if ( Glide.AOther && Glide.State.AlphaOther == GR_COMBINE_OTHER_ITERATED)
            Other[3] = pC[3];

        if ( Glide.CLocal && Glide.State.ColorCombineLocal == GR_COMBINE_LOCAL_ITERATED)
        {
            Local[0] = pC[0];
            Local[1] = pC[1];
            Local[2] = pC[2];
        }

        if ( Glide.COther && Glide.State.ColorCombineOther == GR_COMBINE_OTHER_ITERATED)
        {
            Other[0] = pC[0];
            Other[1] = pC[1];
            Other[2] = pC[2];
        }
        if(!Glide.iteratedRGB)
            ColorFunctionFunc( pC, pC2, Local, Other );

        if(!Glide.iteratedA)
        {
            switch ( Glide.State.AlphaFunction )
            {
            case GR_COMBINE_FUNCTION_ZERO:
                pC[3] = 0;
                break;

            case GR_COMBINE_FUNCTION_LOCAL:
            case GR_COMBINE_FUNCTION_LOCAL_ALPHA:
                pC[3] = Local[3];
                break;

            case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL:
            case GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA:
                pC[3] = (GLint)( COLOR_MAX - AlphaFactorFunc( Local[3], Other[3] ) ) * Local[3] / DIV_COLOR_MAX;
                break;

            case GR_COMBINE_FUNCTION_SCALE_OTHER:
                pC[3] = (GLint)AlphaFactorFunc( Local[3], Other[3] ) * Other[3] / DIV_COLOR_MAX;
                break;

            case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL:
            case GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA:
                pC[3] = (GLint)AlphaFactorFunc( Local[3], Other[3] ) * Other[3] / DIV_COLOR_MAX + Local[3];
                break;

            case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL:
                pC[3] = (GLint)AlphaFactorFunc( Local[3], Other[3] ) * ((GLint)Other[3] - Local[3]) / DIV_COLOR_MAX;
                break;

            case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL:
            case GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA:
                pC[3] = (GLint)AlphaFactorFunc( Local[3], Other[3] ) * ((GLint)Other[3] - Local[3]) / DIV_COLOR_MAX + Local[3];
                break;
            }
        }

        if ( Glide.State.ColorCombineInvert )
        {
            pC[0] = COLOR_MAX - pC[0] - pC2[0];
            pC[1] = COLOR_MAX - pC[1] - pC2[1];
            pC[2] = COLOR_MAX - pC[2] - pC2[2];

            pC2[0] = pC2[1] = pC2[2] = 0;
        }

        if ( Glide.State.AlphaInvert )
        {
            pC[3] = COLOR_MAX - pC[3] - pC2[3];

            pC2[3] = 0;
        }

        //hack for ChromaKey
        if(Glide.State.ChromaKeyMode)
            pC[3] = COLOR_MAX;

        pC += 4;
        pC2 += 4;
        z += 4;
    }//for
    
    //TODO: probably need clamp on final values for substraction overflow.
}

#endif
