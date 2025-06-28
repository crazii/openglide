#ifdef GLIDE3
#include "OpenGlide.h"

typedef FxI32 (*PFNGET)(int);
#define LINK 0
#define FUNC 1
#define VAL 2
#define FAIL 3


static FxI32 GetColorBits(int channel_rgba)
{
    if(Glide.ColorBits == 32)
        return 8;
    else
    {
        FxI32 bits[4] = {5,6,5,0};
        return bits[channel_rgba];
    }
}


static FxI32 GetMemoryFB(int)
{
    static int uma = CFG_GetInt("glide.UMA");
    if(uma)
        return 0;
    else
        return Glide.FBMemory;
}

static FxI32 GetMemoryTMU(int)
{
    static int uma = CFG_GetInt("glide.UMA");
    if(uma)
        return 0;
    else
        return Glide.TextureMemory / OpenGL.MultiTextureTMUs;
}

static FxI32 GetMemoryUMA(int)
{
    static int uma = CFG_GetInt("glide.UMA");
    if(!uma)
        return 0;
    else
        return Glide.TextureMemory + Glide.FBMemory;
}

static FxI32 GetViewport(int i)
{
    const FxI32 vpt[4] = {
            (FxI32)Glide.State.ClipMinX,
            (FxI32)Glide.State.ClipMinY, 
            (FxI32)(Glide.State.ClipMaxX - Glide.State.ClipMinX),
            (FxI32)(Glide.State.ClipMaxY - Glide.State.ClipMinY)};
    return vpt[i];
}

struct GlideGetTable
{
    union
    {
        FxI     val;
        void*   raw;
        FxI32*  link;
        PFNGET  func;
    }u[4];
    FxU32   count;
    FxU32   type;
} get_tables[] = 
{
    { {0, 0, 0, 0,},                        1, FAIL, }, //0 invalid
    { {(FxI)&Glide.DepthBits, 0, 0, 0,},         1, LINK, }, //GR_BITS_DEPTH
    { {(FxI)&GetColorBits, 0, 0, 0,},            4, FUNC, }, //GR_BITS_RGBA
    { {0x17, 0x7FFFFFFF, 0, 0,},            2, VAL, }, // GR_FIFO_FULLNESS
    { {GR_FOG_TABLE_SIZE, 0, 0, 0,},        1, VAL, }, //GR_FOG_TABLE_ENTRIES
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_GAMMA_TABLE_ENTRIES
    { {sizeof(GlideState), 0, 0, 0,},       1, VAL, }, //GR_GLIDE_STATE_SIZE
    { {sizeof(Glide.v3.VLayout), 0, 0, 0,}, 1, VAL, }, //GR_GLIDE_VERTEXLAYOUT_SIZE
    { {(FxI)&grSstIsBusy, 0, 0, 0,},             1, FUNC,}, //GR_IS_BUSY. safe to cast
    { {FXFALSE, 0, 0, 0,},                  1, VAL, }, //GR_LFB_PIXEL_PIPE
    { {256, 0, 0, 0,},                      1, VAL, }, //GR_MAX_TEXTURE_SIZE
    { {3, 0, 0, 0,},                        1, VAL, }, //GR_MAX_TEXTURE_ASPECT_RATIO
    { {(FxI)&GetMemoryFB, 0, 0, 0,},             1, FUNC, }, //GR_MEMORY_FB
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_NUM_SWAP_HISTORY_BUFFER
    { {(FxI)&GetMemoryTMU, 0, 0, 0,},            1, FUNC, }, //GR_MEMORY_TMU
    { {(FxI)&GetMemoryUMA, 0, 0, 0,},            1, FUNC, }, //GR_MEMORY_UMA
    { {1, 0, 0, 0,},                        1, VAL, }, //GR_NUM_BOARDS
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_NUM_POWER_OF_TWO_TEXTURES
    { {1, 0, 0, 0,},                        1, VAL, }, //GR_NUM_FB
    { {(FxI)&OpenGL.MultiTextureTMUs, 0, 0, 0,}, 1, VAL, }, //GR_NUM_TMU
    { {(FxI)&grBufferNumPending, 0, 0, 0,},      1, FUNC, }, //GR_PENDING_BUFFERSWAPS. safe to cast
    { {1, 0, 0, 0,},                        1, VAL, }, //GR_REVISION_FB
    { {1, 0, 0, 0,},                        1, VAL, }, //GR_REVISION_TMU
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_STATS_LINES
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_STATS_PIXELS_AFUNC_FAIL
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_STATS_PIXELS_CHROMA_FAIL
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_STATS_PIXELS_DEPTHFUNC_FAIL
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_STATS_PIXELS_IN
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_STATS_PIXELS_OUT
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_STATS_PIXELS
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_STATS_POINTS
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_STATS_TRIANGLES_IN
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_STATS_TRIANGLES_OUT
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_STATS_TRIANGLES
    { {0, 0, 0, 0,},                        1, FAIL, }, //GR_SWAP_HISTORY
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_SUPPORTS_PASSTHRU
    { {2, 0, 0, 0,},                        1, VAL, }, //GR_TEXTURE_ALIGN
    { {0, 0, 0, 0,},                        2, VAL, }, //GR_VIDEO_POSITION ---------------------------------------- TODO
    { {(FxI)&GetViewport, 0, 0, 0,},             4, VAL, }, //GR_VIEWPORT
    { {GR_WDEPTHVALUE_NEAREST, GR_WDEPTHVALUE_FARTHEST, 0, 0,}, 2, VAL, }, //GR_WDEPTH_MIN_MAX
    { {GR_ZDEPTHVALUE_NEAREST, GR_ZDEPTHVALUE_FARTHEST, 0, 0,}, 2, VAL, }, //GR_ZDEPTH_MIN_MAX
    { {0, 0, 0, 0,},                        1, VAL, }, //GR_VERTEX_PARAMETER
    { {0, 0, 0, 0,},                        1, FAIL, }, //GR_BITS_GAMMA
};

