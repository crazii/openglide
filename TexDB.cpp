//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*           implementation of the TexDB class
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#include "OpenGlide.h"
#include "TexDB.h"
#include "GLExtensions.h"
#ifndef _MSC_VER
#undef min
#undef max
#endif
#include <set>

using namespace std;

#define ADDR_SHIFT 19 // ( 4 * 128 * 1024 ) per group, for minimal 4 textures with 256x256x16bit 

struct RecordDataCmp
{
    bool operator()(const TexDB::Record* lhs, const TexDB::Record* rhs) const
    {
        //for texture mmeory, only adress should bed used as key
        return lhs->startAddress < rhs->startAddress;
    }
};


typedef set<TexDB::Record*, RecordDataCmp> RecordData; //needs a pointer to avoid default ctor of Record, which will call glGenTexture
typedef RecordData::iterator Iter;
typedef RecordData::const_iterator CIter;

struct TexDBData : public RecordData
{
};

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

TexDB::TexDB( unsigned int MemorySize )
{
    memSize = MemorySize;
    numberOfTexSections = MemorySize >> ADDR_SHIFT; 
    data = new FxU8[MemorySize+64]; //the alignment is not really necessary.
    memory = (FxU8*)ALIGN((FxU)data, 64);

    m_first = new TexDBData[ numberOfTexSections ];

    maxTexMem = (Glide.VoodooType == 4) ? 2048*2048*4 /*16M, Napalm 2048 RGBA8888-32bpp*/ : 256*256*2 /*128K, 256x256 16bpp*/;
    //add possible full mip size. s/4 + s/16 + s/64 ... approximately s/3
    maxTexMem += maxTexMem/3;
}

TexDB::~TexDB( void )
{
    Clear();
    delete[] m_first;
    delete[] data;
}

const TexDB::Record * TexDB::Find(FxU32 startAddress)
{
    FxU32   sect = startAddress >> ADDR_SHIFT;
    const TexDBData& d = m_first[sect];

    TexDB::Record key(startAddress);
    
    CIter i = d.find(&key);
    if( i != d.end() )
        return *i;

    //LOGD(UTEX,  "Tex not found\n" );
    return NULL;
}

void TexDB::WipeRange(FxU32 startAddress, FxU32 endAddress, const Record* ref)
{
    FxU32   stt_sect;
    FxU32   end_sect;

    stt_sect = startAddress >> ADDR_SHIFT;
    
    //debug
    LOGD(UTEX, "wipe range %x %x %x\n", startAddress, endAddress, startAddress&((1<<ADDR_SHIFT)-1) );
    //memset(memory + startAddress, 0, endAddress-startAddress);

    if(ref && ref->endAddress >= endAddress) //this record covers the range, erase it only
    {
        assert(ref->startAddress == startAddress);

        size_t n = m_first[stt_sect].erase( (Record*)ref);
        LOGD(UTEX,  "Wipe single tex %d a=%x e=%x, result=%d\n", ref->texNum, ref->startAddress, ref->endAddress, n);
        assert(n == 1);

        for(int tmu = 0; tmu < OG_NUM_TMU; ++tmu)
        {
            if(TexDB_TMU[tmu] == ref)
            {
                if(tmu != GR_TMU0)
                    p_glActiveTextureARB(GL_TEXTURE0_ARB+tmu);
                glBindTexture(GL_TEXTURE_2D, 0);
                TexDB_TMU[tmu] = NULL;
                if(tmu != GR_TMU0)
                    p_glActiveTextureARB(GL_TEXTURE0_ARB);
            }
        }
        delete ref;
        return;
    }

   /*
    * Textures can be as large as 128K, so
    * one that starts sections back can
    * extend into this one.
    */
    FxU32 span = ((maxTexMem) >> ADDR_SHIFT) + ((startAddress&((1<<ADDR_SHIFT)-1)) < maxTexMem);
    span = min(stt_sect, span);
    {
        FxU32 start = stt_sect - span;
        while( start < stt_sect)
        {
            TexDBData& d = m_first[ start ];
            if( d.empty() || (*d.rbegin())->endAddress < startAddress ) ++start;
            else break;
        }
        stt_sect = start;
    }
 
    end_sect = endAddress >> ADDR_SHIFT;
    if ( end_sect >= numberOfTexSections )
        end_sect = numberOfTexSections - 1;

    // #define UTEX DEFAULT
    // LOGD(UTEX, "wipe sect range: %d-%d\n", stt_sect, end_sect);
    // int count = 0;

    for ( FxU32 i = stt_sect; i <= end_sect; i++ )
    {
        TexDBData& d = m_first[ i ];
        for(Iter it = d.begin(); it != d.end(); )
        {
            Record * r = *it;
            if ( r->startAddress < endAddress)
            {
                if(r->endAddress > startAddress)
                {
                    LOGD(UTEX, "Wipe tex %d a=%x e=%x\n", r->texNum, r->startAddress, r->endAddress);

                    for(int tmu = 0; tmu < OG_NUM_TMU; ++tmu)
                    {
                        if(TexDB_TMU[tmu] == r)
                        {
                            if(tmu != GR_TMU0)
                                p_glActiveTextureARB(GL_TEXTURE0_ARB+tmu);
                            glBindTexture(GL_TEXTURE_2D, 0);
                            TexDB_TMU[tmu] = NULL;
                            if(tmu != GR_TMU0)
                                p_glActiveTextureARB(GL_TEXTURE0_ARB);
                        }
                    }

                    #if (__cplusplus >= 201103L) || defined(_MSC_VER)
                    it = d.erase(it);
                    #else
                    Iter ti = it;
                    ++ti;
                    d.erase(it);
                    it = ti;
                    #endif

                    delete r;
                }
                else
                    ++it;
                //++count;
            }
            else
                break;
        }
    }
    // LOGD(UTEX, "wpie iterated count=%d\n", count);
    // #undef UTEX
}

