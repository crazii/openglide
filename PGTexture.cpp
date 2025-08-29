//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*           implementation of the PGTexture class
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//*               Multiple TMUs by crazii
//**************************************************************

#include "OpenGlide.h"
#include "PGTexture.h"
#include "GLExtensions.h"
#include "FormatConversion.h"
#include "comppb.h" //TODO: license issue (GPL vs LGPL) (https://3dfx.retropc.se/reference.html)
#ifndef _MSC_VER
#undef min
#undef max
#endif
#include <map>
#include <utility>

using namespace std;

#define OGL_LOAD_CREATE_TEXTURE( compnum, compformat, comptype, texdata )   \
    {                                                                       \
        glTexImage2D( GL_TEXTURE_2D, texVals.lod, compnum,                  \
                    texVals.width, texVals.height,                          \
                    0, compformat, comptype, texdata );                     \
        if(auto_mipmap && !GLExt._GL_SGIS_generate_mipmap)                  \
            gluBuild2DMipmaps( GL_TEXTURE_2D, compnum,                      \
                               texVals.width, texVals.height,               \
                               compformat, comptype, texdata );             \
    }


#ifdef GLIDE3 

//dirty hack. note glide2 largeLod=0, glide3 smallLodLog2=0, its reversed, need reverse for loop iteration and all tables.
#define largeLod largeLodLog2
#define smallLod smallLodLog2
#define aspectRatio aspectRatioLog2
#define MAKE_DIRTY_MASK(smalllod, largelod) ((1<<((largelod)+1))-1) & ~((1<<(smalllod))-1)

bool            PGTexture::m_table_dirty[3];
FxU32           PGTexture::m_table_hash[3];
FxU32           PGTexture::m_palette[ 256 ];
GrNCCTable_t    PGTexture::m_ncc_select;
GuNccTable      PGTexture::m_ncc[2];

#else
#define MAKE_DIRTY_MASK(smalllod, largelod) ((1<<((smalllod)+1))-1) & ~((1<<(largelod))-1)
#endif //GLIDE3

FxU32    PGTexture::m_tex_temp[ 2048 * 2048 ];

static void genPaletteMipmaps( FxU32 width, FxU32 height, FxU8 *data )
{
    ENSURE_GLCONTEXT();

    FxU8    buf[ 128 * 128 ];
    FxU32   mmwidth;
    FxU32   mmheight;
    FxU32   lod;
    FxU32   skip;

    mmwidth = width;
    mmheight = height;
    lod = 0;
    skip = 1;

    while ( ( mmwidth > 1 ) || ( mmheight > 1 ) )
    {
        FxU32   x, 
                y;

        mmwidth = mmwidth > 1 ? mmwidth / 2 : 1;
        mmheight = mmheight > 1 ? mmheight / 2 : 1;
        lod += 1;
        skip *= 2;

        for ( y = 0; y < mmheight; y++ )
        {
            FxU8    * in, 
                    * out;

            in = data + width * y * skip;
            out = buf + mmwidth * y;
            for ( x = 0; x < mmwidth; x++ )
            {
                out[ x ] = in[ x * skip ];
            }
        }

        glTexImage2D( GL_TEXTURE_2D, lod, GL_COLOR_INDEX8_EXT, mmwidth, mmheight, 0, GL_COLOR_INDEX, GL_UNSIGNED_BYTE, buf );
    }
}

struct PaletteCache
{
    GLuint gl_tex;
    FxU32  chromakey;
    FxU32 used_count;
    GLenum gl_sclamp;
    GLenum gl_tclamp;
    GLenum gl_minfilter;
    GLenum gl_magfilter;

    //def ctor
    PaletteCache() {gl_tex = 0;}
};

//limit cache entries to avoid video memory explosion
#define MAX_PALETTE_CACHE 8

typedef std::map<FxU32, PaletteCache> PaletteMap; //hash to gl tex

static void cleanPaletteCacheEntries(PaletteMap* pm, const TexDB::Record* r)
{
    for(PaletteMap::iterator i = pm->begin(); i != pm->end(); ++i)
    {
        if(i->second.gl_tex != r->texNum)
            glDeleteTextures(1, &i->second.gl_tex);
    }
    pm->clear();
}

static void cleanPaletteCache(const TexDB::Record* r)
{
    LOGD(TEXTURE, "texture clean palette\n", sizeof(r->userdata), sizeof(PaletteMap));
    assert(r->userdata_cleanup_fn == cleanPaletteCache);

    PaletteMap* pm = (PaletteMap*)r->userdata;
    cleanPaletteCacheEntries(pm, r);
    pm->~PaletteMap();
}

static void initPaletteCache(const TexDB::Record* r, FxU32 hash, FxU32 chromakey_argb)
{
    LOGD(TEXTURE, "texture init palette: %d %d\n", sizeof(r->userdata), sizeof(PaletteMap));
    assert(sizeof(PaletteMap) <= sizeof(r->userdata));
    new (r->userdata) PaletteMap(); //placement new
    PaletteMap* pm = (PaletteMap*)r->userdata;

    //add initial entry
    PaletteCache& cache = (*pm)[hash];
    cache.gl_tex = r->texNum;
    cache.chromakey = chromakey_argb;

    r->userdata_cleanup_fn = cleanPaletteCache;
}

