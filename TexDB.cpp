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
#undef min
#undef max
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
    //LOGD(UTEX, "wipe range %x %x\n", startAddress, endAddress);
    //memset(memory + startAddress, 0, endAddress-startAddress);

    if(ref && ref->startAddress == startAddress && ref->endAddress >= endAddress) //this record covers the range, erase it only
    {
        LOGD(UTEX,  "Wipe single tex %d a=%x e=%x\n", ref->texNum, ref->startAddress, ref->endAddress);
        m_first[stt_sect].erase( (Record*)ref);

        for(int tmu = 0; tmu < OG_NUM_TMU; ++tmu)
        {
            if(TexDB_TMU[tmu] == ref)
                TexDB_TMU[tmu] = NULL;
        }
        delete ref;
        return;
    }

   /*
    * Textures can be as large as 128K, so
    * one that starts 3 sections back can
    * extend into this one.
    */
    const int span = (128*1024 / ADDR_SHIFT) + 1;
    if ( stt_sect < span )
    {
        stt_sect = 0;
    }
    else
    {
        stt_sect -= span;
    }
 
    end_sect = endAddress >> ADDR_SHIFT;

    if ( end_sect >= numberOfTexSections )
    {
        end_sect = numberOfTexSections - 1;
    }

    for ( FxU32 i = stt_sect; i <= end_sect; i++ )
    {
        TexDBData& d = m_first[ i ];
        for(Iter i = d.begin(); i != d.end(); )
        {
            Record * r = *i;
            if ( ( startAddress < r->endAddress ) && 
                 ( r->startAddress < endAddress ) )
            {
                LOGD(UTEX,  "Wipe tex %d a=%x e=%x\n", r->texNum, r->startAddress, r->endAddress);

                for(int tmu = 0; tmu < OG_NUM_TMU; ++tmu)
                {
                    if(TexDB_TMU[tmu] == r)
                        TexDB_TMU[tmu] = NULL;
                }
                delete r;
                i = d.erase(i);
            }
            else
                ++i;
        }
    }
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
        
        while ( !d.empty() )
        {
            Iter i = d.begin();
            delete *i;
            d.erase(i);
        }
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
    ENSURE_GLCONTEXT();

    glGenTextures( 1, &texNum );
}

TexDB::Record::Record(FxU32 addr)
{
    startAddress = addr;
    texNum = 0;
}

TexDB::Record::~Record( void )
{
    if(texNum)
    {
        ENSURE_GLCONTEXT();
        glDeleteTextures( 1, &texNum );
    }
}

//TexDB_FilterClampChanger helper class

//assume r->texNum is already bound
void TexDB_FilterClampChanger::setClampAndFilter(int tmu, const TexDB::Record* r)
{
    if(r->glide_sclamp != Glide.State.SClampMode[tmu])
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, OpenGL.SClampMode[tmu] );
        r->glide_sclamp = Glide.State.SClampMode[tmu];
    }
    if(r->glide_tclamp != Glide.State.TClampMode[tmu])
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, OpenGL.TClampMode[tmu] );
        r->glide_tclamp = Glide.State.TClampMode[tmu];
    }

    bool mip_filter_changed = r->glide_mipmap_mode != Glide.State.MipMapMode[tmu] || r->glide_lodblend != Glide.State.LodBlend[tmu];

    if(r->glide_minfilter != Glide.State.MinFilterMode[tmu] || mip_filter_changed)
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, OpenGL.MinFilterMode[tmu] );
        r->glide_minfilter = Glide.State.MinFilterMode[tmu];
    }
    if(r->glide_magfilter != Glide.State.MagFilterMode[tmu])
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, OpenGL.MagFilterMode[tmu] );
        r->glide_magfilter = Glide.State.MagFilterMode[tmu];
    }
    
    if(mip_filter_changed)
    {
        r->glide_mipmap_mode = Glide.State.MipMapMode[tmu];
        r->glide_lodblend = Glide.State.LodBlend[tmu];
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
