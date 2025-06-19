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
//**************************************************************

#include "OpenGlide.h"
#include "PGTexture.h"
#include "GLExtensions.h"
#include "FormatConversion.h"
#include "OGLTables.h"

#define OGL_LOAD_CREATE_TEXTURE( compnum, compformat, comptype, texdata )   \
    {                                                                       \
        ENSURE_GLCONTEXT();                                                 \
        glTexImage2D( GL_TEXTURE_2D, texVals.lod, compnum,                  \
                    texVals.width, texVals.height,                          \
                    0, compformat, comptype, texdata );                     \
        if ( GLExt._GL_SGIS_generate_mipmap )                               \
            glTexParameteri( GL_TEXTURE_2D, GL_GENERATE_MIPMAP_SGIS, 1 );   \
        else if(genmip)														\
            gluBuild2DMipmaps( GL_TEXTURE_2D, compnum,                      \
                               texVals.width, texVals.height,               \
                               compformat, comptype, texdata );             \
    }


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

PGTexture::PGTexture( GrChipID_t tmu, TexDB* db )
{
    m_tmu = tmu;
    m_db = db;

    m_table_dirty[GR_TEXTABLE_NCC0] = 
    m_table_dirty[GR_TEXTABLE_NCC1] = 
    m_table_dirty[GR_TEXTABLE_PALETTE] = true;

    m_valid = false;
    m_chromakey_mode = GR_CHROMAKEY_DISABLE;
    m_ncc_select = GR_NCCTABLE_NCC0;
    FxU32 size = db->GetMemSize()/OpenGL.MultiTextureTMUs;
    m_tmu_startaddr = tmu*size;
    m_tmu_endaddr = (tmu+1)*size-1;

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
}

PGTexture::~PGTexture( void )
{
}

void PGTexture::DownloadMipMap( FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info )
{
    ENSURE_GLCONTEXT();

    if(m_tmu != 0)
        LOGW(TEXTURE, "DownloadMipMap: tmu %d used\n", m_tmu);
    
    FxU32 mip_size = MipMapMemRequired( info->smallLod, 
                                        info->aspectRatio, 
                                        info->format );
    FxU32 mip_offset = startAddress + TextureMemRequired( evenOdd, info );
    
    if ( info->format == GR_TEXFMT_BGRA_8888 )
    {
        // Glidos never defines an extension texture unless it intends to use
        // it, so we can create the OpenGL texture here and not bother to
        // copy anything to the virtual glide texture memory
        TexValues  texVals;

        texVals.width = texInfo[ info->aspectRatio ][ info->largeLod ].width;
        texVals.height = texInfo[ info->aspectRatio ][ info->largeLod ].height;
        texVals.nPixels = texInfo[ info->aspectRatio ][ info->largeLod ].numPixels;
        texVals.lod = 0;

        m_db->WipeRange( startAddress, mip_offset);

        const TexDB::Record* r = m_db->Add(m_tmu, startAddress, mip_offset, info);

        r->glide_sclamp = Glide.State.SClampMode[m_tmu];
        r->glide_tclamp = Glide.State.TClampMode[m_tmu];
        r->glide_minfilter = Glide.State.MinFilterMode[m_tmu];
        r->glide_magfilter = Glide.State.MagFilterMode[m_tmu];

        glBindTexture( GL_TEXTURE_2D, r->texNum );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, OpenGL.SClampMode[m_tmu] );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, OpenGL.TClampMode[m_tmu] );
    
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, OpenGL.MinFilterMode[m_tmu] );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, OpenGL.MagFilterMode[m_tmu] );

        if ( GLExt._GL_SGIS_generate_mipmap )
            glTexParameteri( GL_TEXTURE_2D, GL_GENERATE_MIPMAP_SGIS, true );

        static int genmip = CFG_GetInt("texture.GenMipMaps");
        OGL_LOAD_CREATE_TEXTURE( 4, GL_BGRA, GL_UNSIGNED_BYTE, info->data );
    }
    else
    {
        //some clients assumed unified texture memroy space,
        //they will sumup the spaces of each TMU, and use tmu0 to access the whole space
        if ( mip_offset <= m_db->GetMemSize() ) //if ( mip_offset <= m_tmu_endaddr )
        {
            memcpy( m_db->GetMem() + mip_offset - mip_size, info->data, mip_size );
        }
        else
            LOGE(TEXTURE, "DownloadMipMap: mem out of range: a=%x s=%x e=%x, tmu=%x,%x\n", startAddress, mip_size, mip_offset, m_tmu_startaddr, m_tmu_endaddr);
        
        // Any texture based on memory crossing this range
        // is now out of date
        m_db->WipeRange( startAddress, mip_offset);
    }

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        if ( info->smallLod == info->largeLod )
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
    }
}

