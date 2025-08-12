//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                  Glide Texture Functions
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//*               Multiple TMUs by crazii
//**************************************************************

#include "OpenGlide.h"
#include "GLRender.h"
#include "GLExtensions.h"
#include "OGLTables.h"
#include "PGTexture.h"
#include "PGUTexture.h"
#include "OGLShaders.h"

// Functions

//*************************************************
//* Return the lowest start address for texture downloads
//*************************************************
FX_ENTRY FxU32 FX_CALL
grTexMinAddress( GrChipID_t tmu )
{
    static int uma = CFG_GetInt("glide.UMA");

#ifdef GLIDE3
    if(uma)
    {
        return 0;
    }
    else
#endif
    {
        if ( tmu >= OpenGL.MultiTextureTMUs )
        {
            return 0;
        }

        LOGD(DONE|TEXTURE, "grTexMinAddress( %d ) = %d\n", tmu, Textures[tmu]->GetTMUStartAddr());
        return Textures[tmu]->GetTMUStartAddr();
    }
}

//*************************************************
//* Return the highest start address for texture downloads
//*************************************************
FX_ENTRY FxU32 FX_CALL
grTexMaxAddress( GrChipID_t tmu )
{
    static int uma = CFG_GetInt("glide.UMA");

#ifdef GLIDE3
    if(uma)
    {
        if ( tmu >= 1 )
            return 0;

        //return ALIGNUP(TexDB_Instance->GetMemSize() - 1, 32);
        return Textures[tmu]->GetTMUEndAddr();
    }
    else
#endif
    {
        if ( tmu >= OpenGL.MultiTextureTMUs )
            return 0;

        LOGD(DONE|TEXTURE, "grTexMaxAddress( %d ) = %lu\n", tmu, Textures[tmu]->GetTMUEndAddr() );

        return Textures[tmu]->GetTMUEndAddr();
    }
}

//*************************************************
//* Specify the current texture source for rendering
//*************************************************
FX_ENTRY void FX_CALL
grTexSource( GrChipID_t tmu,
             FxU32      startAddress,
             FxU32      evenOdd,
             GrTexInfo  *info )
{

    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

    RenderDrawPrimitives( );

    LOGD(DONE|GLIDE_DEBUG, "grTexSource( %d, %x, %d, --- )\n", tmu, startAddress, evenOdd );

    Textures[tmu]->Source( startAddress, evenOdd, info );
    //this will cause clamp/min/mag ping-pong, MakeReady will be called on Render.
    //TexSourced[tmu] = Textures[tmu]->MakeReady( );

    bool enable = Textures[tmu]->IsValid() &&
        (Glide.State.TextureCombineCFunction[tmu] != GR_COMBINE_FUNCTION_ZERO ||
        Glide.State.TextureCombineAFunction[tmu] != GR_COMBINE_FUNCTION_ZERO);

    Glide.ValidTMUBits[tmu] = enable;
    OpenGL_EnableTMU(tmu, enable);
}

//*************************************************
//* Return the texture memory consumed by a texture
//*************************************************
FX_ENTRY FxU32 FX_CALL
grTexTextureMemRequired( FxU32 dwEvenOdd, GrTexInfo *texInfo )
{

    LOGD(DONE, "grTexTextureMemRequired( %u, --- )\n", dwEvenOdd );


    return PGTexture::TextureMemRequired( dwEvenOdd, texInfo );
}

//*************************************************
//* Return the texture memory consumed by a texture
//*************************************************
FX_ENTRY void FX_CALL
grTexDownloadMipMap( GrChipID_t tmu,
                     FxU32      startAddress,
                     FxU32      evenOdd,
                     GrTexInfo  *info )
{

    LOGD(PARTDONE|TEXTURE, "grTexDownloadMipMap( %d, a=%x, %u, %d %d--- )\n", tmu, startAddress, evenOdd, 
#ifndef GLIDE3
        info->largeLod, info->smallLod
#else
        info->largeLodLog2, info->smallLodLog2
#endif
    );


    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

    RenderDrawPrimitives(); //regression on dadba911ddfb6a8d5d89b39ab933af7d9345eb3d

    //info->smallLod = info->largeLod;
    Textures[tmu]->DownloadMipMap( startAddress, evenOdd, info );
}

