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

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

TexDB::TexDB( unsigned int MemorySize )
{
    memSize = MemorySize;
    numberOfTexSections = MemorySize >> 15; // ( 32 * 1024 );
    memory = new FxU8[MemorySize];

    m_first = new Record*[ numberOfTexSections ];

    for ( unsigned int i = 0; i < numberOfTexSections; i++ )
    {
        m_first[ i ] = NULL;
    }
}

TexDB::~TexDB( void )
{
    Record * r;

    for ( unsigned int i = 0; i < numberOfTexSections; i++ )
    {
        r = m_first[ i ];
        
        while ( r != NULL )
        {
            Record * tmp = r;
            r = r->next;
            delete tmp;
        }
    }
    delete[] m_first;
    delete[] memory;
}

const TexDB::Record * TexDB::Find(FxU32 startAddress, GrTexInfo *info)
{
    Record  * r;
    FxU32   sect = startAddress >> 15; // ( 32 * 1024 );

    for ( r = m_first[ sect ]; r != NULL; r = r->next )
    {
        if ( r->Match( startAddress, info) )
        {
            LOGD(UTEX,  "Found tex %d\n", r->texNum );
            return r;
        }
    }

    LOGD(UTEX,  "Tex not found\n" );
    return NULL;
}

void TexDB::WipeRange(FxU32 startAddress, FxU32 endAddress)
{
    Record  ** p;
    FxU32   stt_sect;
    FxU32   end_sect;

    stt_sect = startAddress >> 15; // ( 32 * 1024 );

   /*
    * Textures can be as large as 128K, so
    * one that starts 3 sections back can
    * extend into this one.
    */
    if ( stt_sect < 4 )
    {
        stt_sect = 0;
    }
    else
    {
        stt_sect -= 4;
    }
 
    end_sect = endAddress >> 15; // ( 32 * 1024 );

    if ( end_sect >= numberOfTexSections )
    {
        end_sect = numberOfTexSections - 1;
    }

    for ( FxU32 i = stt_sect; i <= end_sect; i++ )
    {
        p = &( m_first[ i ] );
        while ( *p != NULL )
        {
            Record * r = *p;
            
            if ( ( startAddress < r->endAddress ) && 
                 ( r->startAddress < endAddress ) )
            {
                *p = r->next;

                LOGD(UTEX,  "Wipe tex %d\n", r->texNum );

                for(int tmu = 0; tmu < OPENGLIDE_NUM_TMU; ++tmu)
                {
                    if(TexDB_TMU[tmu] == r)
                        TexDB_TMU[tmu] = NULL;
                }
                delete r;
            }
            else
            {
                p = &(r->next);
            }
        }
    }
}

const TexDB::Record *  TexDB::Add( GrChipID_t tmu, FxU32 startAddress, FxU32 endAddress, GrTexInfo *info)
{
    Record  *r = new Record( );
    FxU32   sect;

    sect = startAddress >> 15; // 32 * 1024

    r->startAddress = startAddress;
    r->endAddress = endAddress;
    r->info = *info;
    r->hash = 0;
    r->tmu = tmu;

    r->next = m_first[ sect ];
    m_first[ sect ] = r;

    LOGD(UTEX, "Add tex %d\n", r->texNum );
	return r;
}


void TexDB::Clear( void )
{
    Record  * r;

    for ( unsigned int i = 0; i < numberOfTexSections; i++ )
    {
        r = m_first[ i ];
        
        while ( r != NULL )
        {
            Record *tmp = r;
            r = r->next;
            delete tmp;
        }

        m_first[ i ] = NULL;
    }
}

void TexDB::VisitRecords(IRecordVisitor* v)
{
    v->prepare();
    for(unsigned i = 0; i < numberOfTexSections; ++i)
    {
        for (Record* r = m_first[ i ]; r != NULL; r = r->next )
        {
            v->visit(r);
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

TexDB::Record::~Record( void )
{
    ENSURE_GLCONTEXT();

   glDeleteTextures( 1, &texNum );

}

bool TexDB::Record::Match( FxU32 stt, GrTexInfo *inf)
{
   return ( ( startAddress == stt ) && 
            ( inf->largeLod == info.largeLod ) && 
            ( inf->aspectRatio == info.aspectRatio ) && 
            ( inf->format == info.format )
			);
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
