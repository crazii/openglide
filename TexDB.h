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
    struct TexMode
    {
        //NOTE: these are Glide enums, not OpenGL
        FxU8 glide_sclamp;
        FxU8 glide_tclamp;
        FxU8 glide_minfilter;
        FxU8 glide_magfilter;
    };

    struct Record
    {
        FxU32 startAddress;
        FxU32 endAddress;
        GrTexInfo info;
        FxU32 hash;
        GLuint texNum;
        GLuint tex2Num;
        GrChipID_t tmu;
        TexMode mode;
        Record *next;

        Record( bool two_tex );
        ~Record( void );
        bool Match( FxU32 stt, GrTexInfo *inf, FxU32 h );
    };

    struct IRecordVisitor
    {
        virtual ~IRecordVisitor() {}
        virtual void prepare() {}
        virtual void endvisit() {}
        virtual void visit(const Record* record) = 0;
    };

    TexDB( unsigned int MemorySize );
    virtual ~TexDB( void );

    GrTexInfo * Find( FxU32 startAddress, GrTexInfo *info, FxU32 hash, 
               GLuint *pTexNum, TexMode** ppMode, GLuint *pTex2Num, bool *pal_change );
    void WipeRange( FxU32 startAddress, FxU32 endAddress, FxU32 hash );
    void Add( GrChipID_t tmu, FxU32 startAddress, FxU32 endAddress, GrTexInfo *info, TexMode** ppmode, FxU32 hash, GLuint *pTexNum, GLuint *pTex2Num );
    void Clear( void );
    void VisitRecords(IRecordVisitor* v);
    inline FxU32 GetMemSize() const {return memSize;}
    inline FxU8* GetMem() const {return memory;}

private:
    unsigned int numberOfTexSections;
    unsigned int memSize;
    FxU8*        memory;
    Record ** m_first;
};

extern TexDB* TDB;

struct TexDB_TMUVisitor : TexDB::IRecordVisitor
{
    GrChipID_t tmu;
	TexDB::IRecordVisitor* impl;
    virtual void prepare() {impl->prepare();}
    virtual void visit(const TexDB::Record* record)
    {
        if(record->tmu == tmu)
            impl->visit(record);
    }
    virtual void endvisit() {impl->endvisit();}
};

struct TexDB_InfoVisitor : TexDB::IRecordVisitor
{
    GrChipID_t tmu;
    GrTexInfo info;
    FxU32 start_addr;
    FxU32 end_addr;
    TexDB::IRecordVisitor* impl;
    virtual void prepare() {impl->prepare();}
    virtual void visit(const TexDB::Record* record)
    {
        if(record->tmu == tmu && 
            record->info.largeLod == info.largeLod && 
            record->info.aspectRatio == info.aspectRatio && 
            record->info.format == info.format &&
            record->startAddress == start_addr &&
            record->endAddress == end_addr)
        {
            impl->visit(record);
        }
    }
    virtual void endvisit() {impl->endvisit();}
};

//change texture's filter & clamp
struct TexDB_FilterClampChanger : TexDB::IRecordVisitor
{
    virtual void prepare();
    virtual void visit(const TexDB::Record* record);
    virtual void endvisit();
private:
    unsigned old_binding;
};

#endif