//*************************************************
FX_ENTRY void FX_CALL
grTexDownloadMipMapLevel( GrChipID_t        tmu,
                          FxU32             startAddress,
                          GrLOD_t           thisLod,
                          GrLOD_t           largeLod,
                          GrAspectRatio_t   aspectRatio,
                          GrTextureFormat_t format,
                          FxU32             evenOdd,
                          void              *data )
{

    LOGD(PARTDONE|TEXTURE, "grTexDownloadMipMapLevel( %d, a=%x, %d, %d, %d, %d, %d, %lu )\n",
        tmu, startAddress, thisLod, largeLod, aspectRatio, format, evenOdd, data );

    grTexDownloadMipMapLevelPartial(tmu, startAddress, thisLod, largeLod, aspectRatio, format, evenOdd, data,
         0, texInfo[ ASPECT2INDEX(aspectRatio) ][ LOD2INDEX(thisLod) ].height-1);
}

//*************************************************
FX_ENTRY void FX_CALL
grTexDownloadMipMapLevelPartial( GrChipID_t        tmu,
                                 FxU32             startAddress,
                                 GrLOD_t           thisLod,
                                 GrLOD_t           largeLod,
                                 GrAspectRatio_t   aspectRatio,
                                 GrTextureFormat_t format,
                                 FxU32             evenOdd,
                                 void              *data,
                                 int               start,
                                 int               end )
{

    LOGD(PARTDONE|TEXTURE, "grTexDownloadMipMapLevelPartial( %d, a=%x, %d, %d, %d, %d, %d, ---, %d, %d )\n",
        tmu, startAddress, thisLod, largeLod, aspectRatio, format, evenOdd, start, end );


    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

    RenderDrawPrimitives();

    GrTexInfo info;
#ifndef GLIDE3
    info.smallLod    = thisLod;
    info.largeLod    = largeLod;
    info.aspectRatio = aspectRatio;
#else
    info.smallLodLog2    = thisLod;
    info.largeLodLog2    = largeLod;
    info.aspectRatioLog2 = aspectRatio;
#endif
    info.format      = format;
    info.data        = data;

    Textures[tmu]->DownloadMipMapPartial( startAddress, evenOdd, &info, start, end );
}

//*************************************************
//* Set the texture map clamping/wrapping mode
//*************************************************
FX_ENTRY void FX_CALL
grTexClampMode( GrChipID_t tmu,
                GrTextureClampMode_t s_clampmode,
                GrTextureClampMode_t t_clampmode )
{

    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

    if(Glide.State.SClampMode[tmu] == s_clampmode && Glide.State.TClampMode[tmu] == t_clampmode)
        return;

    RenderDrawPrimitives( );

    LOGD(DONE|TEXTURE, "grTexClampMode( %d, %d, %d )\n",
        tmu, s_clampmode, t_clampmode );

    Glide.State.SClampMode[tmu] = s_clampmode;
    Glide.State.TClampMode[tmu] = t_clampmode;

    switch ( s_clampmode )
    {
    case GR_TEXTURECLAMP_CLAMP:     OpenGL.SClampMode[tmu] = GL_CLAMP_TO_EDGE;   break;
    case GR_TEXTURECLAMP_WRAP:      OpenGL.SClampMode[tmu] = GL_REPEAT;  break;
    //case GR_TEXTURECLAMP_MIRROR_EXT:
    default:
        LOGE(TEXTURE|DEFAULT, "unspported clampmode %x\n", s_clampmode);
    }
    switch ( t_clampmode )
    {
    case GR_TEXTURECLAMP_CLAMP:     OpenGL.TClampMode[tmu] = GL_CLAMP_TO_EDGE;   break;
    case GR_TEXTURECLAMP_WRAP:      OpenGL.TClampMode[tmu] = GL_REPEAT;  break;
    //case GR_TEXTURECLAMP_MIRROR_EXT:
    default:
        LOGE(TEXTURE|DEFAULT, "unspported clampmode %x\n", t_clampmode);    
    }

    Textures[tmu]->UpdateSampler();

    LOGD(GLIDE_DEBUG, "grTexClampMode" );
}

