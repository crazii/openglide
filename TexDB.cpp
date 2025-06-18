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

GrTexInfo * TexDB::Find( FxU32 startAddress, GrTexInfo *info, FxU32 hash, 
                  GLuint *pTexNum, TexMode** ppMode, GLuint *pTex2Num, bool *pal_change )
{
    Record  * r;
    FxU32   sect = startAddress >> 15; // ( 32 * 1024 );

    for ( r = m_first[ sect ]; r != NULL; r = r->next )
    {
        if ( r->Match( startAddress, info, ( pal_change == NULL ) ? hash : 0 ) )
        {
            *pTexNum = r->texNum;
            *ppMode = &r->mode;

            if ( pTex2Num )
            {
                *pTex2Num = r->tex2Num;
            }

            if ( ( pal_change != NULL ) && ( r->hash != hash ) )
            {
                r->hash = hash;
                *pal_change = true;
            }

            LOGD(UTEX,  "Found tex %d\n", r->texNum );
            return &r->info;
        }
    }

    LOGD(UTEX,  "Tex not found\n" );

    return NULL;
}

void TexDB::WipeRange(FxU32 startAddress, FxU32 endAddress, FxU32 hash)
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
                 ( r->startAddress < endAddress ) && 
                 ( ( hash == 0 ) || ( r->hash == hash ) ) )
            {
                *p = r->next;

                LOGD(UTEX,  "Wipe tex %d\n", r->texNum );

                delete r;
            }
            else
            {
                p = &(r->next);
            }
        }
    }
}

void TexDB::Add( GrChipID_t tmu, FxU32 startAddress, FxU32 endAddress, GrTexInfo *info, TexMode** ppmode, FxU32 hash, GLuint *pTexNum, GLuint *pTex2Num )
{
    Record  *r = new Record( pTex2Num != NULL );
    FxU32   sect;

    sect = startAddress >> 15; // 32 * 1024

    r->startAddress = startAddress;
    r->endAddress = endAddress;
    r->info = *info;
    r->hash = hash;
    r->tmu = tmu;
    r->mode = **ppmode;
    *ppmode = &r->mode;

    r->next = m_first[ sect ];
    m_first[ sect ] = r;

    LOGD(UTEX, "Add tex %d\n", r->texNum );

    *pTexNum = r->texNum;

    if ( pTex2Num )
    {
        *pTex2Num = r->tex2Num;
    }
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

TexDB::Record::Record( bool two_tex )
{
    ENSURE_GLCONTEXT();

   glGenTextures( 1, &texNum );

   if ( two_tex )
   {
         glGenTextures( 1, &tex2Num );
   }
   else
   {
         tex2Num = 0;
   }
}

TexDB::Record::~Record( void )
{
    ENSURE_GLCONTEXT();

   glDeleteTextures( 1, &texNum );

   if ( tex2Num != 0 )
   {
         glDeleteTextures( 1, &tex2Num );
   }
}

bool TexDB::Record::Match( FxU32 stt, GrTexInfo *inf, FxU32 h )
{
   return ( ( startAddress == stt ) && 
            ( inf->largeLod == info.largeLod ) && 
            ( inf->aspectRatio == info.aspectRatio ) && 
            ( inf->format == info.format ) && 
            ( ( hash == h ) || ( h == 0 ) ) );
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
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, OpenGL.SClampMode[tmu] );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, OpenGL.TClampMode[tmu] );

    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, OpenGL.MinFilterMode[tmu] );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, OpenGL.MagFilterMode[tmu] );
}

void TexDB_FilterClampChanger::endvisit()
{
    glBindTexture( GL_TEXTURE_2D, old_binding );
}
