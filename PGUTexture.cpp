//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*           implementation of the PGUexture class
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************


#include "OpenGlide.h"
#include "PGTexture.h"
#include "PGUTexture.h"


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

PGUTexture::PGUTexture( void )
{
    for ( int i = 0; i < MAX_MM; i++ )
    {
        mm_info[ i ].valid = false;
    }

    for(int j = 0; j < OPENGLIDE_NUM_TMU; ++j)
    {
        m_free_mem[j] = 0;
        m_current_id[j] = GR_NULL_MIPMAP_HANDLE;
    }
    m_free_id = 0;
}

PGUTexture::~PGUTexture( void )
{
}

GrMipMapId_t PGUTexture::AllocateMemory( GrChipID_t tmu, FxU8 odd_even_mask, 
                                         int width, int height,
                                         GrTextureFormat_t fmt, GrMipMapMode_t mm_mode,
                                         GrLOD_t smallest_lod, GrLOD_t largest_lod, 
                                         GrAspectRatio_t aspect,
                                         GrTextureClampMode_t s_clamp_mode, 
                                         GrTextureClampMode_t t_clamp_mode,
                                         GrTextureFilterMode_t minfilter_mode, 
                                         GrTextureFilterMode_t magfilter_mode,
                                         float lod_bias, FxBool trilinear )
{
    FxU32   size = 0;
    GrLOD_t lod;

    for ( lod = largest_lod; lod <= smallest_lod; lod++ )
    {
        size += PGTexture::MipMapMemRequired( lod, aspect, fmt );
    }

    size = ((size + 7) & ~7);

    LOGD(UTEX, "Allocate id = %d size = %d\n", m_free_id, size );

    if ( ( m_free_id >= MAX_MM ) || 
         ( ( m_free_mem[tmu] + size ) >= Textures[tmu]->GetTMUCap() ) )
    {
        LOGD(UTEX,"Allocation failed\n");
        return GR_NULL_MIPMAP_HANDLE;
    }

    mm_info[ m_free_id ].odd_even_mask  = odd_even_mask;
    mm_info[ m_free_id ].width          = width;
    mm_info[ m_free_id ].height         = height;
    mm_info[ m_free_id ].format         = fmt;
    mm_info[ m_free_id ].mipmap_mode    = mm_mode;
    mm_info[ m_free_id ].lod_min        = smallest_lod;
    mm_info[ m_free_id ].lod_max        = largest_lod;
    mm_info[ m_free_id ].aspect_ratio   = aspect;
    mm_info[ m_free_id ].s_clamp_mode   = s_clamp_mode;
    mm_info[ m_free_id ].t_clamp_mode   = t_clamp_mode;
    mm_info[ m_free_id ].minfilter_mode = minfilter_mode;
    mm_info[ m_free_id ].magfilter_mode = magfilter_mode;
    //mm_info[ m_free_id ].lod_bias       = lod_bias;
    mm_info[ m_free_id ].tmu = tmu;
    mm_info[ m_free_id ].trilinear      = trilinear;
    mm_info[ m_free_id ].valid          = FXTRUE;

    mm_start[ m_free_id ] = m_free_mem[tmu];
    mm_end[ m_free_id ] = mm_start[ m_free_id ] + size;

    m_free_mem[tmu] += size;

    return m_free_id++;
}

void PGUTexture::DownloadMipMap( GrMipMapId_t mmid, const void *src, const GuNccTable *table )
{
    LOGD(UTEX, "Download id = %d ", mmid);

    if ( ( mmid >=0 ) && ( mmid < MAX_MM ) && ( mm_info[ mmid ].valid ) )
    {
        GrTexInfo info;

        info.aspectRatio = mm_info[ mmid ].aspect_ratio;
        info.format      = mm_info[ mmid ].format;
        info.largeLod    = mm_info[ mmid ].lod_max;
        info.smallLod    = mm_info[ mmid ].lod_min;
        info.data        = (void *)src;
        if(LOGC_ENABLED(UTEX) && LOGP_ENABLED('D'))
        {
            FxU32 size = 0;

            for ( GrLOD_t lod = info.largeLod; lod <= info.smallLod; lod++ )
            {
                size += PGTexture::MipMapMemRequired( lod, info.aspectRatio, info.format );
            }

            LOGD(UTEX,  "size = %d\n", size );
        }

        GrChipID_t tmu = mm_info[mmid].tmu;
        grTexDownloadMipMap( tmu, mm_start[ mmid ] + Textures[tmu]->GetTMUStartAddr(), mm_info[ mmid ].odd_even_mask, &info );
    }
    else
    {
        LOGD(UTEX,  "failed\n" );
    }
}

void PGUTexture::DownloadMipMapLevel( GrMipMapId_t mmid, GrLOD_t lod, const void **src )
{
    LOGD(UTEX, "DownloadMipMapLevel.\n");
    if ( !(( mmid >=0 ) && ( mmid < MAX_MM ) && ( mm_info[ mmid ].valid ) && src) )
    {
        LOGD(UTEX, "invalid paramters.\n");
        return;
    }

    FxU32 w = mm_info[ mmid ].width;
    FxU32 h = mm_info[ mmid ].height;
    w = max(w>>lod, 1);
    h = max(h>>lod, 1);

    FxU32 size = grTexCalcMemRequired(lod, 0, mm_info[ mmid ].aspect_ratio, mm_info[ mmid ].format);
    if(size == 0 || size > w*h*4)
    {
        LOGD(UTEX, "error on get mip level mem size.\n");
        return;
    }
    
    char* linear = new char[size];
    int row = size / h;

    for(FxU32 i = 0; i < h; ++i)
        memcpy(linear+row*i, src[i], row);

    GrChipID_t tmu = mm_info[mmid].tmu;
    grTexDownloadMipMapLevel(tmu, mm_start[ mmid ] + Textures[tmu]->GetTMUStartAddr(), 
        lod, mm_info[ mmid ].lod_max, mm_info[mmid].aspect_ratio, mm_info[ mmid ].format, mm_info[ mmid ].odd_even_mask, linear);
    delete[] linear;
}