//*************************************************
//* Set the texture Min/Mag Filter
//*************************************************
FX_ENTRY void FX_CALL
grTexFilterMode( GrChipID_t tmu,
                 GrTextureFilterMode_t minfilter_mode,
                 GrTextureFilterMode_t magfilter_mode )
{
    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

    if(Glide.State.MinFilterMode[tmu] == minfilter_mode && Glide.State.MagFilterMode[tmu] == magfilter_mode)
        return;

    RenderDrawPrimitives( );

    LOGD(PARTDONE|TEXTURE, "grTexFilterMode( %d, %d, %d )\n",
        tmu, minfilter_mode, magfilter_mode );

    Glide.State.MinFilterMode[tmu] = minfilter_mode;
    Glide.State.MagFilterMode[tmu] = magfilter_mode;

    //now we upload the full mipmaps from the client, so respect the client settings.
    const int use_mipmaps = 1;//CFG_GetInt("texture.GenMipMaps");

    switch ( minfilter_mode )
    {
    case GR_TEXTUREFILTER_POINT_SAMPLED:
        if ( ( Glide.State.MipMapMode[tmu] != GR_MIPMAP_DISABLE ) && 
             ( use_mipmaps ) )
        {
            if ( Glide.State.LodBlend[tmu] )
            {
                OpenGL.MinFilterMode[tmu] = GL_NEAREST_MIPMAP_LINEAR;
            }
            else
            {
                OpenGL.MinFilterMode[tmu] = GL_NEAREST_MIPMAP_NEAREST;
            }
        }
        else
        {
            OpenGL.MinFilterMode[tmu] = GL_NEAREST;
        }
        break;

    case GR_TEXTUREFILTER_BILINEAR:
        if ( ( Glide.State.MipMapMode[tmu] != GR_MIPMAP_DISABLE )  && use_mipmaps )
        {
            if ( Glide.State.LodBlend )
            {
                OpenGL.MinFilterMode[tmu] = GL_LINEAR_MIPMAP_LINEAR;
            }
            else
            {
                OpenGL.MinFilterMode[tmu] = GL_LINEAR_MIPMAP_NEAREST;
            }
        }
        else
        {
            OpenGL.MinFilterMode[tmu] = GL_LINEAR;
        }
        break;
    }
    switch ( magfilter_mode )
    {
    case GR_TEXTUREFILTER_POINT_SAMPLED:    OpenGL.MagFilterMode[tmu] = GL_NEAREST;      break;
    case GR_TEXTUREFILTER_BILINEAR:         OpenGL.MagFilterMode[tmu] = GL_LINEAR;       break;
    }

    Textures[tmu]->UpdateSampler();
    
    LOGD(GLIDE_DEBUG, "grTexFilterMode" );
}

//*************************************************
//* Set the texture MipMap Mode
//*************************************************
FX_ENTRY void FX_CALL
grTexMipMapMode( GrChipID_t     tmu, 
                 GrMipMapMode_t mode,
                 FxBool         lodBlend )
{
    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

    if(Glide.State.MipMapMode[tmu] == mode && Glide.State.LodBlend[tmu] == lodBlend)
        return;

    LOGD(PARTDONE|TEXTURE, "grTexMipMapMode( %d, %d, %d )\n",
        tmu, mode, lodBlend );

    Glide.State.MipMapMode[tmu] = mode;
    Glide.State.LodBlend[tmu] = lodBlend;

    GrTextureFilterMode_t min = Glide.State.MinFilterMode[tmu];
    GrTextureFilterMode_t mag = Glide.State.MagFilterMode[tmu];

    Glide.State.MinFilterMode[tmu] = -1;
    Glide.State.MagFilterMode[tmu] = -1;

    grTexFilterMode( tmu, min, mag );

    LOGD(GLIDE_DEBUG, "grTexMipMapMode" );
}

