//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                      Main Header
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#ifndef __GLOGL_H__
#define __GLOGL_H__

#include <assert.h>
#include "openglide_config.h"
#include "platform/platform.h"
#include "platform/window.h"

#include "sdk2_glide.h"
#include "log.h"
#include "cfg.h"

//constants. don't change
//while defines in openglide_config.h can't changed.
#define OPENGLFOGTABLESIZE      64 * 1024
#define VERTEX_LAYOUT_NUM       96
#define OGL_VER_1_1             101

//readable configs
#define MODE_WINDOWED   0 //windowed
#define MODE_APP        1 //app-controlled
#define MODE_DESKTOP    2 //(windowed) full screen
#define SCALE_NONE      0
#define SCALE_STRETCH   1
#define SCALE_FITASPECT 2
#define SCALE_INTEGER   3

#ifdef GLIDE3
#define GR_FOG_WITH_TABLE GR_FOG_WITH_TABLE_ON_Q
#define GR_FOG_WITH_ITERATED_ALPHA GR_FOG_WITH_ITERATED_ALPHA_EXT
#endif

#define D1OVER255               0.003921568627451f      // 1 / 255
#define D1OVER65536             0.0000152587890625f     // 1 / 65536
#define D1OVER65535             0.000015259021896696421759365224689097f     // 1 / 65535
#define D1OVER256               0.00390625f             // 1 / 256
#define D2OVER256               0.0078125f              // 2 / 256
#define D4OVER256               0.015625f               // 4 / 256
#define D8OVER256               0.03125f                // 8 / 256

#define WBUFFERNEAR             -1.0f
#define WBUFFERFAR               0.0f
#define ZBUFFERNEAR              0.0f
#define ZBUFFERFAR              -1.0f


// Class declarations

typedef void (*GLIDEERRORFUNCTION)( const char *string, FxBool fatal );

struct VertexLayout
{
    FxU16   offset;
    FxU8    enabled;
    FxU8    size; //not valid on the table. used internally
};

//OpenGL stae wrapper to record changes
class OGLState //needs POD data to work with memset/ZeroMemory, and no bultin link lists pointers (vector/list are OK)
{
public:
    //OGLState() { mState = mNew = 0;} //there's a warning on ZeroMemory (memset on non-trivial), it's OK to ignore that warning, or comment this line out
    //~OGLState() { /*remove_from_list(this); not needed for current circumstances */ }
    inline bool changed() const {return mState != mNew;}
    inline void apply_change() { mState = mNew; }

    static inline void apply_all()
    {
        for(int i = 0; i < state_count; ++i)
            states[i]->apply_change();
        state_count = 0;
    }
    FxU32 mState;
    FxU32 mNew;
protected:
    static inline void add_to_list(OGLState* s)
    {
        assert(state_count < 256);
        states[state_count++] = s;
    }
private:
    static int state_count;
    static OGLState* states[256];
};

template <typename T>
class OGLStateT : public OGLState
{
public:
    //OGLStateT()  {}

    //the state is cached and it could be confusing that when s = XX; but (s==XX) is false,
    //it will take effect after apply_change() or apply_all(), which will be called
    //after cached draw triangles
    inline T operator=(T rhs) { reinterpret_cast<T&>(mNew) = rhs; if(changed()) add_to_list(this); return rhs; }
    inline operator T() const {return reinterpret_cast<const T&>(mState);}
};

/*
 * Anonymous structs are not Ansi and
 * only support by Visual C++.  They must
 * be removed.  Luckily we don't use the
 * individual bytes which would be prown
 * to endian and compiler ordering problems!
union OGLByteColor
{
    struct
    {
        BYTE    B;
        BYTE    G;
        BYTE    R;
        BYTE    A;
    };
    DWORD   C;
};
*/
typedef FxU32 OGLByteColor;