static void updatePaletteCache(const TexDB::Record* r, FxU32 hash, bool dirty_hash_only, FxU32 chromakey_argb)
{
    assert(r->userdata_cleanup_fn == cleanPaletteCache);
    PaletteMap* pm = (PaletteMap*)r->userdata;

    PaletteCache* pcache = NULL;
    //texture content modified, invalidate all caches
    if(!dirty_hash_only)
    {
        cleanPaletteCacheEntries(pm, r);
        //active entry left, reuse
        if(pm->size())
        {
            assert(pm->size()==1);
            PaletteCache last_active = pm->begin()->second; //copy
            pm->clear();
            //invalidate texture states on reuse
            if(!GLExt._GL_ARB_sampler_objects)
            {
                last_active.gl_sclamp = -1;
                last_active.gl_tclamp = -1;
                last_active.gl_minfilter = -1;
                last_active.gl_magfilter = -1;
            }
            last_active.used_count = 0;
            pcache = &(pm->insert(std::make_pair(hash, last_active)).first->second);
        }
    }
    //cache entries exceeded limit
    else if(pm->size() >= MAX_PALETTE_CACHE)
    {
        //find the least frequently used and reuse
        PaletteMap::iterator least_used = pm->begin();
        for(PaletteMap::iterator i = ++pm->begin(); i != pm->end(); ++i)
        {
            if(least_used->second.used_count > i->second.used_count)
                least_used = i;
        }
        PaletteCache tmpval = least_used->second; //copy object
        if(!GLExt._GL_ARB_sampler_objects)
        {
            tmpval.gl_sclamp = -1;
            tmpval.gl_tclamp = -1;
            tmpval.gl_minfilter = -1;
            tmpval.gl_magfilter = -1;
        }
        tmpval.used_count = 0;
        pm->erase(least_used);
        pcache = &(pm->insert(std::make_pair(hash, tmpval)).first->second);
    }
    else
        pcache = &(*pm)[hash]; //insert new or find existing

    PaletteCache& cache = *pcache;
    if(!cache.gl_tex) //inserted new
    {
        glGenTextures(1, &cache.gl_tex);
        cache.chromakey = chromakey_argb;
        cache.used_count = 0;
        LOGD(TEXTURE, "texture: create palette cache tex %d\n", cache.gl_tex);

        if(!GLExt._GL_ARB_sampler_objects)
        {
            //save current tex states
            assert(r->hash != hash); //hash should not be updated yet
            PaletteMap::iterator prev = pm->find(r->hash);
            if(prev != pm->end())
            {
                prev->second.gl_sclamp = r->gl_sclamp;
                prev->second.gl_tclamp = r->gl_tclamp;
                prev->second.gl_minfilter = r->gl_minfilter;
                prev->second.gl_magfilter = r->gl_magfilter;
            }

            r->gl_sclamp = -1;
            r->gl_tclamp = -1;
            r->gl_minfilter = -1;
            r->gl_magfilter = -1;
        }
    }
    else
    {
        LOGD(TEXTURE, "texture: re-use palette cache tex %d\n", cache.gl_tex);
        //restore tex states
        if(!GLExt._GL_ARB_sampler_objects)
        {
            r->gl_sclamp = cache.gl_sclamp;
            r->gl_tclamp = cache.gl_tclamp;
            r->gl_minfilter = cache.gl_minfilter;
            r->gl_magfilter = cache.gl_magfilter;
        }
        ++cache.used_count; //TODO: handle overflow

        //still update if chromakey changes.
        //the chromakey can be used as an additional key to hash,
        //but the combination may cause the caches explosion.
        //for shader mode (where chromkey is NOT intruding into textures):
        //chromakey_argb should be always 0 and palette update always be skipped
        if(dirty_hash_only && (cache.chromakey == chromakey_argb))
        {
            r->mip_dirty_mask = 0; //skip update
            LOGD(TEXTURE, "texture: skip update palette.\n");
        }
    }

    //dirty hack
    const_cast<TexDB::Record*>(r)->texNum = cache.gl_tex;
}

PGTexture::PGTexture( GrChipID_t tmu, TexDB* db )
{
    m_tmu = tmu;
    m_db = db;
    m_wAspect = m_hAspect = 0;

    m_table_dirty[GR_TEXTABLE_NCC0] = 
    m_table_dirty[GR_TEXTABLE_NCC1] = 
    m_table_dirty[GR_TEXTABLE_PALETTE] = true;

    m_valid = false;
    m_chromakey_mask = 0;
    m_ncc_select = GR_NCCTABLE_NCC0;
    FxU32 size = db->GetMemSize() / OpenGL.MultiTextureTMUs;
    m_tmu_startaddr = tmu*size - (tmu ? 16 : 0); //this is a temp fix for RTCW (glide2x), dunno why it bias the address when using TMU1
    m_tmu_endaddr = ALIGNUP((tmu+1)*size-1, 32); //as the Glide guide says: "aligned" address. 32 works for RTCW.
    memset(&m_info, 0, sizeof(m_info));

    Num_565_Tex = 0;
    Num_1555_Tex = 0;
    Num_4444_Tex = 0;
    Num_332_Tex = 0;
    Num_8332_Tex = 0;
    Num_Alpha_Tex = 0;
    Num_AlphaIntensity88_Tex = 0;
    Num_AlphaIntensity44_Tex = 0;
    Num_AlphaPalette_Tex = 0;
    Num_Palette_Tex = 0;
    Num_Intensity_Tex = 0;
    Num_YIQ_Tex = 0;
    Num_AYIQ_Tex = 0;
    Num_Other_Tex = 0;

    m_sampler.glsampler = 0;
}

PGTexture::~PGTexture( void )
{
    //assert(m_sampler.glsampler == 0);
}

void PGTexture::DownloadMipMap( FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info )
{

    if(m_tmu != 0) LOGW(TEXTURE, "DownloadMipMap: tmu %d used\n", m_tmu);

    #if OG_TEX_MIP0ONLY
    info->smallLod = info->largeLod;
    #endif

    //skip for MiniGL as it uses different address caclulation
    //maybe not correct for all voodoo1, but only for MiniGL
    if(Glide.VoodooType != 1 && ((FxI32)startAddress < (FxI32)m_tmu_startaddr && m_tmu > 0))
        startAddress += m_tmu_startaddr;
    
    FxU32 size = TextureMemRequired( evenOdd, info );
    FxU32 end = startAddress+size;

    LOGD(TEXTURE, "download mipmap: sz=%x f=%x l=%d s=%d aspect=%d a=%x e=%x\n", 
        size, info->format, info->largeLod, info->smallLod, info->aspectRatio, info->data, (char*)info->data + size);

    //some clients assumed unified texture memroy space,
    //they will sumup the spaces of each TMU, and use tmu0 to access the whole space
    if ( end > m_db->GetMemSize() ) //if ( mip_offset <= m_tmu_endaddr )
    {
        LOGE(TEXTURE, "DownloadMipMap: mem out of range: a=%x s=%x e=%x f=%x w=%d h=%d texmem=%x,%x\n", 
            startAddress, size, end, info->format,
            texInfo[ASPECT2INDEX(info->aspectRatio)][LOD2INDEX(info->largeLod)].width, texInfo[ASPECT2INDEX(info->aspectRatio)][LOD2INDEX(info->largeLod)].height,
            0, m_db->GetMemSize());
        if(startAddress > m_db->GetMemSize())
            return;
        size = min(size, m_db->GetMemSize()-startAddress);
    }
    
    // Any texture based on memory crossing this range
    // is now out of date
    const TexDB::Record* r = m_db->Find(startAddress);
    if(r && r->endAddress == end && r->info.format == info->format &&
        r->info.largeLod == info->largeLod && r->info.aspectRatio == info->aspectRatio)
    {
        r->mip_dirty_mask = MAKE_DIRTY_MASK(r->info.smallLod, r->info.largeLod);
    }
    else
    {
        if(r)
        {
            LOGW(TEXTURE, "wipe unmatched mipmap: a=%x, e=%x:%x, f=%x:%x, llod=%x:%x, aspect=%d:%d w=%d h=%d\n", startAddress,
                r->endAddress, end, r->info.format, info->format, r->info.largeLod, info->largeLod, r->info.aspectRatio, info->aspectRatio,
                texInfo[ASPECT2INDEX(info->aspectRatio)][LOD2INDEX(info->largeLod)].width, texInfo[ASPECT2INDEX(info->aspectRatio)][LOD2INDEX(info->largeLod)].height);
                
            if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
            {
                switch ( r->info.format )
                {
                case GR_TEXFMT_RGB_332:             --Num_332_Tex;                  break;
                case GR_TEXFMT_YIQ_422:             --Num_YIQ_Tex;                  break;
                case GR_TEXFMT_ALPHA_8:             --Num_Alpha_Tex;                break;
                case GR_TEXFMT_INTENSITY_8:         --Num_Intensity_Tex;            break;
                case GR_TEXFMT_ALPHA_INTENSITY_44:  --Num_AlphaIntensity44_Tex;     break;
                case GR_TEXFMT_P_8:                 --Num_565_Tex;                  break;
                case GR_TEXFMT_ARGB_8332:           --Num_8332_Tex;                 break;
                case GR_TEXFMT_AYIQ_8422:           --Num_AYIQ_Tex;                 break;
                case GR_TEXFMT_RGB_565:             --Num_565_Tex;                  break;
                case GR_TEXFMT_ARGB_1555:           --Num_1555_Tex;                 break;
                case GR_TEXFMT_ARGB_4444:           --Num_4444_Tex;                 break;
                case GR_TEXFMT_ALPHA_INTENSITY_88:  --Num_AlphaIntensity88_Tex;     break;
                case GR_TEXFMT_AP_88:               --Num_AlphaPalette_Tex;         break;
                case GR_TEXFMT_RSVD0:
                case GR_TEXFMT_RSVD1:
                case GR_TEXFMT_RSVD2:               --Num_Other_Tex;                break;
                }
            }
        }
        else if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
        {
            switch ( info->format )
            {
            case GR_TEXFMT_RGB_332:             Num_332_Tex++;                  break;
            case GR_TEXFMT_YIQ_422:             Num_YIQ_Tex++;                  break;
            case GR_TEXFMT_ALPHA_8:             Num_Alpha_Tex++;                break;
            case GR_TEXFMT_INTENSITY_8:         Num_Intensity_Tex++;            break;
            case GR_TEXFMT_ALPHA_INTENSITY_44:  Num_AlphaIntensity44_Tex++;     break;
            case GR_TEXFMT_P_8:                 Num_565_Tex++;                  break;
            case GR_TEXFMT_ARGB_8332:           Num_8332_Tex++;                 break;
            case GR_TEXFMT_AYIQ_8422:           Num_AYIQ_Tex++;                 break;
            case GR_TEXFMT_RGB_565:             Num_565_Tex++;                  break;
            case GR_TEXFMT_ARGB_1555:           Num_1555_Tex++;                 break;
            case GR_TEXFMT_ARGB_4444:           Num_4444_Tex++;                 break;
            case GR_TEXFMT_ALPHA_INTENSITY_88:  Num_AlphaIntensity88_Tex++;     break;
            case GR_TEXFMT_AP_88:               Num_AlphaPalette_Tex++;         break;
            case GR_TEXFMT_RSVD0:
            case GR_TEXFMT_RSVD1:
            case GR_TEXFMT_RSVD2:               Num_Other_Tex++;                break;
            }
        }
        m_db->WipeRange( startAddress, end, r );
    }

    LOGD(TEXTURE, "sa=%x, size=%d\n", info->data, size);
    memcpy( m_db->GetMem() + startAddress, info->data, size );
    LOGM(TEXTURE, "download mipmap: a=%x\n", startAddress);
}

