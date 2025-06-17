//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                  TexDB Class Definition
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#ifndef __TEXDB_H__
#define __TEXDB_H__

#include "sdk2_glide.h"

class TexDB  
{
public:
    struct Record
    {
        FxU32 startAddress;
        FxU32 endAddress;
        GrTexInfo info;
        FxU32 hash;
        GLuint texNum;
        GLuint tex2Num;
        Record *next;

        Record( bool two_tex );
        ~Record( void );
        bool Match( FxU32 stt, GrTexInfo *inf, FxU32 h );
    };

    TexDB( unsigned int MemorySize );
    virtual ~TexDB( void );

    GrTexInfo * Find( FxU32 startAddress, GrTexInfo *info, FxU32 hash, 
               GLuint *pTexNum, GLuint *pTex2Num, bool *pal_change );
    void WipeRange( FxU32 startAddress, FxU32 endAddress, FxU32 hash );
    void Add( FxU32 startAddress, FxU32 endAddress, GrTexInfo *info, FxU32 hash, GLuint *pTexNum, GLuint *pTex2Num );
    void Clear( void );
    inline FxU32 GetMemSize() const {return memSize;}
    inline FxU8* GetMem() const {return memory;}

private:
    unsigned int numberOfTexSections;
    unsigned int memSize;
    FxU8*        memory;
    Record ** m_first;
};

extern TexDB* TDB;

#endif