struct GlideState
{
    GrBuffer_t              RenderBuffer;
    GrDepthBufferMode_t     DepthBufferMode;
    GrCmpFnc_t              DepthFunction;
    FxBool                  DepthBufferWritting;
    FxI16                   DepthBiasLevel;
    GrDitherMode_t          DitherMode;
    GrColor_t               ChromakeyValue;
    GrChromakeyMode_t       ChromaKeyMode;
    GrAlpha_t               AlphaReferenceValue;
    GrCmpFnc_t              AlphaTestFunction;
    FxBool                  AlphaMask;
    FxBool                  ColorMask;
    GrColor_t               ConstantColorValue;
    GrColor_t               FogColorValue;
    GrFogMode_t             FogMode;
    GrCullMode_t            CullMode;
    GrCombineFunction_t     ColorCombineFunction;
    GrCombineFactor_t       ColorCombineFactor;
    GrCombineLocal_t        ColorCombineLocal;
    GrCombineOther_t        ColorCombineOther;
    FxBool                  ColorCombineInvert;
    GrCombineFunction_t     AlphaFunction;
    GrCombineFactor_t       AlphaFactor;
    GrCombineLocal_t        AlphaLocal;
    GrCombineOther_t        AlphaOther;
    FxBool                  AlphaInvert;
#ifdef GLIDE3
    GrTextureClampMode_t    SClampMode[OG_NUM_TMU];
    GrTextureClampMode_t    TClampMode[OG_NUM_TMU];
    GrTextureFilterMode_t   MinFilterMode[OG_NUM_TMU];
    GrTextureFilterMode_t   MagFilterMode[OG_NUM_TMU];
    GrMipMapMode_t          MipMapMode[OG_NUM_TMU];
    FxBool                  LodBlend[OG_NUM_TMU];
    GrCombineFunction_t     TextureCombineCFunction[OG_NUM_TMU];
    GrCombineFactor_t       TextureCombineCFactor[OG_NUM_TMU];
    GrCombineFunction_t     TextureCombineAFunction[OG_NUM_TMU];
    GrCombineFactor_t       TextureCombineAFactor[OG_NUM_TMU];
    FxBool                  TextureCombineRGBInvert[OG_NUM_TMU];
    FxBool                  TextureCombineAInvert[OG_NUM_TMU];
#else
    GrTextureClampMode_t    SClampMode[GLIDE_NUM_TMU];
    GrTextureClampMode_t    TClampMode[GLIDE_NUM_TMU];
    GrTextureFilterMode_t   MinFilterMode[GLIDE_NUM_TMU];
    GrTextureFilterMode_t   MagFilterMode[GLIDE_NUM_TMU];
    GrMipMapMode_t          MipMapMode[GLIDE_NUM_TMU];
    FxBool                  LodBlend[GLIDE_NUM_TMU];
    GrCombineFunction_t     TextureCombineCFunction[GLIDE_NUM_TMU];
    GrCombineFactor_t       TextureCombineCFactor[GLIDE_NUM_TMU];
    GrCombineFunction_t     TextureCombineAFunction[GLIDE_NUM_TMU];
    GrCombineFactor_t       TextureCombineAFactor[GLIDE_NUM_TMU];
    FxBool                  TextureCombineRGBInvert[GLIDE_NUM_TMU];
    FxBool                  TextureCombineAInvert[GLIDE_NUM_TMU];
#endif
    GrOriginLocation_t      OriginInformation;
    GrAlphaBlendFnc_t       AlphaBlendRgbSf;
    GrAlphaBlendFnc_t       AlphaBlendRgbDf;
    GrAlphaBlendFnc_t       AlphaBlendAlphaSf;
    GrAlphaBlendFnc_t       AlphaBlendAlphaDf;
    FxU32                   ClipMinX;
    FxU32                   ClipMaxX;
    FxU32                   ClipMinY;
    FxU32                   ClipMaxY;
    GrColorFormat_t         ColorFormat;
    FxU32                   STWHint;
    FxBool                  VRetrace;
#ifdef GLIDE3
    struct 
    { 
        GrCoordinateSpaceMode_t CS;
        float depth_range[2];
    }v3;
#endif
};
static_assert(sizeof(GlideState) <= sizeof(GrState));

struct GlideStruct
{
    int                     ActiveVoodoo;
    // Frame Buffer Stuff
    FxU32                   WindowWidth;
    FxU32                   WindowHeight;
    int                     NumBuffers;
    int                     AuxBuffers;
    FxU8                    FogTableData[GR_FOG_TABLE_SIZE*2]; //hack for vc6, lacks __declspec(align)
    // States and Constants
    FxU8*                   FogTable;
    bool                    CLocal;
    bool                    COther;
    bool                    ALocal;
    bool                    AOther;
    bool                    iteratedRGB;
    bool                    iteratedA;
    bool                    AlphaBuffering;
    bool                    AlphaBuffered;
    bool                    DepthBuffered;
    GlideState              State;
    FxU32                   ColorBits;
    FxU32                   DepthBits;
    int                     VoodooType;
    int                     TexMemBytes;
    int                     FBMemBytes;
    bool                    ValidTMUBits[OG_NUM_TMU];   //TMU with valid source and combine function, optimize for TMU iteration
                                                        //Only changed by grTex functions
#ifdef GLIDE3
    struct
    {
        VertexLayout            VLayout[VERTEX_LAYOUT_NUM];
        FxBool                  VLayoutDirty;
    }v3;
#endif
};