void PGTexture::DownloadMipMapPartial( FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info, int start, int end )
{
    if(m_tmu != 0) LOGW(TEXTURE, "DownloadMipMapPartial: tmu %d used\n", m_tmu);

    #if OG_TEX_MIP0ONLY
    if(info->smallLod != info->largeLod)
        return;
    #endif

    if(Glide.VoodooType != 1 && ((FxI32)startAddress < (FxI32)m_tmu_startaddr && m_tmu > 0))
        startAddress += m_tmu_startaddr;

    FxU32 mip_size = MipMapMemRequired( info->smallLod, 
                                        info->aspectRatio, 
                                        info->format );

    FxU32 mip_offset = startAddress + LodOffset(evenOdd, info->smallLod, info);
    FxU32 mip_end = mip_offset+mip_size;

    if(mip_end > m_db->GetMemSize())
    {
        LOGE(TEXTURE, "DownloadMipMapPartial: mem out of range: a=%x s=%x mipa=%x, mipe=%x fmt=%x aspect=%x, lod=%x texmem=%x,%x\n", 
            startAddress, mip_size, mip_offset, mip_end, info->format, info->aspectRatio, info->smallLod, 0, m_db->GetMemSize());
        mip_size = min(mip_size, m_db->GetMemSize() - mip_offset);
    }

    const TexDB::Record* r = m_db->Find(startAddress);
    if(r && r->endAddress == mip_end  && r->info.format == info->format && r->info.largeLod == info->largeLod && r->info.aspectRatio == info->aspectRatio)
    {
        r->mip_dirty_mask |= (1<<info->smallLod);
    }
    else
    {
        LOGW(TEXTURE, "DownloadMipMapPartial: previous mipmap not exist or not match: "
            "a=%x:%x, e=%x:%x f=%x:%x, llod=%x:%x, (slod=%x:%x) a=%x:%x\n",
            r ? r->startAddress : 0, startAddress,
            r ? r->endAddress : 0, mip_end,
            r ? r->info.format : 0, info->format,
            r ? r->info.largeLod : 0, info->largeLod,
            r ? r->info.smallLod : 0, info->smallLod,
            r ? r->info.aspectRatio : 0,info->aspectRatio);
        m_db->WipeRange( startAddress, mip_end, r);
    }

    int stride = (texInfo[ ASPECT2INDEX(info->aspectRatio) ][ LOD2INDEX(info->smallLod) ].width * FmtBPP[(GrTextureFormat_t)(char)info->format + 1 ]) >> 3;
    FxU8 *mip_memory = m_db->GetMem() + mip_offset;
    memcpy( mip_memory + start * stride, info->data, min(mip_size, (FxU32)(end - start + 1) * stride) );
}

void PGTexture::ApplyClampFilterChanges() //apply TMU changes to all existed texture bound to this TMU
{
    //LOGD(TEXTURE, "ApplyClampFilterChanges\n");

    #if 0 //no need to change all, too slow, because client may change the clamp & fiter frequently
    TexDB_TMUVisitor v;
    TexDB_FilterClampChanger m;
    v.tmu = m_tmu;
    v.impl = &m;
    m_db->VisitRecords(&v);
    #else
    //new sourced tex will be changed to this settings. see MakeReady()
    //here we just change the sourced one, in case clients source & change filterclamp
    if(m_valid && IsReady())
    {
        //skip useless state calls
        if(TexDB_TMU[m_tmu]->gl_sclamp != OpenGL.SClampMode[m_tmu] ||
            TexDB_TMU[m_tmu]->gl_tclamp != OpenGL.TClampMode[m_tmu] ||
            TexDB_TMU[m_tmu]->gl_minfilter != OpenGL.MinFilterMode[m_tmu] ||
            TexDB_TMU[m_tmu]->gl_magfilter != OpenGL.MagFilterMode[m_tmu]
        )
        {
            LOGM(TEXTURE, "changing texture clamp & filter mode r=%x s=%x:%x t=%x:%x min=%x:%x mag=%x:%x\n",
                TexDB_TMU[m_tmu], TexDB_TMU[m_tmu]->gl_sclamp, OpenGL.SClampMode[m_tmu],
                TexDB_TMU[m_tmu]->gl_tclamp, OpenGL.TClampMode[m_tmu],
                TexDB_TMU[m_tmu]->gl_minfilter, OpenGL.MinFilterMode[m_tmu],
                TexDB_TMU[m_tmu]->gl_magfilter, OpenGL.MagFilterMode[m_tmu]);

            if(m_tmu != GR_TMU0)
                p_glActiveTextureARB(GL_TEXTURE0_ARB+m_tmu);
            glBindTexture( GL_TEXTURE_2D, TexDB_TMU[m_tmu]->texNum);
            TexDB_FilterClampChanger::setClampAndFilter(m_tmu, TexDB_TMU[m_tmu]);
            if(m_tmu != GR_TMU0)
                p_glActiveTextureARB(GL_TEXTURE0_ARB);
        }
    }
    #endif
}

