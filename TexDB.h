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
#include "openglide_config.h"

//don't want to expose details
struct TexDBData;

class TexDB  
{
public:
    struct Record
    {
        GrChipID_t tmu;
        FxU32 startAddress;
        FxU32 endAddress;
        GrTexInfo info;
        GLuint texNum;

        //user data, TexDB doesn't care
        mutable FxU32 hash;
        //NOTE: these are Glide enums, not OpenGL
        mutable GrMipMapMode_t glide_mipmap_mode; //mipmap mode will affect the filtering
        mutable FxBool glide_lodblend; //lod blend will affect the filtering
        mutable GrTextureClampMode_t glide_sclamp;
        mutable GrTextureClampMode_t glide_tclamp;
        mutable GrTextureFilterMode_t glide_minfilter;
        mutable GrTextureFilterMode_t glide_magfilter;
        mutable FxU32 mip_dirty_mask;
        DATA_ALIGN(16) mutable FxU8 userdata[128];
        typedef void (*USER_DATA_CLEANUP)(const Record* r);
        mutable USER_DATA_CLEANUP userdata_cleanup_fn;

    private:
        Record();
        Record(FxU32 addr);
        ~Record( void );
        friend class TexDB;
    };

    struct IRecordVisitor
    {
        virtual ~IRecordVisitor() {}
        virtual void prepare() {}
        virtual void endvisit() {}
        virtual bool visit(const Record* record) = 0;
    };

    TexDB( unsigned int MemorySize );
    virtual ~TexDB( void );

    const Record * Find( FxU32 startAddress);
    void WipeRange( FxU32 startAddress, FxU32 endAddress, const Record* ref);
    const Record * Add( GrChipID_t tmu, FxU32 startAddress, FxU32 endAddress, GrTexInfo *info);
    void Clear( void );
    void VisitRecords(IRecordVisitor* v);
    inline FxU32 GetMemSize() const {return memSize;}
    inline FxU8* GetMem() const {return memory;}

private:
    unsigned int numberOfTexSections;
    unsigned int memSize;
    FxU8*        memory;
    TexDBData*   m_first;
    FxU8*        data; //actual data allocated
};

extern TexDB* TexDB_Instance;
//currently sourced & ready record for each tmu. set from outside but may be cleared to NULL by TexDB on wipe
extern const TexDB::Record* TexDB_TMU[OG_NUM_TMU];

struct TexDB_TMUVisitor : TexDB::IRecordVisitor
{
    GrChipID_t tmu;
	TexDB::IRecordVisitor* impl;
    virtual void prepare() {impl->prepare();}
    virtual bool visit(const TexDB::Record* record)
    {
        if(record->tmu == tmu)
            return impl->visit(record);
        return false;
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
    virtual bool visit(const TexDB::Record* record)
    {
        if(record->tmu == tmu && 
            #ifndef GLIDE3
            record->info.largeLod == info.largeLod && 
            record->info.aspectRatio == info.aspectRatio && 
            #else
            record->info.largeLodLog2 == info.largeLodLog2 && 
            record->info.aspectRatioLog2 == info.aspectRatioLog2 && 
            #endif
            record->info.format == info.format &&
            record->startAddress == start_addr &&
            record->endAddress == end_addr)
        {
            return impl->visit(record);
        }
        return false;
    }
    virtual void endvisit() {impl->endvisit();}
};

//change texture's filter & clamp
struct TexDB_FilterClampChanger : TexDB::IRecordVisitor
{
    //assume r->texNum is already bound
    static void setClampAndFilter(int tmu, const TexDB::Record* r);

    virtual void prepare();
    virtual bool visit(const TexDB::Record* record);
    virtual void endvisit();
private:
    unsigned old_binding;
};

#endif