struct OpenGLStruct
{
    bool                    GlideInit;
    FxI32                   WinOpen;
    FxU32                   DesktopWidth;
    FxU32                   DesktopHeight;
    GLsizei                 WindowWidth;
    GLsizei                 WindowHeight;
    GLfloat                 Gamma[4];
    OGLStateT<GLenum>       AlphaTestFunction;
    OGLStateT<GLboolean>    DepthBufferWritting;
    OGLStateT<float>        DepthBiasLevel;
    OGLStateT<GLenum>       DepthFunction;
    OGLStateT<GLenum>       RenderBuffer;
    OGLStateT<GLenum>       SrcBlend;
    OGLStateT<GLenum>       DstBlend;
    OGLStateT<GLenum>       SrcAlphaBlend;
    OGLStateT<GLenum>       DstAlphaBlend;
    OGLStateT<GrFogMode_t>  Fog;
    OGLStateT<int>          DepthBufferType;
    GLenum                  SClampMode[OG_NUM_TMU];
    GLenum                  TClampMode[OG_NUM_TMU];
    GLenum                  MinFilterMode[OG_NUM_TMU];
    GLenum                  MagFilterMode[OG_NUM_TMU];
    GLenum                  TextureMode[OG_NUM_TMU];
    FxU32                   ClipMinX;
    FxU32                   ClipMaxX;
    FxU32                   ClipMinY;
    FxU32                   ClipMaxY;
    FxU32                   ViewOffsetX; //move to center
    FxU32                   ViewOffsetY;
    FxU32                   ViewWidth;
    FxU32                   ViewHeight;
    float                   ScaleX;
    float                   ScaleY;
    GLuint                  Refresh;
    GLboolean               ColorMask;
    GLfloat                 ConstantColor[ 4 ];
    GLfloat                 AlphaColor[ 4 ];
    GLfloat                 AlphaReferenceValue;
    GLfloat                 ZNear;
    GLfloat                 ZFar;
    GLfloat                 FogColor[ 4 ];
    float                   FogTable[ OPENGLFOGTABLESIZE ];
    OGLStateT<bool>         Blend;
    bool                    ColorTexture;
    bool                    AlphaTexture;
    bool                    AlphaBuffer;
    bool                    ChromaKey;
    bool                    GammaCorretion;
    bool                    ActiveTMUBits[OG_NUM_TMU]; //TMU with valid source and combine function, optimize for TMU iteration
    int                     ActiveTMUs; //TMU with valid source and combine function, optimize for TMU iteration
    int                     WaitSignal;
};

struct OpenGLStructEx : public OpenGLStruct
{
    FxI32                   MultiTextureTMUs; //constant
};

// Extern variables
extern GlideStruct          Glide;                  // Glide Internal
extern OpenGLStructEx       OpenGL;                 // OpenGL equivalents
extern double               ClockFreq;
extern GLIDEERRORFUNCTION   ExternErrorFunction;

// Profiling variables
extern FxI64            InitialTick;
extern FxI64            FinalTick;
extern FxU32            Frame;
extern double           Fps;
extern double           FpsAux;

// Genral Prototypes
FxU32 ConvertColor2ARGB( GrColor_t C,  GrColorFormat_t inputFmt); //convert glide color to ARGB (logical order)
GrColor_t ConvertColor(FxU32 C, GrColorFormat_t inputFmt); //convert color to glide color format (Glide.State.ColorFormat)
void ConvertColorB( GrColor_t GlideColor, FxU8 &R, FxU8 &G, FxU8 &B, FxU8 &A );
void ConvertColorF( GrColor_t GlideColor, float &R, float &G, float &B, float &A );
GrColor_t ConvertConstantColor( float R, float G, float B, float A );
bool InitWindow( FxU hWnd );
void InitOpenGL( void );
void InitLib( void );   //library setup: logs/configs
void LFB_Open();
void LFB_Close();
void LFB_PostProcess(FxBool frameCleared);

//enable texture for sampling by calling glEnable(GL_TEXTURE2D). ActiveTMUBits & ActiveTMUs changed here.
//OpenGL_EnableTMU should be always used.
void EnableGLTexture(int tmu, bool enable);

//GL's projection matrix (fixed function pipeline) will not be updated if shaders are enabled
void UpdateProjectionViewport(bool viewport);

int DetectMMX();

#define OpenGL_IsAlphaTest_Enable() (OpenGL.AlphaTexture && (OpenGL.AlphaTestFunction != GL_ALWAYS))

#define OpenGL_EnableTMU(tmu, _enable) do {if(OpenGL.ActiveTMUBits[tmu] != (bool)(_enable)) EnableGLTexture(tmu, (_enable)); } while(0)

#define OpenGL_EnableTMU_Combine(tmu, _enable) do { EnableGLTexture(tmu, (_enable)); } while(0)

#endif
