#ifdef GLIDE3
#include "OpenGlide.h"
#include "GLExtensions.h"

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
        return Glide.FBMemBytes;
}

static FxI32 GetMemoryTMU(int)
{
    static int uma = CFG_GetInt("glide.UMA");
    if(uma)
        return 0;
    else
        return Glide.TexMemBytes / OpenGL.MultiTextureTMUs;
}

static FxI32 GetMemoryUMA(int)
{
    static int uma = CFG_GetInt("glide.UMA");
    if(!uma)
        return 0;
    else
        return Glide.TexMemBytes + Glide.FBMemBytes;
}

static FxI32 GetViewport(int i)
{
   switch(i)
   {
    case 0: return (FxI32)Glide.State.ClipMinX;
    case 1: return (FxI32)Glide.State.ClipMinY;
    case 2: return (FxI32)(Glide.State.ClipMaxX - Glide.State.ClipMinX);
    case 3: return (FxI32)(Glide.State.ClipMaxY - Glide.State.ClipMinY);
   }
   return 0;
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
    { {(FxI)&Glide.DepthBits, 0, 0, 0,},    1, LINK, }, //0x1 GR_BITS_DEPTH
    { {(FxI)&GetColorBits, 0, 0, 0,},       4, FUNC, }, //0x2 GR_BITS_RGBA
    { {0x17, 0x7FFFFFFF, 0, 0,},            2, VAL, }, //0x3  GR_FIFO_FULLNESS
    { {GR_FOG_TABLE_SIZE, 0, 0, 0,},        1, VAL, }, //0x4 GR_FOG_TABLE_ENTRIES
    { {0, 0, 0, 0,},                        1, VAL, }, //0x5 GR_GAMMA_TABLE_ENTRIES
    { {sizeof(GlideState), 0, 0, 0,},       1, VAL, }, //0x6 GR_GLIDE_STATE_SIZE
    { {sizeof(Glide.v3.VLayout), 0, 0, 0,}, 1, VAL, }, //0x7 GR_GLIDE_VERTEXLAYOUT_SIZE
    { {(FxI)&grSstIsBusy, 0, 0, 0,},        1, FUNC,}, //0x8 GR_IS_BUSY. safe to cast: stdcall no parameters, caller treat it as cdecl (int)
    { {OG_LFB_PIXELPIPELINE, 0, 0, 0,},     1, VAL, }, //0x9 GR_LFB_PIXEL_PIPE
    { {256, 0, 0, 0,},                      1, VAL, }, //0xa GR_MAX_TEXTURE_SIZE
    { {3, 0, 0, 0,},                        1, VAL, }, //0xb GR_MAX_TEXTURE_ASPECT_RATIO
    { {(FxI)&GetMemoryFB, 0, 0, 0,},        1, FUNC, }, //0xc GR_MEMORY_FB
    { {(FxI)&GetMemoryTMU, 0, 0, 0,},       1, FUNC, }, //0xd GR_MEMORY_TMU
    { {(FxI)&GetMemoryUMA, 0, 0, 0,},       1, FUNC, }, //0xe GR_MEMORY_UMA
    { {1, 0, 0, 0,},                        1, VAL, }, //0xf GR_NUM_BOARDS
    { {(FxI)&GLExt._GL_ARB_texture_non_power_of_two, 0, 0, 0,},   1, LINK, }, //0x10 GR_NON_POWER_OF_TWO_TEXTURES
    { {1, 0, 0, 0,},                        1, VAL, }, //0x11 GR_NUM_FB
    { {0, 0, 0, 0,},                        1, VAL, }, //0x12 GR_NUM_SWAP_HISTORY_BUFFER
    { {(FxI)&OpenGL.MultiTextureTMUs, 0, 0, 0,}, 1, LINK, }, //0x13 GR_NUM_TMU
    { {(FxI)&grBufferNumPending, 0, 0, 0,},      1, FUNC, }, //0x14 GR_PENDING_BUFFERSWAPS. safe to cast: stdcall no parameters, caller treat it as cdecl
    { {1, 0, 0, 0,},                        1, VAL, }, //0x15 GR_REVISION_FB
    { {1, 0, 0, 0,},                        1, VAL, }, //0x16 GR_REVISION_TMU
    { {0, 0, 0, 0,},                        1, VAL, }, //0x17 GR_STATS_LINES
    { {0, 0, 0, 0,},                        1, VAL, }, //0x18 GR_STATS_PIXELS_AFUNC_FAIL
    { {0, 0, 0, 0,},                        1, VAL, }, //0x19 GR_STATS_PIXELS_CHROMA_FAIL
    { {0, 0, 0, 0,},                        1, VAL, }, //0x1a GR_STATS_PIXELS_DEPTHFUNC_FAIL
    { {0, 0, 0, 0,},                        1, VAL, }, //0x1b GR_STATS_PIXELS_IN
    { {0, 0, 0, 0,},                        1, VAL, }, //0x1c GR_STATS_PIXELS_OUT
    { {0, 0, 0, 0,},                        1, VAL, }, //0x1d GR_STATS_PIXELS
    { {0, 0, 0, 0,},                        1, VAL, }, //0x1e GR_STATS_POINTS
    { {0, 0, 0, 0,},                        1, VAL, }, //0x1f GR_STATS_TRIANGLES_IN
    { {0, 0, 0, 0,},                        1, VAL, }, //0x20 GR_STATS_TRIANGLES_OUT
    { {0, 0, 0, 0,},                        1, VAL, }, //0x21 GR_STATS_TRIANGLES
    { {0, 0, 0, 0,},                        1, FAIL, }, //0x22 GR_SWAP_HISTORY
    { {0, 0, 0, 0,},                        1, VAL, }, //0x23 GR_SUPPORTS_PASSTHRU
    { {OG_TEXALIGNMENT, 0, 0, 0,},          1, VAL, }, //0x24 GR_TEXTURE_ALIGN
    { {0, 0, 0, 0,},                        2, VAL, }, //0x25 GR_VIDEO_POSITION ---------------------------------------- TODO
    { {(FxI)&GetViewport, 0, 0, 0,},        4, FUNC, }, //0x26 GR_VIEWPORT
    { {GR_WDEPTHVALUE_NEAREST, GR_WDEPTHVALUE_FARTHEST, 0, 0,}, 2, VAL, }, //0x27 GR_WDEPTH_MIN_MAX
    { {GR_ZDEPTHVALUE_NEAREST, GR_ZDEPTHVALUE_FARTHEST, 0, 0,}, 2, VAL, }, //0x28 GR_ZDEPTH_MIN_MAX
    { {0, 0, 0, 0,},                        1, VAL, }, //0x29 GR_VERTEX_PARAMETER, for reset
    { {0, 0, 0, 0,},                        1, FAIL, }, //0x2a GR_BITS_GAMMA
};

