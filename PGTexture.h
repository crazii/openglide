//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                PGTexture Class Definition
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//*               Multiple TMUs by crazii
//**************************************************************

#ifndef __PGTEXTURE_H__
#define __PGTEXTURE_H__

#include "sdk2_glide.h"
#include "TexDB.h"
#include "openglide_config.h" //make this header self contained.
#include "OGLTables.h"
#include "GLExtensions.h"

class PGTexture  
{
public:
    #ifdef GLIDE3
    static
    #endif
	void NCCTable( GrNCCTable_t tab );

    static FxU32 LodOffset( FxU32 evenOdd, GrLOD_t thisLod, GrTexInfo *info );
    void ChromakeyMode( GrChromakeyMode_t mode );
    void ChromakeyValue( GrColor_t valueARGB );
    void Clear( void );
    static FxU32 TextureMemRequiredImpl( FxU32 evenOdd, GrTexInfo *info );
    bool MakeReady( void );

    #ifdef GLIDE3
    static
    #endif
    void DownloadTable( GrTexTable_t type, FxU32 *data, int first, int count );

    void Source( FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info );
    void DownloadMipMap( FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info );
    void DownloadMipMapPartial( FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info, int start, int end );
    void ApplyClampFilterChanges(); //apply Glide state changes to current texture,
    void InitSampler();
    void DeinitSampler();
    void UpdateSamplerImpl();

    static inline FxU32 MipMapMemRequired( GrLOD_t lod, GrAspectRatio_t aspectRatio, 
                                    GrTextureFormat_t format )
    {
        //
        // If the format is one of these:
        // GR_TEXFMT_RGB_332, GR_TEXFMT_YIQ_422, GR_TEXFMT_ALPHA_8
        // GR_TEXFMT_INTENSITY_8, GR_TEXFMT_ALPHA_INTENSITY_44, GR_TEXFMT_P_8
        // Reduces the size by 2
        //
        //nSquareTexLod is already aligned to 8
        //LOGD(TEXTURE, "MipMapMemRequired: l=%x a=%d, f=%x, sz=%x\n", lod, aspectRatio, format, nSquareLod[ (GrTextureFormat_t)(char)format+1][ ASPECT2INDEX(aspectRatio) ][ LOD2INDEX(lod) ]);
        return nSquareLod[ (GrTextureFormat_t)(char)format  + 1 ][ ASPECT2INDEX(aspectRatio) ][ LOD2INDEX(lod) ];
    }
    static inline FxU32 TextureMemRequired( FxU32 evenOdd, GrTexInfo *info )
    {

        if(evenOdd == (GR_MIPMAPLEVELMASK_EVEN|GR_MIPMAPLEVELMASK_ODD))
        {
        #ifdef GLIDE3
            //LOGD(TEXTURE, "TextureMemRequired: l=%x s=%x a=%d, f=%x, sz=%x\n", 
            //    info->largeLodLog2, info->smallLodLog2, info->aspectRatioLog2, (GrTextureFormat_t)(char)info->format, 
            //    nSquareTexLod[ (GrTextureFormat_t)(char)info->format+1][ ASPECT2INDEX(info->aspectRatioLog2) ][ LOD2INDEX(info->largeLodLog2) ][ LOD2INDEX(info->smallLodLog2) ]);
            return nSquareTexLod[ (GrTextureFormat_t)(char)info->format + 1 ][ ASPECT2INDEX(info->aspectRatioLog2) ][ LOD2INDEX(info->largeLodLog2) ][ LOD2INDEX(info->smallLodLog2) ];
        #else
            return nSquareTexLod[ (GrTextureFormat_t)(char)info->format + 1 ][ ASPECT2INDEX(info->aspectRatio) ][ LOD2INDEX(info->largeLod) ][ LOD2INDEX(info->smallLod) ];
        #endif
        }
        return TextureMemRequiredImpl(evenOdd, info);
    }

