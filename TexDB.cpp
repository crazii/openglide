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
        if(lhs->startAddress < rhs->startAddress)
            return true;
        else if(lhs->startAddress > rhs->startAddress)
            return false;
        else if(lhs->info.format < rhs->info.format)
            return true;
        else if(lhs->info.format > rhs->info.format)
            return false;
        else if(lhs->info.largeLod < rhs->info.largeLod)
            return true;
        else if(lhs->info.largeLod > rhs->info.largeLod)
            return false;
        else
            return lhs->info.aspectRatio < rhs->info.aspectRatio;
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
    memory = new FxU8[MemorySize];

    m_first = new TexDBData[ numberOfTexSections ];
}

TexDB::~TexDB( void )
{
    delete[] m_first;
    delete[] memory;
}

const TexDB::Record * TexDB::Find(FxU32 startAddress, GrTexInfo *info)
{
    FxU32   sect = startAddress >> ADDR_SHIFT;
    const TexDBData& d = m_first[sect];

    TexDB::Record dummy(startAddress, info);
    
    CIter i = d.find(&dummy);
    if( i != d.end() )
        return *i;

    LOGD(UTEX,  "Tex not found\n" );
    return NULL;
}

void TexDB::WipeRange(FxU32 startAddress, FxU32 endAddress)
{
    FxU32   stt_sect;
    FxU32   end_sect;

    stt_sect = startAddress >> ADDR_SHIFT;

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
                LOGD(UTEX,  "Wipe tex %d\n", r->texNum );

                for(int tmu = 0; tmu < OPENGLIDE_NUM_TMU; ++tmu)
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
        LOGE(DEFAULT|TEXTURE, "TexDB::Add: same record exist: tmu=%x a=%x e=%x f=%x l=%x aspect=%x\n", 
            tmu, startAddress, endAddress, info->format, info->largeLod, info->aspectRatio);
        delete r;
        return NULL; //make it crash. should not go to this point.
    }

    LOGD(UTEX, "Add tex %d\n", r->texNum );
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

TexDB::Record::Record(FxU32 addr, GrTexInfo *inf)
{
    startAddress = addr;
    info = *inf;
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

void TexDB_FilterClampChanger::prepare()
{
    glGetIntegerv( GL_TEXTURE_BINDING_2D, (GLint*)&old_binding ); 
}

void TexDB_FilterClampChanger::visit(const TexDB::Record* record)
{
    GrChipID_t tmu = record->tmu;
    glBindTexture( GL_TEXTURE_2D, record->texNum);
    
    if(record->glide_sclamp != Glide.State.SClampMode[tmu])
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, OpenGL.SClampMode[tmu] );
        record->glide_sclamp = Glide.State.SClampMode[tmu];
    }
    if(record->glide_tclamp != Glide.State.TClampMode[tmu])
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, OpenGL.TClampMode[tmu] );
        record->glide_tclamp = Glide.State.TClampMode[tmu];
    }
    if(record->glide_minfilter != Glide.State.MinFilterMode[tmu])
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, OpenGL.MinFilterMode[tmu] );
        record->glide_minfilter = Glide.State.MinFilterMode[tmu];
    }
    if(record->glide_magfilter != Glide.State.MagFilterMode[tmu])
    {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, OpenGL.MagFilterMode[tmu] );
        record->glide_magfilter = Glide.State.MagFilterMode[tmu];
    }
}

void TexDB_FilterClampChanger::endvisit()
{
    glBindTexture( GL_TEXTURE_2D, old_binding );
}