void PGTexture::InitSampler()
{
    ENSURE_GLCONTEXT();
    if(GLExt._GL_ARB_sampler_objects)
    {
        if(m_tmu < OpenGL.MultiTextureTMUs)
        {
            if(!m_sampler.glsampler)
                p_glGenSamplers(1, &m_sampler.glsampler);
            //need re-bind for multiple contexts
            LOGD(INIT, "glBindSampler: %d %d\n", m_tmu, m_sampler.glsampler);
            p_glBindSampler(m_tmu, m_sampler.glsampler);
            //wait for later states set
            m_sampler.gl_sclamp = -1;
            m_sampler.gl_tclamp = -1;
            m_sampler.gl_minfilter = -1;
            m_sampler.gl_magfilter = -1;
        }
    }
}

void PGTexture::DeinitSampler()
{
    LOGD(INIT, "deinit texture sampler %d\n", m_tmu);
    if(GLExt._GL_ARB_sampler_objects && m_sampler.glsampler)
        p_glDeleteSamplers(1, &m_sampler.glsampler);
    m_sampler.glsampler = 0;
    LOGD(INIT, "deinit texture sampler %d done\n", m_tmu);
}

void PGTexture::UpdateSamplerImpl()
{
    if(m_sampler.gl_sclamp != OpenGL.SClampMode[m_tmu])
    {
        //LOGD(DEFAULT, "GL_TEXTURE_WRAP_S %d: %x\n", m_tmu, OpenGL.TClampMode[m_tmu]);
        p_glSamplerParameteri( m_sampler.glsampler, GL_TEXTURE_WRAP_S, OpenGL.SClampMode[m_tmu] );
        m_sampler.gl_sclamp = OpenGL.SClampMode[m_tmu];
    }
    if(m_sampler.gl_tclamp != OpenGL.TClampMode[m_tmu])
    {
        //LOGD(DEFAULT, "GL_TEXTURE_WRAP_T %d: %x\n", m_tmu, OpenGL.TClampMode[m_tmu]);
        p_glSamplerParameteri( m_sampler.glsampler, GL_TEXTURE_WRAP_T, OpenGL.TClampMode[m_tmu] );
        m_sampler.gl_tclamp = OpenGL.TClampMode[m_tmu];
    }

    if(m_sampler.gl_minfilter != OpenGL.MinFilterMode[m_tmu])
    {
        //LOGD(DEFAULT, "GL_TEXTURE_MIN_FILTER %d: %x\n", m_tmu, OpenGL.MinFilterMode[m_tmu]);
        p_glSamplerParameteri( m_sampler.glsampler, GL_TEXTURE_MIN_FILTER, OpenGL.MinFilterMode[m_tmu] );
        m_sampler.gl_minfilter = OpenGL.MinFilterMode[m_tmu];
    }
    if(m_sampler.gl_magfilter != OpenGL.MagFilterMode[m_tmu])
    {
        //LOGD(DEFAULT, "GL_TEXTURE_MAG_FILTER %d: %x\n", m_tmu, OpenGL.MagFilterMode[m_tmu]);
        p_glSamplerParameteri( m_sampler.glsampler, GL_TEXTURE_MAG_FILTER, OpenGL.MagFilterMode[m_tmu] );
        m_sampler.gl_magfilter = OpenGL.MagFilterMode[m_tmu];
    }
}

void PGTexture::Source( FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info )
{
    //why startAddress is negative for tmu 1? a local address needs add m_tmu_startaddr
    //some clients use local addresses (whether negative or positive)
    //but some clients already added the tmu start addr, check if startAddress is larger than m_tmu_startaddr (already added)
    if(Glide.VoodooType != 1 && ((FxI32)startAddress < (FxI32)m_tmu_startaddr && m_tmu > 0))
        startAddress += m_tmu_startaddr;

    if(m_valid && m_startAddress == startAddress && m_evenOdd == evenOdd && memcmp(&m_info, info, sizeof(m_info)) == 0)
        return;

    TexDB_TMU[m_tmu] = NULL;
    m_startAddress = startAddress;
    m_size = TextureMemRequired( evenOdd, info );
    m_valid = ( ( m_startAddress + m_size ) <= m_db->GetMemSize() );
    
    if(m_valid)
    {
        m_evenOdd = evenOdd;
        m_info = *info;
#if OG_TEX_MIP0ONLY
        m_info.smallLod = m_info.largeLod;
#endif
        m_wAspect = texAspects[ ASPECT2INDEX(info->aspectRatio) ].w;
        m_hAspect = texAspects[ ASPECT2INDEX(info->aspectRatio) ].h;
        m_wAspectBackup = m_wAspect;
        m_hAspectBackup = m_hAspect;
    }
    else
        LOGE(TEXTURE|DEFAULT, "invalid texture mem: f=%x eo=%d a=%x,%x, tmu[%d]:%x %x\n", info->format, evenOdd, startAddress, 
            startAddress + TextureMemRequired( evenOdd, info ), m_tmu, m_tmu_startaddr, m_db->GetMemSize());
    //if( m_tmu == 1) LOGM(TEXTURE, "source tmu 1 a=%x\n", m_startAddress);
}