//*************************************************
//* Returns the memory occupied by a texture
//*************************************************
FX_ENTRY FxU32 FX_CALL
grTexCalcMemRequired( GrLOD_t lodmin, GrLOD_t lodmax,
                      GrAspectRatio_t aspect, GrTextureFormat_t fmt )
{

    LOGD(DONE|TEXTURE, "grTexCalcMemRequired( %d, %d, %d, %d )\n",
        lodmin, lodmax, aspect, fmt );


    static GrTexInfo texInfo;
#ifndef GLIDE3
    texInfo.largeLod    = lodmax;
    texInfo.smallLod    = lodmin;
    texInfo.aspectRatio = aspect;
#else
    texInfo.largeLodLog2    = lodmax;
    texInfo.smallLodLog2    = lodmin;
    texInfo.aspectRatioLog2 = aspect;
#endif
    texInfo.format      = fmt;

    return PGTexture::TextureMemRequired( GR_MIPMAPLEVELMASK_BOTH, &texInfo );
}

//*************************************************
//* Download a subset of an NCC table or color palette
//*************************************************
#ifndef GLIDE3
FX_ENTRY void FX_CALL
grTexDownloadTablePartial( GrChipID_t   tmu,
                           GrTexTable_t type, 
                           void        *data,
                           int          start,
                           int          end )
{

    LOGD(PARTDONE|TEXTURE, "grTexDownloadTablePartial( %d, %d, ---, %d, %d )\n",
        tmu, type, start, end );


    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

    RenderDrawPrimitives( );

    Textures[tmu]->DownloadTable( type, (FxU32*)data, start, end + 1 - start );
}

//*************************************************
//* download an NCC table or color palette
//*************************************************
FX_ENTRY void FX_CALL
grTexDownloadTable( GrChipID_t   tmu,
                    GrTexTable_t type, 
                    void         *data )
{

    LOGD(PARTDONE|TEXTURE, "grTexDownloadTable( %d, %d, --- )\n", tmu, type );


    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

    RenderDrawPrimitives( );

    Textures[tmu]->DownloadTable( type, (FxU32*)data, 0, 256 );
}
#else
FX_ENTRY void FX_CALL
grTexDownloadTablePartial( GrTexTable_t type, 
                           void        *data,
                           int          start,
                           int          end )
{

    LOGD(PARTDONE|TEXTURE, "grTexDownloadTablePartial( %d, ---, %d, %d )\n",
        type, start, end );


    RenderDrawPrimitives( );

    PGTexture::DownloadTable( type, (FxU32*)data, start, end + 1 - start );
}

//*************************************************
//* download an NCC table or color palette
//*************************************************
FX_ENTRY void FX_CALL
grTexDownloadTable( GrTexTable_t type, 
                    void         *data )
{

    LOGD(PARTDONE|TEXTURE, "grTexDownloadTable( %d, --- )\n", type );

    RenderDrawPrimitives( );

    PGTexture::DownloadTable( type, (FxU32*)data, 0, 256 );
}
#endif

//*************************************************
FX_ENTRY void FX_CALL
grTexLodBiasValue( GrChipID_t tmu, float bias )
{

    LOGD(NOTDONE|TEXTURE, "grTexLodBiasValue( %d, %d )\n",
        tmu, bias );


    if ( GLExt._GL_EXT_texture_lod_bias )
    {
        glTexEnvf( GL_TEXTURE_FILTER_CONTROL_EXT, GL_TEXTURE_LOD_BIAS_EXT, bias );
    }
}