void PGUTexture::MemReset( void )
{
    LOGD(UTEX, "Reset\n");

    for(GrMipMapId_t id = 0; id < m_free_id; ++id)
    {
        GrChipID_t tmu = mm_info[id].tmu;
        FxU32 tmu_addr = Textures[tmu]->GetTMUStartAddr();
        TexDB_Instance->WipeRange(tmu_addr+mm_start[id], tmu_addr+mm_end[id]);
    }

    for ( int i = 0; i < MAX_MM; i++ )
    {
        mm_info[ i ].valid = false;
    }

    for(int j = 0; j < OPENGLIDE_NUM_TMU; ++j)
    {
        m_free_mem[j] = 0;
        m_current_id[j] = GR_NULL_MIPMAP_HANDLE;
    }
    m_free_id = 0;
}

void PGUTexture::Source( GrMipMapId_t id )
{
    if ( ( id >=0 ) && ( id < MAX_MM ) && ( mm_info[ id ].valid ) )
    {
        GrTexInfo info;

        GrChipID_t tmu = mm_info[ id ].tmu;
        info.aspectRatio = mm_info[ id ].aspect_ratio;
        info.format      = mm_info[ id ].format;
        info.largeLod    = mm_info[ id ].lod_max;
        info.smallLod    = mm_info[ id ].lod_min;

        grTexSource( tmu, mm_start[ id ] + Textures[tmu]->GetTMUStartAddr(), mm_info[ id ].odd_even_mask, &info );
        grTexFilterMode( tmu, mm_info[ id ].minfilter_mode, mm_info[ id ].magfilter_mode );
        grTexMipMapMode( tmu, mm_info[ id ].mipmap_mode, mm_info[ id ].trilinear );
        grTexClampMode( tmu, mm_info[ id ].s_clamp_mode, mm_info[ id ].t_clamp_mode );
        //grTexLodBiasValue( 0, mm_info[ id ].lod_bias );

        m_current_id[tmu] = id;
    }
    else
    {
        LOGD(UTEX, "TexSourcefailed\n" );
    }
}

GrMipMapInfo *PGUTexture::GetMipMapInfo( GrMipMapId_t mmid )
{
    return ( ( mmid >= 0 ) && ( mmid < MAX_MM ) && 
             ( mm_info[mmid].valid ) ? &( mm_info[ mmid ] ) : NULL );
}

FxBool PGUTexture::ChangeAttributes( GrMipMapId_t mmid, int width, int height, 
                                     GrTextureFormat_t fmt, GrMipMapMode_t mm_mode, 
                                     GrLOD_t smallest_lod, GrLOD_t largest_lod, 
                                     GrAspectRatio_t aspect, GrTextureClampMode_t s_clamp_mode, 
                                     GrTextureClampMode_t t_clamp_mode, 
                                     GrTextureFilterMode_t minFilterMode, 
                                     GrTextureFilterMode_t magFilterMode )
{
    LOGD(UTEX, "ChangeAttributes.\n");
    if ( !(( mmid >=0 ) && ( mmid < MAX_MM ) && ( mm_info[ mmid ].valid )) )
    {
        LOGD(UTEX, "invalid paramters.\n");
        return FXFALSE;
    }
    //don't support width/height/fmt/changes
    if(mm_info[mmid].format != fmt || mm_info[mmid].width != width || mm_info[mmid].height != height)
        return FXFALSE;
    if(mm_info[mmid].lod_min != smallest_lod || mm_info[mmid].lod_max != largest_lod || mm_info[mmid].mipmap_mode != mm_mode )
        return FXFALSE;

    TexDB_InfoVisitor v;
    TexDB_FilterClampChanger m;
    v.tmu = mm_info[mmid].tmu;
    v.info.largeLod = mm_info[mmid].lod_max;
    v.info.smallLod = mm_info[mmid].lod_min;
    v.info.aspectRatio = mm_info[mmid].aspect_ratio;
    v.info.format = mm_info[mmid].format;
    v.start_addr = mm_start[mmid] + Textures[v.tmu]->GetTMUStartAddr();
    v.end_addr = mm_end[mmid] + Textures[v.tmu]->GetTMUStartAddr();
    v.impl = &m;
    //TexDB_Instance->VisitRecords(&v);
    const TexDB::Record* r = TexDB_Instance->Find(v.start_addr);
    if(!r)
        return FALSE;

    v.prepare();
    bool result = v.visit(r);
    v.endvisit();
    return result;
}

GrMipMapId_t PGUTexture::GetCurrentMipMap( GrChipID_t tmu )
{
    return m_current_id[tmu];
}

FxU32 PGUTexture::MemQueryAvail( GrChipID_t tmu )
{
    return Textures[tmu]->GetTMUCap() - m_free_mem[tmu];
}