void PGTexture::DownloadTable( GrTexTable_t type, FxU32 *data, int first, int count )
{
    //NOTE: the palette texture are lazy updated on each time of MakeReady(), by
    //comparing the texture palette hash to current palette hash.
    //same sould be done for NCC tables.

    if ( type == GR_TEXTABLE_PALETTE )
    {
        for ( int i = count - 1; i >= 0; i-- )
        {
            m_palette[ first + i ] = data[ i ]; 
        }
        
        m_table_dirty[GR_TEXTABLE_PALETTE] = true;

        #ifndef GLIDE3
        if(IsReady() && (m_info.format == GR_TEXFMT_P_8 || m_info.format == GR_TEXFMT_AP_88))
            Reapply(); //re-apply
        #else
        for(int j = 0; j < OpenGL.MultiTextureTMUs; ++j)
        {
            if(Textures[j]->IsReady() && (Textures[j]->m_info.format == GR_TEXFMT_P_8 || Textures[j]->m_info.format == GR_TEXFMT_AP_88))
                Textures[j]->Reapply(); //re-apply
        }
        #endif
    }
    else
    {
        // GR_TEXTABLE_NCC0 or GR_TEXTABLE_NCC1
        int         i;
        GuNccTable *ncc = &(m_ncc[ type ]);

        memcpy( ncc, data, sizeof( GuNccTable ) );

        for ( i = 0; i < 4; i++ )
        {
            if ( ncc->iRGB[ i ][ 0 ] & 0x100 )
                ncc->iRGB[ i ][ 0 ] |= 0xff00;
            if ( ncc->iRGB[ i ][ 1 ] & 0x100 )
                ncc->iRGB[ i ][ 1 ] |= 0xff00;
            if ( ncc->iRGB[ i ][ 2 ] & 0x100 )
                ncc->iRGB[ i ][ 2 ] |= 0xff00;

            if ( ncc->qRGB[ i ][ 0 ] & 0x100 )
                ncc->qRGB[ i ][ 0 ] |= 0xff00;
            if ( ncc->qRGB[ i ][ 1 ] & 0x100 )
                ncc->qRGB[ i ][ 1 ] |= 0xff00;
            if ( ncc->qRGB[ i ][ 2 ] & 0x100 )
                ncc->qRGB[ i ][ 2 ] |= 0xff00;
        }

        m_table_dirty[type] = true;

        #ifndef GLIDE3
        if(IsReady() && m_ncc_select == type && 
            ((m_info.format == GR_TEXFMT_YIQ_422 ) || 
            (m_info.format == GR_TEXFMT_AYIQ_8422))
        )
        {
            //LOGD(TEXTURE, "ncc update t=%x, sel=%x f=%x\n", type, m_ncc_select, m_info.format);
            Reapply(); //re-apply
        }
        #else
        for(int j = 0; j < OpenGL.MultiTextureTMUs; ++j)
        {
            if(Textures[j]->IsReady() && Textures[j]->m_ncc_select == type && 
                ((Textures[j]->m_info.format == GR_TEXFMT_YIQ_422 ) || 
                (Textures[j]->m_info.format == GR_TEXFMT_AYIQ_8422))
            )
            {
                //LOGD(TEXTURE, "ncc update t=%x, sel=%x f=%x\n", type, m_ncc_select, Textures[j]->m_info.format);
                Textures[j]->Reapply(); //re-apply
            }
        }
        #endif
    }
}