static FxBool GlideModes[4] = {FALSE, FALSE, FALSE, TRUE,};

FX_ENTRY FxI32 FX_CALL 
grGet( FxU32 pname, FxU32 plength, FxI32 *params )
{
    if(pname >= ARRAYSIZE(get_tables) || plength == 0)
    {
        LOGE(GLIDE3X, "grGet error: %d %d %x\n", pname, plength, params);
        return 0;
    }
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
                params[i] = entry.u[i].func ? entry.u[i].func(i) : entry.u[0].func(i);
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

    if(LOG_ENABLED(GLIDE3X, 'D'))
    {
        LOGD(GLIDE3X, "grGet 0x%x %d ", pname, plength);
        for(FxU32 i = 0; i < count; ++i)
            LOGD(GLIDE3X, "[%d]=0x%x", i, params[i]);
        LOGD(GLIDE3X, "\n");
    }
    return count;
}

FX_ENTRY const char * FX_CALL 
grGetString( FxU32 pname )
{
    LOGD(GLIDE3X, "grGetString %x\n", pname);
    if(pname == GR_VERSION)
        return "3.10.00.";
    else if(pname == GR_VENDOR)
        return "3Dfx Interactive";
    else if(pname == GR_RENDERER)
        return "Glide";
    else if(pname == GR_HARDWARE)
    {
        static int TMUs = CFG_GetInt("glide.TMUs")-1;
        static const char* voodooHW[OG_NUM_TMU] = 
        {
            "Voodoo (tm)",
            "Voodoo3 (tm)",
            "Voodoo5 5500 (tm)",
            "Voodoo5 5500 (tm)",
        };
        return voodooHW[TMUs]; //Voodoo2/3 works for RTCW
    }
    else if(pname == GR_EXTENSION)
        return "TEXMIRROR"
    #if OG_FOG_EXT
                " FOGCOORD"
    #endif
                ;
    else
        return NULL;
}

FX_ENTRY FxBool FX_CALL 
grReset( FxU32 what )
{
    if(what == GR_VERTEX_PARAMETER)
    {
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