void PGTexture::DownloadMipMapPartial( FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info, int start, int end )
{
    if(m_tmu != 0)
        LOGW(TEXTURE, "DownloadMipMap: tmu %d used\n", m_tmu);

    // Glidos has different handling of grTexDownload, so keep it
    if ( info->format == GR_TEXFMT_BGRA_8888 )
    {
        DownloadMipMap( startAddress, evenOdd, info );
        return;
    }

    FxU32 mip_size = MipMapMemRequired( info->smallLod, 
                                        info->aspectRatio, 
                                        info->format );
    FxU32 mip_offset = startAddress + TextureMemRequired( evenOdd, info );

 
    if ( mip_offset <= m_db->GetMemSize() ) //if ( mip_offset <= m_tmu_endaddr )
    {
        int stride = texInfo[ info->aspectRatio ][ info->smallLod ].width;
        if (info->format >= GR_TEXFMT_16BIT)
            stride *= 2;
        FxU8 *mip_memory = m_db->GetMem() + mip_offset - mip_size;
        memcpy( mip_memory + start * stride, info->data, (end - start + 1) * stride );

        m_db->WipeRange( startAddress, mip_offset);
    }
    else
        LOGE(TEXTURE, "DownloadMipMapPartial: mem out of range: a=%x s=%x e=%x, sr=%x, er=%x fmt=%x aspect=%x, lod=%x tmu=%x,%x\n", 
            startAddress, mip_size, mip_offset, start, end, info->format, info->aspectRatio, info->smallLod, m_tmu_startaddr, m_tmu_endaddr);
}

void PGTexture::ApplyClampFilterChanges() //apply TMU changes to all existed texture bound to this TMU
{
    LOGD(TEXTURE, "ApplyClampFilterChanges\n");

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
        //skip useless texture binds
        if(TexDB_TMU[m_tmu]->glide_sclamp != Glide.State.SClampMode[m_tmu] ||
            TexDB_TMU[m_tmu]->glide_tclamp != Glide.State.TClampMode[m_tmu] ||
            TexDB_TMU[m_tmu]->glide_minfilter != Glide.State.MinFilterMode[m_tmu] ||
            TexDB_TMU[m_tmu]->glide_magfilter != Glide.State.MagFilterMode[m_tmu])
        {
            LOGM(TEXTURE, "chaning texture clamp & filter mode r=%x s=%x:%x t=%x:%x min=%x:%x mag=%x:%x.\n",
                TexDB_TMU[m_tmu], TexDB_TMU[m_tmu]->glide_sclamp, Glide.State.SClampMode[m_tmu],
                TexDB_TMU[m_tmu]->glide_tclamp, Glide.State.TClampMode[m_tmu],
                TexDB_TMU[m_tmu]->glide_minfilter, Glide.State.MinFilterMode[m_tmu],
                TexDB_TMU[m_tmu]->glide_magfilter,Glide.State.MagFilterMode[m_tmu]);

            GLuint oldbinding;
            glGetIntegerv( GL_TEXTURE_BINDING_2D, (GLint*)&oldbinding);

            glBindTexture( GL_TEXTURE_2D, TexDB_TMU[m_tmu]->texNum);

            if(TexDB_TMU[m_tmu]->glide_sclamp != Glide.State.SClampMode[m_tmu])
            {
                glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, OpenGL.SClampMode[m_tmu] );
                TexDB_TMU[m_tmu]->glide_sclamp = Glide.State.SClampMode[m_tmu];
            }
            if(TexDB_TMU[m_tmu]->glide_tclamp != Glide.State.TClampMode[m_tmu])
            {
                glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, OpenGL.TClampMode[m_tmu] );
                TexDB_TMU[m_tmu]->glide_tclamp = Glide.State.TClampMode[m_tmu];
            }
            if(TexDB_TMU[m_tmu]->glide_minfilter != Glide.State.MinFilterMode[m_tmu])
            {
                glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, OpenGL.MinFilterMode[m_tmu] );
                TexDB_TMU[m_tmu]->glide_minfilter = Glide.State.MinFilterMode[m_tmu];
            }
            if(TexDB_TMU[m_tmu]->glide_magfilter != Glide.State.MagFilterMode[m_tmu])
            {
                glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, OpenGL.MagFilterMode[m_tmu] );
                TexDB_TMU[m_tmu]->glide_magfilter = Glide.State.MagFilterMode[m_tmu];
            }

            glBindTexture( GL_TEXTURE_2D, oldbinding );
        }
    }
    #endif
}