//*************************************************
FX_ENTRY void FX_CALL
grTexCombine( GrChipID_t tmu,
              GrCombineFunction_t rgb_function,
              GrCombineFactor_t rgb_factor, 
              GrCombineFunction_t alpha_function,
              GrCombineFactor_t alpha_factor,
              FxBool rgb_invert,
              FxBool alpha_invert )
{

    LOGD(PARTDONE|COMBINE|TEXTURE, "grTexCombine( %d, %d, %d, %d, %d, %d, %d )\n",
        tmu, rgb_function, rgb_factor, alpha_function, alpha_factor, 
        rgb_invert, alpha_invert );

    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

    RenderDrawPrimitives( );

    Glide.State.TextureCombineCFunction[tmu] = rgb_function;
    Glide.State.TextureCombineCFactor[tmu]   = rgb_factor;
    Glide.State.TextureCombineAFunction[tmu] = alpha_function;
    Glide.State.TextureCombineAFactor[tmu]   = alpha_factor;
    Glide.State.TextureCombineRGBInvert[tmu] = rgb_invert;
    Glide.State.TextureCombineAInvert[tmu]   = alpha_invert;

    bool valid_combine = ( rgb_function != GR_COMBINE_FUNCTION_ZERO || alpha_function != GR_COMBINE_FUNCTION_ZERO );
    Glide.ValidTMUBits[tmu] = Textures[tmu]->IsValid() && valid_combine;
    
    //some clients may only use tmu 1 with tmu 0 invalid (no sourced) on some senarios (i.e.quake2 menu), remove valid flag or tmu1 will be disabled (cascade)
    OpenGL_EnableTMU_Combine(tmu, valid_combine);

    OGLShaders_UpdateUniform(SU_TEXCOMBINE, tmu);
}

//*************************************************
#ifndef GLIDE3
FX_ENTRY void FX_CALL
grTexNCCTable( GrChipID_t tmu, GrNCCTable_t NCCTable )
{

    LOGD(DONE|TEXTURE, "grTexNCCTable( %d, %u )\n", tmu, NCCTable );


    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

	Textures[tmu]->NCCTable( NCCTable );
}
#else
FX_ENTRY void FX_CALL
grTexNCCTable( GrNCCTable_t NCCTable )
{

    LOGD(DONE|TEXTURE, "grTexNCCTable( %u )\n", NCCTable );

	PGTexture::NCCTable( NCCTable );
}
#endif

//*************************************************
FX_ENTRY void FX_CALL 
grTexDetailControl( GrChipID_t tmu,
                    int lod_bias,
                    FxU8 detail_scale,
                    float detail_max )
{

    LOGD(NOTDONE|TEXTURE, "grTexDetailControl( %d, %d, %d, %-4.2f )\n",
        tmu, lod_bias, detail_scale, detail_max );

}

//*************************************************
FX_ENTRY void FX_CALL 
grTexMultibase( GrChipID_t tmu,
                FxBool     enable )
{

    LOGD(NOTDONE|TEXTURE, "grTexMultibase( %d, %d )\n", tmu, enable );

    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }
}

//*************************************************
FX_ENTRY void FX_CALL
grTexMultibaseAddress( GrChipID_t       tmu,
                       GrTexBaseRange_t range,
                       FxU32            startAddress,
                       FxU32            evenOdd,
                       GrTexInfo        *info )
{

    LOGD(NOTDONE|TEXTURE, "grTexMultibaseAddress( %d, %d, %lu, %lu, --- )\n",
        tmu, range, startAddress, evenOdd );

}

