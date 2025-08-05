
#ifndef __TEXTURE_CONVERSION_H__
#define __TEXTURE_CONVERSION_H__

#include "OpenGlide.h"

void Convert565to8888( const FxU16 *Src, FxU32 *Dst, FxU32 Pixels ); //convert 565 to ABGR (GL_RGBA)
void Convert565Kto8888( const FxU16 *Src, FxU16 key, FxU32 *Dst, FxU32 Pixels );
void Convert565to5551( const FxU32 *Src, FxU32 *Dst, int Pixels );
void Convert5551to565( const FxU32 *Src, FxU32 *Dst, int Pixels );
void Convert8888to565( const FxU32 *SrcARGB, FxU16 *Dst, FxU32 Pixels ); //convert ARGB (GL_BGRA) to 565
void Convert4444to4444special( const FxU32 *Src, FxU32 *Dst, int Pixels ); //convert A4R4B4A4 to R4G4B4A4
void Convert1555to5551( const FxU32 *Src, FxU32 *Dst, int Pixels );
void ConvertA8toAP88( const FxU8 *Src, FxU16 *Dst, FxU32 Pixels );
void ConvertAI44toAP88( const FxU8 *Src, FxU16 *Dst, FxU32 Pixels );
void Convert8332to8888( const FxU16 *Src, FxU32 *Dst, FxU32 Pixels );
void ConvertP8to8888( const FxU8 *Src, FxU32 *Dst, FxU32 Pixels, FxU32 *palette );
void ConvertAP88to8888( const FxU16 *Src, FxU32 *Dst, FxU32 Pixels, FxU32 *palette );
void ConvertYIQto8888( const FxU8 *in, FxU32 *out, FxU32 Pixels, GuNccTable *ncc );
void ConvertAYIQto8888( const FxU16 *in, FxU32 *out, FxU32 Pixels, GuNccTable *ncc );
void SplitAP88( const FxU16 *ap88, FxU8 *index, FxU8 *alpha, FxU32 pixels );

#endif