bool PGTexture::MakeReady( void )
{
    static bool genmip = !!CFG_GetInt("texture.GenMipMaps");

    FxU8        * data;
    TexValues   texVals;
    FxU32       size;
    FxU32       hash;
    int         table_index;
    bool        auto_mipmap;
    bool        dirty;
    bool        dirty_hash = false;
#if OG_TEX_PALETTE_CACHE
    bool        dirty_hash_only = false;
#endif

    if( ! m_valid )
    {
        return false;
    }

    ENSURE_GLCONTEXT();

    if(IsReady()) //last source not changed
    {
        if(!GLExt._GL_ARB_sampler_objects)
            ApplyClampFilterChanges();
        //LOGD(TEXTURE, "MakeReady early done\n");
        return true;
    }

    data            = m_db->GetMem() + m_startAddress;
    size            = m_size;
    auto_mipmap     = genmip && (m_info.smallLod == m_info.largeLod || 
                                    texInfo[ ASPECT2INDEX(m_info.aspectRatio) ][ LOD2INDEX(m_info.smallLod) ].numPixels != 1
#ifdef GLIDE3
                                    || m_info.format == GR_TEXFMT_ARGB_CMP_FXT1
                                    || (m_info.format >= GR_TEXFMT_ARGB_CMP_DXT1 && m_info.format <= GR_TEXFMT_ARGB_CMP_DXT5)
#endif
                                );
    hash = 0;
    table_index  = -1;
    dirty = false;

    GetTexValues( &texVals );

    switch ( m_info.format )
    {
    case GR_TEXFMT_P_8:
        if ( GLExt._GL_EXT_paletted_texture )
        {
            //
            // OpenGL's mipmap generation doesn't seem
            // to handle paletted textures.
            //
            auto_mipmap = false;
        }
        else
            auto_mipmap = genmip; //true
        table_index = GR_TEXTABLE_PALETTE;
        break;
    case GR_TEXFMT_AP_88:
        table_index = GR_TEXTABLE_PALETTE;
        auto_mipmap = genmip; //true
        break;
    case GR_TEXFMT_YIQ_422:
    case GR_TEXFMT_AYIQ_8422:
        table_index = m_ncc_select;
        break;
    }

    const TexDB::Record* r = TexDB_TMU[m_tmu] ? TexDB_TMU[m_tmu] : m_db->Find(m_startAddress);
    if(r && (r->info.format != m_info.format || r->info.largeLod != m_info.largeLod || r->info.aspectRatio != m_info.aspectRatio) )
    {
        LOGD(TEXTURE, "going to wipe texture %d, f=%x:%x, l=%x:%x, a=%x:%d\n", r->texNum,
            r->info.format, m_info.format, r->info.largeLod, m_info.largeLod, r->info.aspectRatio, m_info.aspectRatio);

        // Any existing textures crossing this memory range
        // is unlikely to be used, so remove the OpenGL version
        // of them
        m_db->WipeRange( m_startAddress, m_startAddress + size, r);

        r = NULL;
    }
    dirty = (!r) || r->mip_dirty_mask; //mip_dirty_mask is set if download mipmap called with the same info: only update content by teximage2d

    //check hash (content) dirty: whether to update content
    if(table_index != -1)
    {
        UpdateTableHash( table_index );
        hash = m_table_hash[table_index];
        //LOGD(TEXTURE, "table hash: t=%x h=%x:%x dirtymask=%x\n", table_index, hash, r?r->hash:0, r?r->mip_dirty_mask:0);
        if(GLExt._GL_EXT_paletted_texture && m_info.format == GR_TEXFMT_P_8 && r) //no need update content, just palette upated
            r->hash = hash;

        dirty_hash = r && (r->hash != hash);
        if(dirty_hash)
        {
            #if OG_TEX_PALETTE_CACHE
            dirty_hash_only = !dirty;
            #endif
            
            dirty = dirty || dirty_hash;
            r->mip_dirty_mask = MAKE_DIRTY_MASK(m_info.smallLod, m_info.largeLod);
            LOGD(TEXTURE, "texture table hash changed: f=%x hash=%x newhash=%x\n", m_info.format, r->hash, hash);
        }
    }

    if(m_tmu != GR_TMU0)
        p_glActiveTextureARB( GL_TEXTURE0_ARB + m_tmu);

    if(!r)
    {
        // Add this new texture to the data base
        r = m_db->Add( m_tmu, m_startAddress, m_startAddress + size, &m_info);
        r->mip_dirty_mask = MAKE_DIRTY_MASK(m_info.smallLod, m_info.largeLod);
        if(!GLExt._GL_ARB_sampler_objects)
        {
            r->gl_sclamp = -1;
            r->gl_tclamp = -1;
            r->gl_minfilter = -1;
            r->gl_magfilter = -1;
        }

#if OG_TEX_PALETTE_CACHE
        if(table_index != -1 && (!GLExt._GL_EXT_paletted_texture || m_info.format != GR_TEXFMT_P_8))
            initPaletteCache(r, hash, (table_index == GR_TEXTABLE_PALETTE) ? (m_chromakey_value_8888_argb & m_chromakey_mask) : 0);
#endif
        
        glBindTexture( GL_TEXTURE_2D, r->texNum );

        if(auto_mipmap && GLExt._GL_SGIS_generate_mipmap )
        {
            LOGD(TEXTURE, "autogenmip: GL_GENERATE_MIPMAP_SGIS f=%x\n", r->info.format);
            glTexParameteri( GL_TEXTURE_2D, GL_GENERATE_MIPMAP_SGIS, GL_TRUE);
            r->mip_dirty_mask = 1 << m_info.largeLod; // only load first level, other levels use auto gen
        }
        else if(genmip)
            LOGD(TEXTURE, "skip auto mipmap for texture %d, f=%x a=%x llod=%d slod=%x\n", r->texNum, r->info.format, m_startAddress, r->info.largeLod, r->info.smallLod);
    }
    else
    {
#if OG_TEX_PALETTE_CACHE
        if(dirty_hash && table_index != -1)
            updatePaletteCache(r, hash, dirty_hash_only, (table_index == GR_TEXTABLE_PALETTE) ? (m_chromakey_value_8888_argb & m_chromakey_mask) : 0);
#endif
        glBindTexture( GL_TEXTURE_2D, r->texNum );
    }

    //LOGD(TEXTURE, "bind texture: %d f=%x mip_mask=%x\n", r->texNum, r->info.format, r->mip_dirty_mask);

    if(!GLExt._GL_ARB_sampler_objects)
        TexDB_FilterClampChanger::setClampAndFilter(m_tmu, r);

    if (dirty)
    {
        r->hash = hash;

        LOGD(TEXTURE, "update lod: addr=%x f=%x mask=%x, llod=%d slod=%d\n", m_startAddress, m_info.format, r->mip_dirty_mask, m_info.largeLod, m_info.smallLod);

        int lastpixels = texVals.nPixels;
        if(r->mip_dirty_mask)
        {
            #ifndef GLIDE3
            for(int lod = m_info.largeLod; lod <= m_info.smallLod; ++lod)
            #else
            for(int lod = m_info.largeLod; lod >= m_info.smallLod; --lod)
            #endif
            {
                if(!(r->mip_dirty_mask&(1<<lod)))
                    continue;
                if((m_evenOdd == GR_MIPMAPLEVELMASK_EVEN) && (lod&0x01) )
                    continue;
                if((m_evenOdd == GR_MIPMAPLEVELMASK_ODD) && !(lod&0x01) )
                    continue;

                LOGD(TEXTURE, "update lod %d, gl_lod %d w=%d h=%d\n", lod, texVals.lod, texVals.width, texVals.height);

                switch ( m_info.format )
                {
                case GR_TEXFMT_RGB_565:
                    if ( m_chromakey_mask )
                    {
                        Convert565Kto8888( (FxU16*)data, m_chromakey_value_565, m_tex_temp, texVals.nPixels );
                        OGL_LOAD_CREATE_TEXTURE( 4, GL_RGBA, GL_UNSIGNED_BYTE, m_tex_temp );
                    }
                    else if ( GLExt.OGLVersion > OGL_VER_1_1 )
                    {
                        OGL_LOAD_CREATE_TEXTURE( 3, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, data );
                    }
                    else
                    {
                        static int wrap565 = CFG_GetInt("texture.Wrap565to5551");
                        if (wrap565)
                        {
                            LOGW(TEXTURE, "texture converte 565 to 5551\n");
                            Convert565to5551( (FxU32*)data, m_tex_temp, texVals.nPixels );
                            OGL_LOAD_CREATE_TEXTURE( 4, GL_RGBA, GL_UNSIGNED_SHORT_5_5_5_1_EXT, m_tex_temp );
                        }
                        else
                        {
                            Convert565to8888( (FxU16*)data, m_tex_temp, texVals.nPixels );
                            OGL_LOAD_CREATE_TEXTURE( 4, GL_RGBA, GL_UNSIGNED_BYTE, m_tex_temp );
                        }
                    }
                    break;
                    
                case GR_TEXFMT_ARGB_4444:
                    if ( GLExt.OGLVersion > OGL_VER_1_1 )
                    {
                        OGL_LOAD_CREATE_TEXTURE( 4, GL_BGRA_EXT, GL_UNSIGNED_SHORT_4_4_4_4_REV, data );
                    }
                    else
                    {
                        Convert4444to4444special( (FxU32*)data, m_tex_temp, texVals.nPixels );
                        OGL_LOAD_CREATE_TEXTURE( 4, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4_EXT, m_tex_temp );
                    }
                    break;
                    
                case GR_TEXFMT_ARGB_1555:
                    if ( GLExt.OGLVersion > OGL_VER_1_1 )
                    {
                        OGL_LOAD_CREATE_TEXTURE( 4, GL_BGRA_EXT, GL_UNSIGNED_SHORT_1_5_5_5_REV, data );
                    }
                    else
                    {
                        Convert1555to5551( (FxU32*)data, m_tex_temp, texVals.nPixels );
                        OGL_LOAD_CREATE_TEXTURE( 4, GL_RGBA, GL_UNSIGNED_SHORT_5_5_5_1_EXT, m_tex_temp );
                    }
                    break;
                    
                case GR_TEXFMT_P_8:
                    if ( GLExt._GL_EXT_paletted_texture )
                    {
                        glTexImage2D( GL_TEXTURE_2D, texVals.lod, GL_COLOR_INDEX8_EXT, 
                                    texVals.width, texVals.height, 0, 
                                    GL_COLOR_INDEX, GL_UNSIGNED_BYTE, data );
                        assert(!auto_mipmap);
                        if (genmip)
                        {
                            r->mip_dirty_mask = 0; // only load first level, other levels use genPaletteMipmaps
                            LOGD(TEXTURE, "texture gen mip for P_8\n");
                            genPaletteMipmaps( texVals.width, texVals.height, data );
                        }
                    }
                    else
                    {
                        LOGD(TEXTURE, "texture emulating P_8 automip=%d\n", auto_mipmap);
                        ConvertP8to8888( data, m_tex_temp, texVals.nPixels, m_palette );
                        OGL_LOAD_CREATE_TEXTURE( 4, GL_BGRA_EXT, GL_UNSIGNED_BYTE, m_tex_temp );
                        //assert(auto_mipmap == genmip);
                        //assert(auto_mipmap);
                    }
                    break;
                    
                case GR_TEXFMT_AP_88:
                    LOGD(TEXTURE, "texture emulating AP_88\n");
                    ConvertAP88to8888( (FxU16*)data, m_tex_temp, texVals.nPixels, m_palette );
                    OGL_LOAD_CREATE_TEXTURE( 4, GL_BGRA_EXT, GL_UNSIGNED_BYTE, m_tex_temp );
                    //assert(auto_mipmap == genmip);
                    //assert(auto_mipmap);
                    break;
                    
                case GR_TEXFMT_ALPHA_8:
                    ConvertA8toAP88( (FxU8*)data, (FxU16*)m_tex_temp, texVals.nPixels );
                    OGL_LOAD_CREATE_TEXTURE( 2, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, m_tex_temp );
                    break;
                    
                case GR_TEXFMT_ALPHA_INTENSITY_88:
                    OGL_LOAD_CREATE_TEXTURE( 2, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, data );
                    break;
                    
                case GR_TEXFMT_INTENSITY_8:
                    OGL_LOAD_CREATE_TEXTURE( 1, GL_LUMINANCE, GL_UNSIGNED_BYTE, data );
                    break;
                    
                case GR_TEXFMT_ALPHA_INTENSITY_44:
        #if 0
                    OGL_LOAD_CREATE_TEXTURE( GL_LUMINANCE4_ALPHA4, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, data );
        #else
                    ConvertAI44toAP88( (FxU8*)data, (FxU16*)m_tex_temp, texVals.nPixels );
                    OGL_LOAD_CREATE_TEXTURE(2, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, m_tex_temp);
        #endif
                    break;
                    
                case GR_TEXFMT_RGB_332: //GR_TEXFMT_RGB_332
                    OGL_LOAD_CREATE_TEXTURE( 3, GL_RGB, GL_UNSIGNED_BYTE_3_3_2_EXT, data );
                    break;
                    
                case GR_TEXFMT_ARGB_8332: //GR_TEXFMT_ARGB_8332:
                    Convert8332to8888( (FxU16*)data, m_tex_temp, texVals.nPixels );
                    OGL_LOAD_CREATE_TEXTURE( 4, GL_RGBA, GL_UNSIGNED_BYTE, m_tex_temp );
                    break;
                    
                case GR_TEXFMT_YIQ_422:
                    ConvertYIQto8888( (FxU8*)data, m_tex_temp, texVals.nPixels, &(m_ncc[m_ncc_select]) );
                    OGL_LOAD_CREATE_TEXTURE( 4, GL_RGBA, GL_UNSIGNED_BYTE, m_tex_temp );
                    break;
                    
                case GR_TEXFMT_AYIQ_8422:
                    ConvertAYIQto8888( (FxU16*)data, m_tex_temp, texVals.nPixels, &(m_ncc[m_ncc_select]) );
                    OGL_LOAD_CREATE_TEXTURE( 4, GL_RGBA, GL_UNSIGNED_BYTE, m_tex_temp );
                    break;
                    
                #ifdef GLIDE3
                case GR_TEXFMT_ARGB_CMP_FXT1:
                    LOGW(TEXTURE, "emulating FXT1 texture.\n");
                    decode4x8(texVals.width, texVals.height, data, m_tex_temp); //HxW
                    OGL_LOAD_CREATE_TEXTURE( 4, GL_BGRA_EXT, GL_UNSIGNED_BYTE, m_tex_temp );
                    break;
                case GR_TEXFMT_ARGB_8888:
                    OGL_LOAD_CREATE_TEXTURE( 4, GL_BGRA_EXT, GL_UNSIGNED_BYTE, data );
                    break;
                case GR_TEXFMT_ARGB_CMP_DXT1:
                case GR_TEXFMT_ARGB_CMP_DXT2: //pre-multiplied alpha state should set by alphacomine? 
                case GR_TEXFMT_ARGB_CMP_DXT3:
                case GR_TEXFMT_ARGB_CMP_DXT4: //pre-multiplied alpha state should set by alphacomine?
                case GR_TEXFMT_ARGB_CMP_DXT5:
                    if(GLExt._GL_EXT_texture_compression_s3tc && GLExt._GL_ARB_texture_compression)
                    {
                        static GLenum fmt_map[] = {GL_COMPRESSED_RGB_S3TC_DXT1_EXT, GL_COMPRESSED_RGBA_S3TC_DXT3_EXT, GL_COMPRESSED_RGBA_S3TC_DXT3_EXT, GL_COMPRESSED_RGBA_S3TC_DXT5_EXT, GL_COMPRESSED_RGBA_S3TC_DXT5_EXT};
                        static GLsizei blocksize[] = {8, 16, 16, 16, 16};
                        p_glCompressedTexImage2DARB(GL_TEXTURE_2D, 0, fmt_map[m_info.format-GR_TEXFMT_ARGB_CMP_DXT1], texVals.width, texVals.height, 
                            0, ((texVals.width+3)>>2)*((texVals.height+3)>>2)*blocksize[m_info.format-GR_TEXFMT_ARGB_CMP_DXT1], data);   
                    }
                    break;
                #endif

                case GR_TEXFMT_RSVD0:
                case GR_TEXFMT_RSVD1:
                case GR_TEXFMT_RSVD2:
                default:
                    LOGE(TEXTURE, "grTexDownloadMipMapLevel - Unsupported format(%d)\n", m_info.format );
                    memset( m_tex_temp, 255, texVals.nPixels * 2 );
                    OGL_LOAD_CREATE_TEXTURE( 1, GL_LUMINANCE, GL_UNSIGNED_BYTE, m_tex_temp );
                    break;
                }

                data += MipMapMemRequired(lod, m_info.aspectRatio, m_info.format);
                ++texVals.lod;
                texVals.width = max(1U, texVals.width/2);
                texVals.height = max(1U, texVals.height/2);
                lastpixels = texVals.nPixels;
                texVals.nPixels = texVals.width * texVals.height;
                r->mip_dirty_mask &= ~(1<<lod);
                
            }//for each lod
        }//r->mip_dirty_mask
        
        //r->mip_dirty_mask = 0; //for even/odd mode, needs MakeReady of two TMUs to fully clear the mip_dirty_mask
        if(lastpixels != 1 && !genmip && GLExt._GL_SGIS_texture_lod)
            glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL_SGIS, max(texVals.lod-1, 0));

    }//dirty

    if(!GLExt.ShaderEnabled)
    {
        #ifdef GLIDE3
        if(Glide.State.v3.CS == GR_WINDOW_COORDS)
        #endif
        {
            glMatrixMode(GL_TEXTURE);
            glLoadIdentity();
            glScalef(m_wAspect, m_hAspect, 1.0f);
        }
    }

    if(m_tmu != GR_TMU0)
        p_glActiveTextureARB( GL_TEXTURE0_ARB );

    TexDB_TMU[m_tmu] = r;
    return true;
}