//*************************************************
FX_ENTRY void FX_CALL
grTexCombineFunction( GrChipID_t tmu, GrTextureCombineFnc_t func )
{

    LOGD(PARTDONE|COMBINE, "grTexCombineFunction( %d, %d )\n", tmu, func );

    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

	switch ( func )
    {
    case GR_TEXTURECOMBINE_ZERO:            // 0x00 per component
        grTexCombine( tmu, GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_ZERO,
            GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_ZERO, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_DECAL:           // Clocal decal texture
        grTexCombine( tmu, GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE,
            GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_OTHER:           // Cother pass through
        grTexCombine( tmu, GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE,
            GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_ADD:             // Cother + Clocal additive texture
        grTexCombine( tmu, GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL, GR_COMBINE_FACTOR_ONE,
            GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL, GR_COMBINE_FACTOR_ONE, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_MULTIPLY:        // Cother * Clocal modulated texture
        grTexCombine( tmu, GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL,
            GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_SUBTRACT:        // Cother � Clocal subtractive texture
        grTexCombine( tmu, GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL, GR_COMBINE_FACTOR_ONE,
            GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL, GR_COMBINE_FACTOR_ONE, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_ONE:             // 255 0xFF per component
        grTexCombine( tmu, GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_ZERO,
            GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_ZERO, FXTRUE, FXTRUE );
        break;

//  case GR_TEXTURECOMBINE_DETAIL:          // blend (Cother, Clocal) detail textures with detail on selected TMU
//  case GR_TEXTURECOMBINE_DETAIL_OTHER:    // blend (Cother, Clocal) detail textures with detail on neighboring TMU
//  case GR_TEXTURECOMBINE_TRILINEAR_ODD:   // blend (Cother, Clocal) LOD blended textures with odd levels on selected TMU
//  case GR_TEXTURECOMBINE_TRILINEAR_EVEN:  // blend (Cother, Clocal) LOD blended textures with even levels on selected TMU
//      break;
    }
}

#ifndef GLIDE3

//*************************************************
//* Return the amount of unallocated texture memory on a Texture Mapping Unit
//*************************************************
FX_ENTRY FxU32 FX_CALL 
guTexMemQueryAvail( GrChipID_t tmu )
{

    LOGD(PARTDONE|TEXTURE, "guTexMemQueryAvail( %d ) = %u\n", tmu, UTextures.MemQueryAvail( tmu ) );

    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return 0;
    }

    return UTextures.MemQueryAvail( tmu );
}

//*************************************************
FX_ENTRY void FX_CALL
guTexCombineFunction( GrChipID_t tmu, GrTextureCombineFnc_t func )
{

    LOGD(PARTDONE|COMBINE|TEXTURE, "guTexCombineFunction( %d, %d )\n", tmu, func );

    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return;
    }

    switch ( func )
    {
    case GR_TEXTURECOMBINE_ZERO:            // 0x00 per component
        grTexCombine( tmu, GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_ZERO,
            GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_ZERO, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_DECAL:           // Clocal decal texture
        grTexCombine( tmu, GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE,
            GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_OTHER:           // Cother pass through
        grTexCombine( tmu, GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE,
            GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_ADD:             // Cother + Clocal additive texture
        grTexCombine( tmu, GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL, GR_COMBINE_FACTOR_ONE,
            GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL, GR_COMBINE_FACTOR_ONE, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_MULTIPLY:        // Cother * Clocal modulated texture
        grTexCombine( tmu, GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL,
            GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_SUBTRACT:        // Cother � Clocal subtractive texture
        grTexCombine( tmu, GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL, GR_COMBINE_FACTOR_ONE,
            GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL, GR_COMBINE_FACTOR_ONE, FXFALSE, FXFALSE );
        break;

    case GR_TEXTURECOMBINE_ONE:             // 255 0xFF per component
        grTexCombine( tmu, GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_ZERO,
            GR_COMBINE_FUNCTION_ZERO, GR_COMBINE_FACTOR_ZERO, FXTRUE, FXTRUE );
        break;

//  case GR_TEXTURECOMBINE_DETAIL:          // blend (Cother, Clocal) detail textures with detail on selected TMU
//  case GR_TEXTURECOMBINE_DETAIL_OTHER:    // blend (Cother, Clocal) detail textures with detail on neighboring TMU
//  case GR_TEXTURECOMBINE_TRILINEAR_ODD:   // blend (Cother, Clocal) LOD blended textures with odd levels on selected TMU
//  case GR_TEXTURECOMBINE_TRILINEAR_EVEN:  // blend (Cother, Clocal) LOD blended textures with even levels on selected TMU
//      break;
    }
}

//*************************************************
FX_ENTRY GrMipMapId_t FX_CALL 
guTexGetCurrentMipMap( GrChipID_t tmu )
{

    LOGD(DONE|TEXTURE, "guTexGetCurrentMipMap( %d ) = %d\n", tmu, UTextures.GetCurrentMipMap( tmu ) );

    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return GR_NULL_MIPMAP_HANDLE;
    }

    return UTextures.GetCurrentMipMap( tmu );
}

//*************************************************
FX_ENTRY FxBool FX_CALL 
guTexChangeAttributes( GrMipMapId_t mmid,
                       int width, int height,
                       GrTextureFormat_t fmt,
                       GrMipMapMode_t mm_mode,
                       GrLOD_t smallest_lod, GrLOD_t largest_lod,
                       GrAspectRatio_t aspect,
                       GrTextureClampMode_t s_clamp_mode,
                       GrTextureClampMode_t t_clamp_mode,
                       GrTextureFilterMode_t minFilterMode,
                       GrTextureFilterMode_t magFilterMode )
{

    LOGD(DONE|TEXTURE, "guTexChangeAttributes( %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d )\n",
        mmid, width, height, fmt, mm_mode, smallest_lod, largest_lod, aspect,
        s_clamp_mode, t_clamp_mode, minFilterMode, magFilterMode );


    return UTextures.ChangeAttributes( mmid, width, height, fmt, mm_mode,
        smallest_lod, largest_lod, aspect, s_clamp_mode, t_clamp_mode, 
        minFilterMode, magFilterMode );
}

//*************************************************
FX_ENTRY GrMipMapInfo * FX_CALL 
guTexGetMipMapInfo( GrMipMapId_t mmid )
{

    LOGD(DONE|TEXTURE, "guTexGetMipMapInfo( ) = 0x%p\n" );


    return UTextures.GetMipMapInfo( mmid );
}

//*************************************************
FX_ENTRY void FX_CALL 
guTexMemReset( void )
{

    LOGD(PARTDONE, "guTexMemReset( )\n" );

    UTextures.MemReset( );
    //TDB->Clear( );
}

//*************************************************
FX_ENTRY void FX_CALL 
guTexDownloadMipMapLevel( GrMipMapId_t mmid, GrLOD_t lod, const void **src )
{

    LOGD(DONE|TEXTURE, "guTexDownloadMipMapLevel( %d, %d, 0x%p )\n", mmid, lod, src );


    UTextures.DownloadMipMapLevel( mmid, lod, src );
}

//*************************************************
FX_ENTRY void FX_CALL 
guTexDownloadMipMap( GrMipMapId_t mmid, const void *src, const GuNccTable *table )
{

    LOGD(DONE|TEXTURE, "guTexDownloadMipMap( %d, 0x%p, 0x%p )\n", mmid, src, table );


    UTextures.DownloadMipMap( mmid, src, table );
}

//*************************************************
FX_ENTRY GrMipMapId_t FX_CALL 
guTexAllocateMemory( GrChipID_t tmu,
                     FxU8 odd_even_mask,
                     int width, int height,
                     GrTextureFormat_t fmt,
                     GrMipMapMode_t mm_mode,
                     GrLOD_t smallest_lod, GrLOD_t largest_lod,
                     GrAspectRatio_t aspect,
                     GrTextureClampMode_t s_clamp_mode,
                     GrTextureClampMode_t t_clamp_mode,
                     GrTextureFilterMode_t minfilter_mode,
                     GrTextureFilterMode_t magfilter_mode,
                     float lod_bias,
                     FxBool trilinear )
{

    LOGD(DONE|TEXTURE, "guTexAllocateMemory( %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d )\n",
        tmu, odd_even_mask, width, height, fmt, mm_mode, smallest_lod, largest_lod, aspect,
        s_clamp_mode, t_clamp_mode, minfilter_mode, magfilter_mode, lod_bias, trilinear );

    if ( tmu >= OpenGL.MultiTextureTMUs )
    {
        return GR_NULL_MIPMAP_HANDLE;
    }

    return UTextures.AllocateMemory( tmu, odd_even_mask, width, height, fmt, mm_mode,
        smallest_lod, largest_lod, aspect, s_clamp_mode, t_clamp_mode,
        minfilter_mode, magfilter_mode, lod_bias, trilinear );
}

//*************************************************
FX_ENTRY void FX_CALL 
guTexSource( GrMipMapId_t id )
{

    LOGD(DONE|TEXTURE, "guTexSource( %d )\n", id );


    RenderDrawPrimitives( );

    UTextures.Source( id );
}

//*************************************************
FX_ENTRY FxU16 * FX_CALL
guTexCreateColorMipMap( void )
{

    LOGD(NOTDONE|TEXTURE, "guTexCreateColorMipMap( ) = NULL\n" );


    return NULL;
}

#endif