static FxBool GlideModes[4] = {FALSE, FALSE, FALSE, TRUE,};

FX_ENTRY FxI32 FX_CALL 
grGet( FxU32 pname, FxU32 plength, FxI32 *params )
{
    if(pname >= ARRAYSIZE(get_tables) || plength == 0)
        return 0;
    const GlideGetTable& entry = get_tables[pname];
    FxU32 count = min(entry.count, plength/4);
    switch(entry.type)
    {
        case LINK:
        {
            for(FxU32 i = 0; i < count; ++i)
                params[i] = *entry.u[i].link;
        }
            break;
        case FUNC:
        {
            for(FxU32 i = 0; i < count; ++i)
                params[i] = entry.u[i].func(i);
        }
            break;
        case VAL:
        {
            for(FxU32 i = 0; i < count; ++i)
                params[i] = entry.u[i].val;
        }
            break;
        case FAIL:
            return 0;
    }
    return count;
}

FX_ENTRY const char * FX_CALL 
grGetString( FxU32 pname )
{
    if(pname == GR_VERSION)
        return "3.10";
    else if(pname == GR_VENDOR)
        return "3Dfx Interactive";//OG_LIBNAME " " OG_LIBVERSION;
    else if(pname == GR_RENDERER)
        return "Glide";
    else if(pname == GR_HARDWARE)
        return "Voodoo2";
    else if(pname == GR_EXTENSION)
        return "FOGCOORD TEXMIRROR";
    else
        return NULL;
}

FX_ENTRY FxBool FX_CALL 
grReset( FxU32 what )
{
    if(what == GR_VERTEX_PARAMETER)
    {
        // for(int i = 0; i < ARRAYSIZE(Glide.v3.VLayout); ++i)
        // {
        //     Glide.v3.VLayout[i].offset = 0;
        //     Glide.v3.VLayout[i].enabled = false;
        // }
        memset(Glide.v3.VLayout, 0, sizeof(Glide.v3.VLayout));
        Glide.v3.VLayoutDirty = FXTRUE;
    }
    return FXTRUE;
}

FX_ENTRY GrProc FX_CALL
grGetProcAddress( char *procName )
{
    return NULL;
}

FX_ENTRY void FX_CALL 
grEnable( GrEnableMode_t mode )
{
    if(mode < ARRAYSIZE(GlideModes))
        GlideModes[mode] = FXTRUE;
}

FX_ENTRY void FX_CALL 
grDisable( GrEnableMode_t mode )
{
    if(mode < ARRAYSIZE(GlideModes))
        GlideModes[mode] = FXFALSE;
}


#endif//GLIDE3