void PGTexture::Source( FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info )
{
    m_startAddress = startAddress;
    m_evenOdd = evenOdd;
    m_info = *info;

    m_wAspect = texAspects[ info->aspectRatio ].w;
    m_hAspect = texAspects[ info->aspectRatio ].h;

    m_valid = ( ( startAddress + TextureMemRequired( evenOdd, info ) ) <= m_db->GetMemSize() );
    TexDB_TMU[m_tmu] = NULL;
    //m_valid = ( ( startAddress + TextureMemRequired( evenOdd, info ) ) <= m_tmu_endaddr );
    if(!m_valid)
        LOGE(TEXTURE, "invalid texture mem: %x %x, tmu%d:%x\n", startAddress, TextureMemRequired( evenOdd, info ), m_tmu, m_db->GetMemSize());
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
        if(IsReady() && (m_info.format == GR_TEXFMT_P_8 || m_info.format == GR_TEXFMT_AP_88))
            Reapply(); //re-apply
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

        if(IsReady() && m_ncc_select == type && 
            ((m_info.format == GR_TEXFMT_YIQ_422 ) || 
            (m_info.format == GR_TEXFMT_AYIQ_8422))
        )
        {
            Reapply(); //re-apply
        }
    }
}

bool PGTexture::MakeReady( void )
{
    static int genmip = CFG_GetInt("texture.GenMipMaps");
    FxU8        * data;
    TexValues   texVals;
    FxU32       size;
    FxU32       hash;
    int         table_index;
    bool        use_mipmap_ext;
    bool        dirty;

    if( ! m_valid )
    {
        return false;
    }

    ENSURE_GLCONTEXT();

    if(IsReady()) //last source not changed
    {
        ApplyClampFilterChanges();
        return true;
    }

    data             = m_db->GetMem() + m_startAddress;
    size             = TextureMemRequired( m_evenOdd, &m_info );
    use_mipmap_ext   = ( GLExt._GL_SGIS_generate_mipmap || genmip );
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
            use_mipmap_ext = false;
        }
        table_index = GR_TEXTABLE_PALETTE;
        break;
    case GR_TEXFMT_AP_88:
        table_index = GR_TEXTABLE_PALETTE;
        break;
    case GR_TEXFMT_YIQ_422:
    case GR_TEXFMT_AYIQ_8422:
        table_index = m_ncc_select;
        break;
    }

    const TexDB::Record* r = m_db->Find(m_startAddress);
    if(r && (r->info.format != m_info.format || r->info.largeLod != m_info.largeLod || r->info.aspectRatio != m_info.aspectRatio) )
        r = NULL; //texture dirty, wipe later
    dirty = (!r);

    //check hash (content) dirty: whether to update content
    if(table_index != -1)
    {
        UpdateTableHash( table_index );
        hash = m_table_hash[table_index];
        if(GLExt._GL_EXT_paletted_texture && m_info.format == GR_TEXFMT_P_8 && r) //no need update content, just palette upated
            r->hash = hash;
        dirty = dirty || (r->hash != hash);
        //if(dirty && r)
        //    LOGW(TEXTURE, "hash changed: f=%x hash=%x texhash=%x\n", m_info.format, r->hash, hash);
    }

    // See if we already have an OpenGL texture to match this
    if (!dirty)
    {
        if(m_tmu != GR_TMU0)
        {
            assert(p_glActiveTextureARB);
            p_glActiveTextureARB( GL_TEXTURE0_ARB + m_tmu);
        }
        glBindTexture( GL_TEXTURE_2D, r->texNum );

        if(r->glide_sclamp != Glide.State.SClampMode[m_tmu])
        {
            glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, OpenGL.SClampMode[m_tmu] );
            r->glide_sclamp = Glide.State.SClampMode[m_tmu];
        }
        if(r->glide_tclamp != Glide.State.TClampMode[m_tmu])
        {
            glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, OpenGL.TClampMode[m_tmu] );
            r->glide_tclamp = Glide.State.TClampMode[m_tmu];
        }
        if(r->glide_minfilter != Glide.State.MinFilterMode[m_tmu])
        {
            glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, OpenGL.MinFilterMode[m_tmu] );
            r->glide_minfilter = Glide.State.MinFilterMode[m_tmu];
        }
        if(r->glide_magfilter != Glide.State.MagFilterMode[m_tmu])
        {
            glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, OpenGL.MagFilterMode[m_tmu] );
            r->glide_magfilter = Glide.State.MagFilterMode[m_tmu];
        }
    }
    else
    {
        if(!r)
        {
            // Any existing textures crossing this memory range
            // is unlikely to be used, so remove the OpenGL version
            // of them
            m_db->WipeRange( m_startAddress, m_startAddress + size);

            // Add this new texture to the data base
            r = m_db->Add( m_tmu, m_startAddress, m_startAddress + size, &m_info);
        }

        r->hash = hash;
        r->glide_sclamp = Glide.State.SClampMode[m_tmu];
        r->glide_tclamp = Glide.State.TClampMode[m_tmu];
        r->glide_minfilter = Glide.State.MinFilterMode[m_tmu];
        r->glide_magfilter = Glide.State.MagFilterMode[m_tmu];

        if(m_tmu != GR_TMU0)
        {
            assert(p_glActiveTextureARB);
            p_glActiveTextureARB( GL_TEXTURE0_ARB + m_tmu);
        }
        glBindTexture( GL_TEXTURE_2D, r->texNum );

        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, OpenGL.SClampMode[m_tmu] );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, OpenGL.TClampMode[m_tmu] );
    
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, OpenGL.MinFilterMode[m_tmu] );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, OpenGL.MagFilterMode[m_tmu] );
    
        if( use_mipmap_ext )
        {
            glTexParameteri( GL_TEXTURE_2D, GL_GENERATE_MIPMAP_SGIS, true );
        }

        switch ( m_info.format )
        {
        case GR_TEXFMT_RGB_565:
            if ( m_chromakey_mode )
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
                if ( GLExt._GL_SGIS_generate_mipmap || genmip)
                {
                    genPaletteMipmaps( texVals.width, texVals.height, data );
                }
            }
            else
            {
                LOGD(TEXTURE, "emulating P_8\n");
                ConvertP8to8888( data, m_tex_temp, texVals.nPixels, m_palette );
                OGL_LOAD_CREATE_TEXTURE( 4, GL_BGRA_EXT, GL_UNSIGNED_BYTE, m_tex_temp );
            }
            break;
            
        case GR_TEXFMT_AP_88:
            LOGD(TEXTURE, "emulating AP_88\n");
            ConvertAP88to8888( (FxU16*)data, m_tex_temp, texVals.nPixels, m_palette );
            OGL_LOAD_CREATE_TEXTURE( 4, GL_BGRA_EXT, GL_UNSIGNED_BYTE, m_tex_temp );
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
            glTexImage2D( GL_TEXTURE_2D, texVals.lod, 2, texVals.width, texVals.height, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, m_tex_temp );
            if ( !GLExt._GL_SGIS_generate_mipmap && genmip )
            {
                gluBuild2DMipmaps( GL_TEXTURE_2D, 2, texVals.width, texVals.height, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, m_tex_temp );
            }