const TexDB::Record *  TexDB::Add( GrChipID_t tmu, FxU32 startAddress, FxU32 endAddress, GrTexInfo *info)
{

    FxU32   sect;
    sect = startAddress >> ADDR_SHIFT;

    Record* r = new Record( );
    r->startAddress = startAddress;
    r->endAddress = endAddress;
    r->info = *info;
    r->hash = 0;
    r->tmu = tmu;

    pair<Iter,bool> ret = m_first[ sect ].insert(r);
    if(!ret.second)
    {
        LOGE(UTEX|TEXTURE, "TexDB::Add: same record exist: tmu=%x a=%x e=%x f=%x l=%x aspect=%x\n", 
            tmu, startAddress, endAddress, info->format, 
            #ifndef GLIDE3
            info->largeLod, info->aspectRatio
            #else
            info->largeLodLog2, info->aspectRatioLog2
            #endif
        );
        delete r;
        return NULL; //make it crash. should not go to this point.
    }

    LOGD(UTEX, "Add tex tmu=%d id=%d a=%x e=%x\n", tmu, r->texNum, startAddress, endAddress);
	return r;
}


void TexDB::Clear( void )
{
    for ( unsigned int i = 0; i < numberOfTexSections; i++ )
    {
        RecordData& d = m_first[ i ];
        
        for(Iter iter = d.begin(); iter != d.end(); ++iter)
        {
            LOGD(UTEX, "delete tex: %d, tmu=%d a=%x e=%x\n", (*iter)->texNum, (*iter)->tmu, (*iter)->startAddress, (*iter)->endAddress);
            delete *iter;
        }
        d.clear();
    }
}

void TexDB::VisitRecords(IRecordVisitor* v)
{
    v->prepare();
    for(unsigned i = 0; i < numberOfTexSections; ++i)
    {
        RecordData& d = m_first[ i ];
        for(Iter it = d.begin(); it != d.end(); ++it)
        {
            v->visit(*it);
        }
    }
    v->endvisit();
}

// TexDB::Record Class implementation

TexDB::Record::Record( )
{
    //assert(GetContext()); //the context is garuanteed from outside, grTexDownloadMipmap*, PGTexture::MakeReady.
    glGenTextures( 1, &texNum );
    userdata_cleanup_fn = NULL;
}

TexDB::Record::Record(FxU32 addr)
{
    startAddress = addr;
    texNum = 0;
    userdata_cleanup_fn = NULL;
}

TexDB::Record::~Record( void )
{
    if(userdata_cleanup_fn)
        userdata_cleanup_fn(this);

    if(texNum)
    {
        //assert(GetContext());
        glDeleteTextures( 1, &texNum );
    }
}

//TexDB_FilterClampChanger helper class

//assume r->texNum is already bound
void TexDB_FilterClampChanger::setClampAndFilter(int tmu, const TexDB::Record* r)
{
    if(r->gl_sclamp != OpenGL.SClampMode[tmu])
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, OpenGL.SClampMode[tmu] );
        r->gl_sclamp = OpenGL.SClampMode[tmu];
    }
    if(r->gl_tclamp != OpenGL.TClampMode[tmu])
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, OpenGL.TClampMode[tmu] );
        r->gl_tclamp = OpenGL.TClampMode[tmu];
    }

    if(r->gl_minfilter != OpenGL.MinFilterMode[tmu])
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, OpenGL.MinFilterMode[tmu] );
        r->gl_minfilter = OpenGL.MinFilterMode[tmu];
    }
    if(r->gl_magfilter != OpenGL.MagFilterMode[tmu])
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, OpenGL.MagFilterMode[tmu] );
        r->gl_magfilter = OpenGL.MagFilterMode[tmu];
    }
}

void TexDB_FilterClampChanger::prepare()
{
    glGetIntegerv( GL_TEXTURE_BINDING_2D, (GLint*)&old_binding ); 
}

bool TexDB_FilterClampChanger::visit(const TexDB::Record* record)
{
    GrChipID_t tmu = record->tmu;
    glBindTexture( GL_TEXTURE_2D, record->texNum);

    TexDB_FilterClampChanger::setClampAndFilter(tmu, record);

    return true;
}

void TexDB_FilterClampChanger::endvisit()
{
    glBindTexture( GL_TEXTURE_2D, old_binding );
}