FxU32 PGTexture::LodOffset( FxU32 evenOdd, GrLOD_t thisLod, GrTexInfo *info )
{
    FxU32   total = 0;
    GrLOD_t i;

    #ifndef GLIDE3
    for( i = info->largeLod; i < thisLod; i++ )
    #else
    for( i = info->largeLod; i > thisLod; --i ) //order is important: largeLod always before smallLod in memory
    #endif
    {
        if( (evenOdd&GR_MIPMAPLEVELMASK_EVEN) && !(i&0x1) )
            total += nSquareLod[ (GrTextureFormat_t)(char)info->format + 1 ][ ASPECT2INDEX(info->aspectRatio) ][ LOD2INDEX(i) ];
        if( (evenOdd&GR_MIPMAPLEVELMASK_ODD) && (i&0x1) )
            total += nSquareLod[ (GrTextureFormat_t)(char)info->format + 1 ][ ASPECT2INDEX(info->aspectRatio) ][ LOD2INDEX(i) ];
    }

    LOGD(TEXTURE, "lodoffset: eo=%x llod=%x lod=%x, offset=%x\n", evenOdd, info->largeLod, thisLod, total);
    return total;
}

FxU32 PGTexture::TextureMemRequiredImpl( FxU32 evenOdd, GrTexInfo *info )
{
    //
    // If the format is one of these:
    // GR_TEXFMT_RGB_332, GR_TEXFMT_YIQ_422, GR_TEXFMT_ALPHA_8
    // GR_TEXFMT_INTENSITY_8, GR_TEXFMT_ALPHA_INTENSITY_44, GR_TEXFMT_P_8
    // Reduces the size by 2

    FxU32 size = 0;
    #ifndef GLIDE3
    for(int i = info->largeLod; i <= info->smallLod; i++ )
    #else
    for(int i = info->smallLod; i <= info->largeLod; i++ )
    #endif
    {
        if( (evenOdd&GR_MIPMAPLEVELMASK_EVEN) && !(i&0x1) )
            size += nSquareLod[ (GrTextureFormat_t)(char)info->format + 1 ][ ASPECT2INDEX(info->aspectRatio) ][ LOD2INDEX(i) ];
        if( (evenOdd&GR_MIPMAPLEVELMASK_ODD) && (i&0x1) )
            size += nSquareLod[ (GrTextureFormat_t)(char)info->format + 1 ][ ASPECT2INDEX(info->aspectRatio) ][ LOD2INDEX(i) ];
    }
    #ifdef GLIDE3
    if(info->largeLod > 8)
        LOGW(TEXTURE, "texmem req: largeLOD: %d\n", info->largeLod);
    #endif
    LOGD(TEXTURE, "tex mem req: eo=%x llod=%x slod=%x, sz=%x\n", evenOdd, info->largeLod, info->smallLod, size);
    return ALIGN(size, OG_TEXALIGNMENT);
}