#endif
            break;
            
        case GR_TEXFMT_8BIT: //GR_TEXFMT_RGB_332
            OGL_LOAD_CREATE_TEXTURE( 3, GL_RGB, GL_UNSIGNED_BYTE_3_3_2_EXT, data );
            break;
            
        case GR_TEXFMT_16BIT: //GR_TEXFMT_ARGB_8332:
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
            
        case GR_TEXFMT_RSVD0:
        case GR_TEXFMT_RSVD1:
        case GR_TEXFMT_RSVD2:
            LOGE(TEXTURE, "grTexDownloadMipMapLevel - Unsupported format(%d)\n", m_info.format );
            memset( m_tex_temp, 255, texVals.nPixels * 2 );
            OGL_LOAD_CREATE_TEXTURE( 1, GL_LUMINANCE, GL_UNSIGNED_BYTE, m_tex_temp );
            break;
        }
    }
    
    //glDisable( GL_TEXTURE_2D );
    if(m_tmu != GR_TMU0 && p_glActiveTextureARB)
        p_glActiveTextureARB( GL_TEXTURE0_ARB);

    TexDB_TMU[m_tmu] = r;
    return true;
}

FxU32 PGTexture::LodOffset( FxU32 evenOdd, GrTexInfo *info )
{
    FxU32   total = 0;
    GrLOD_t i;

    for( i = info->largeLod; i < info->smallLod; i++ )
    {
        total += MipMapMemRequired( i, info->aspectRatio, info->format );
    }

    total = ( total + 7 ) & ~7;

    return total;
}