    inline void GetAspect( float *hAspect, float *wAspect )
    {
        *hAspect = m_hAspect;
        *wAspect = m_wAspect;
    }
    inline void GetTexelSize(float* xsize, float* ysize) //get texel size (1/texturesize) for shader
    {
        #ifdef GLIDE3
        //LOGD(DEFAULT, "texel size: %x %x\n", m_info.aspectRatioLog2, m_info.largeLodLog2);
        *xsize = texInfo[ ASPECT2INDEX(m_info.aspectRatioLog2) ][ LOD2INDEX(m_info.largeLodLog2) ].inv_width;
        *ysize = texInfo[ ASPECT2INDEX(m_info.aspectRatioLog2) ][ LOD2INDEX(m_info.largeLodLog2) ].inv_height;
        #else
        *xsize = texInfo[ ASPECT2INDEX(m_info.aspectRatio) ][ LOD2INDEX(m_info.largeLod) ].inv_width;
        *ysize = texInfo[ ASPECT2INDEX(m_info.aspectRatio) ][ LOD2INDEX(m_info.largeLod) ].inv_height;
        #endif
    }
    inline FxU32 GetTMUStartAddr() const {return m_tmu_startaddr;}
    inline FxU32 GetTMUEndAddr() const {return m_tmu_endaddr;}
    inline FxU32 GetTMUCap() const {return m_tmu_endaddr - m_tmu_startaddr;}
    inline bool IsValid() const {return m_valid;}
    inline bool IsReady() const {return TexDB_TMU[m_tmu] != NULL && TexDB_TMU[m_tmu]->mip_dirty_mask == 0;}
    inline void Reapply() {if(!IsReady()) return; TexDB_TMU[m_tmu] = NULL; MakeReady();}
    inline void Reset() {TexDB_TMU[m_tmu] = NULL; m_valid = false;}
    inline void OverrideAspect(bool _override, float w = 0.0f, float h = 0.0f)
    {
        if(_override)
        {
            m_wAspectBackup = m_wAspect;
            m_hAspectBackup = m_hAspect;
            m_wAspect = w;
            m_hAspect = h;
        }
        else
        {
            m_wAspect = m_wAspectBackup;
            m_hAspect = m_hAspectBackup;
        }
    }
    inline void UpdateSampler() {if(GLExt._GL_ARB_sampler_objects) UpdateSamplerImpl();}

    PGTexture( GrChipID_t tmu, TexDB* db );
    virtual ~PGTexture();

    //Debug
    int Num_565_Tex;
    int Num_1555_Tex;
    int Num_4444_Tex;
    int Num_332_Tex;
    int Num_8332_Tex;
    int Num_Alpha_Tex;
    int Num_AlphaIntensity88_Tex;
    int Num_AlphaIntensity44_Tex;
    int Num_AlphaPalette_Tex;
    int Num_Palette_Tex;
    int Num_Intensity_Tex;
    int Num_YIQ_Tex;
    int Num_AYIQ_Tex;
    int Num_Other_Tex;

protected:
    void UpdateTableHash( GrTexTable_t type );

    struct TexValues
    {
        GrLOD_t lod;
        FxU32 width;
        FxU32 height;
        FxU32 nPixels;
    };
    inline void GetTexValues( TexValues *tval );

    GrChipID_t      m_tmu;
    TexDB *         m_db; //not owner
    FxU32           m_chromakey_mask; //0xFFFFFFFF if enabled, otherwise 0
    FxU32           m_chromakey_value_8888_argb;
    FxU16           m_chromakey_value_565;
    float           m_wAspect;
    float           m_hAspect;
    float           m_wAspectBackup;
    float           m_hAspectBackup;

    bool            m_valid;
    FxU32           m_startAddress;
    FxU32           m_evenOdd;
    GrTexInfo       m_info;
    FxU32           m_size;
    FxU32           m_tmu_startaddr;
    FxU32           m_tmu_endaddr;

    //sampler data
    struct Sampler
    {
        GLenum gl_sclamp;
        GLenum gl_tclamp;
        GLenum gl_minfilter;
        GLenum gl_magfilter;
        GLuint glsampler;
    }m_sampler;

#ifndef GLIDE3
    bool            m_table_dirty[3];
    FxU32           m_table_hash[3];
    FxU32           m_palette[ 256 ];
    GrNCCTable_t    m_ncc_select;
    GuNccTable      m_ncc[2];
#else
    static bool            m_table_dirty[3];
    static FxU32           m_table_hash[3];
    static FxU32           m_palette[ 256 ];
    static GrNCCTable_t    m_ncc_select;
    static GuNccTable      m_ncc[2];
#endif
    static FxU32    m_tex_temp[ 2048 * 2048 ];
};

extern PGTexture *Textures[OG_NUM_TMU];

#endif