void PGTexture::GetTexValues( TexValues * tval )
{
    tval->width = texInfo[ ASPECT2INDEX(m_info.aspectRatio) ][ LOD2INDEX(m_info.largeLod) ].width;
    tval->height = texInfo[ ASPECT2INDEX(m_info.aspectRatio) ][ LOD2INDEX(m_info.largeLod) ].height;
    tval->nPixels = texInfo[ ASPECT2INDEX(m_info.aspectRatio) ][ LOD2INDEX(m_info.largeLod) ].numPixels;
    tval->lod = 0;
}

void PGTexture::Clear( void )
{

}

void PGTexture::ChromakeyValue( GrColor_t valueARGB )
{
    if(!GLExt.ShaderEnabled)
    {
        m_chromakey_value_8888_argb = valueARGB & 0x00ffffff;
        m_chromakey_value_565  = (FxU16)( ( valueARGB & 0x00F80000 ) >> 8 |
                                        ( valueARGB & 0x0000FC00 ) >> 5 |
                                        ( valueARGB & 0x000000F8 ) >> 3 );
        m_table_dirty[GR_TEXTABLE_PALETTE] = true;
    }
}

void PGTexture::ChromakeyMode( GrChromakeyMode_t mode )
{
    if(!GLExt.ShaderEnabled)
    {
        m_chromakey_mask = mode ? 0xFFFFFFFF : 0;
        m_table_dirty[GR_TEXTABLE_PALETTE] = true;
    }
}

void PGTexture::UpdateTableHash( GrTexTable_t type )
{
    FxU32   hash;
    int     i;
    static FxBool IgnorePaletteChange = false;//CFG_GetInt("texture.IgnorePaletteChange");
    //LOGD(TEXTURE|DEFAULT, "texture chromakey=%d color=%x color565=%x\n", m_chromakey_mode, m_chromakey_value_8888_argb, m_chromakey_value_565);

    //Note: the palette colors are ARGB colors, unrelated to the color format choosen on grSstWinOpen.
    
    if ( m_table_dirty[type] )
    {
        hash = 0;
        if(type == GR_TEXTABLE_PALETTE)
        {
            for ( i = 0; i < 256; i++ )
            {
                if ( ( m_chromakey_mask ) && 
                    ( ( m_palette[i] & 0x00ffffff ) == m_chromakey_value_8888_argb ) )
                    //( ( m_palette[i] ) == m_chromakey_value_8888_argb ) )
                {
                    m_palette[i] &= 0x00ffffff;
                    //LOGD(TEXTURE|DEFAULT, "texture chromakey set a=0\n");
                }
                else
                {
                    m_palette[i] |= 0xff000000;
                }
                
                hash = ( ( hash << 5 ) | ( hash >> 27 ) );
                hash += ( IgnorePaletteChange
                        ? ( m_palette[ i ] & 0xff000000  )
                        : m_palette[ i ]);
            }
            
            if(GLExt._GL_EXT_paletted_texture)
                p_glColorTableEXT( GL_TEXTURE_2D, GL_RGBA, 256, GL_BGRA_EXT, GL_UNSIGNED_BYTE, m_palette );
        }
        else
        {
            FxU8* bytes = (FxU8*)&m_ncc[type];
            for(int i = 0; i < sizeof(GuNccTable); ++i)
            {
                hash = ( ( hash << 5 ) | ( hash >> 27 ) );
                hash += bytes[i];
            }
        }

        //LOGD(TEXTURE, "hash: t=%d, %x=>%x\n", type, m_table_hash[type], hash);
        m_table_hash[type] = hash;
        m_table_dirty[type] = false;
    }
}

void PGTexture::NCCTable( GrNCCTable_t tab )
{
    bool update = m_ncc_select != tab;
    switch ( tab )
    {
    case GR_NCCTABLE_NCC0:
    case GR_NCCTABLE_NCC1:
        m_ncc_select = tab;
        #ifndef GLIDE3
        if(update && IsReady() &&
            ((m_info.format == GR_TEXFMT_YIQ_422 ) || 
            (m_info.format == GR_TEXFMT_AYIQ_8422))
        )
        {
            Reapply();
        }
        #else
        if(update)
        {
            for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
            {
                if(Textures[i]->IsReady() &&
                    ((Textures[i]->m_info.format == GR_TEXFMT_YIQ_422 ) || 
                    (Textures[i]->m_info.format == GR_TEXFMT_AYIQ_8422))
                )
                {
                    Textures[i]->Reapply();
                }
            }
        }
        #endif
    }
}