FxU32 PGTexture::TextureMemRequired( FxU32 evenOdd, GrTexInfo *info )
{
    //
    // If the format is one of these:
    // GR_TEXFMT_RGB_332, GR_TEXFMT_YIQ_422, GR_TEXFMT_ALPHA_8
    // GR_TEXFMT_INTENSITY_8, GR_TEXFMT_ALPHA_INTENSITY_44, GR_TEXFMT_P_8
    // Reduces the size by 2
    //
    
    // The extension format doesn't use Glide texture memory, but its
    // convenient to pretend it does because of the way TexDB works.
    if( info->format == GR_TEXFMT_BGRA_8888)
        return 2048;

    return nSquareTexLod[ info->format <= GR_TEXFMT_RSVD1 ][ info->aspectRatio ][ info->largeLod ][ info->smallLod ];
}

FxU32 PGTexture::MipMapMemRequired( GrLOD_t lod, GrAspectRatio_t aspectRatio, GrTextureFormat_t format )
{
    //
    // If the format is one of these:
    // GR_TEXFMT_RGB_332, GR_TEXFMT_YIQ_422, GR_TEXFMT_ALPHA_8
    // GR_TEXFMT_INTENSITY_8, GR_TEXFMT_ALPHA_INTENSITY_44, GR_TEXFMT_P_8
    // Reduces the size by 2
    //

    // The extension format doesn't use Glide texture memory, but its
    // convenient to pretend it does because of the way TexDB works.
    if( format == GR_TEXFMT_BGRA_8888)
        return 2048;

    return nSquareLod[ format > GR_TEXFMT_RSVD1 ][ aspectRatio ][ lod ];
}

void PGTexture::GetTexValues( TexValues * tval )
{
    tval->width = texInfo[ m_info.aspectRatio ][ m_info.largeLod ].width;
    tval->height = texInfo[ m_info.aspectRatio ][ m_info.largeLod ].height;
    tval->nPixels = texInfo[ m_info.aspectRatio ][ m_info.largeLod ].numPixels;
    tval->lod = 0;
}

void PGTexture::Clear( void )
{

}

void PGTexture::GetAspect( float *hAspect, float *wAspect )
{
    *hAspect = m_hAspect;
    *wAspect = m_wAspect;
}

void PGTexture::ChromakeyValue( GrColor_t value )
{
    m_chromakey_value_8888 = value & 0x00ffffff;
    m_chromakey_value_565  = (FxU16)( ( value & 0x00F80000 ) >> 8 |
                                      ( value & 0x0000FC00 ) >> 5 |
                                      ( value & 0x000000F8 ) >> 3 );
    m_table_dirty[GR_TEXTABLE_PALETTE] = true;
}

void PGTexture::ChromakeyMode( GrChromakeyMode_t mode )
{
    m_chromakey_mode = mode;
    m_table_dirty[GR_TEXTABLE_PALETTE] = true;
}

void PGTexture::UpdateTableHash( GrTexTable_t type )
{
    FxU32   hash;
    int     i;
    //TODO: needs shaders to emulate palette, or we better need a tex cache for each palette in TexDB.
    static FxBool IgnorePaletteChange = false;//CFG_GetInt("texture.IgnorePaletteChange");
    
    if ( m_table_dirty[type] )
    {
        hash = 0;
        if(type == GR_TEXTABLE_PALETTE)
        {
            for ( i = 0; i < 256; i++ )
            {
                if ( ( m_chromakey_mode ) && 
                    ( ( m_palette[i] & 0x00ffffff ) == m_chromakey_value_8888 ) )
                {
                    m_palette[i] &= 0x00ffffff;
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
        if(update && IsReady() &&
            ((m_info.format == GR_TEXFMT_YIQ_422 ) || 
            (m_info.format == GR_TEXFMT_AYIQ_8422))
        )
        {
            Reapply();
        }
    }
}
