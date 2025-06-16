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

#include "platform/platform.h"
#include "platform/window.h"

#include "sdk2_glide.h"
#include "log.h"
#include "cfg.h"

#define LIBNAME                 "OpenGlide"
#define LIBVERSION              "0.09"
#define LOGFILE                 LIBNAME ".log"
#define CFGFILE                 LIBNAME ".ini"

#define OGL_MIN_FRAME_BUFFER    2
#define OGL_MAX_FRAME_BUFFER    16
#define OGL_MIN_TEXTURE_BUFFER  2
#define OGL_MAX_TEXTURE_BUFFER  32

#define OGL_VER_1_1             101

#define OPENGLBUFFERMEMORY      OpenGL.WindowWidth * OpenGL.WindowHeight

#define OPENGLFOGTABLESIZE      64 * 1024

#define D1OVER255               0.003921568627451      // 1 / 255
#define D1OVER65536             0.0000152587890625     // 1 / 65536
#define D1OVER65535             0.000015259021896696421759365224689097     // 1 / 65535
#define D1OVER256               0.00390625             // 1 / 256
#define D2OVER256               0.0078125              // 2 / 256
#define D4OVER256               0.015625               // 4 / 256
#define D8OVER256               0.03125                // 8 / 256

#define WBUFFERNEAR             -1.0f
#define WBUFFERFAR               0.0f
#define ZBUFFERNEAR              0.0f
#define ZBUFFERFAR              -1.0f

// Class declarations

typedef void (*GLIDEERRORFUNCTION)( const char *string, FxBool fatal );

struct BufferStruct
{
    bool                    Lock;
    GrLock_t                Type;
    GrLfbWriteMode_t        WriteMode;
    GrBuffer_t              Buffer;
    FxBool                  PixelPipeline;
    FxU16                   *Address;
};

struct TexSourceStruct
{
    FxU32       StartAddress;
    FxU32       EvenOdd;
    GrTexInfo   Info;
};

//OpenGL stae wrapper to record changes
class OGLState //needs POD data to work with memset/ZeroMemory, and no bultin link lists pointers (vector/list are OK)
{
public:
    OGLState() { add_to_list(this); mState = mNew = 0;}
    ~OGLState() { /*remove_from_list(this); not needed for current circumstances */ }
    bool changed() const {return mState != mNew;}
    void apply_change() { mState = mNew; }

    static void apply_all()
    {
        for(int i = 0; i < state_count; ++i)
            states[i]->apply_change();
    }
    FxU mState;
    FxU mNew;
private:
    static int state_count;
    static OGLState* states[256];

    static void add_to_list(OGLState* s)
    {
        assert(state_count < 256);
        states[state_count++] = s;
    }
};

template <typename T>
class OGLStateT : public OGLState
{
public:
    OGLStateT()  {}

    //the state is cached and it could be confusing that when s = XX; but (s==XX) is false,
    //it will take effect after apply_change() or apply_all(), which will be called
    //after cached draw triangles
    T operator=(T rhs) { reinterpret_cast<T&>(mNew) = rhs; return rhs; }
    operator T() const {return reinterpret_cast<const T&>(mState);}
    // bool operator==(int rhs) const {return reinterpret_cast<const T&>(mState) == rhs;}
    // bool operator!=(int rhs) const {return reinterpret_cast<const T&>(mState) != rhs;}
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
    GrTextureClampMode_t    SClampMode;
    GrTextureClampMode_t    TClampMode;
    GrTextureFilterMode_t   MinFilterMode;
    GrTextureFilterMode_t   MagFilterMode;
    GrMipMapMode_t          MipMapMode;
    FxBool                  LodBlend;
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
    GrCombineFunction_t     TextureCombineCFunction;
    GrCombineFactor_t       TextureCombineCFactor;
    GrCombineFunction_t     TextureCombineAFunction;
    GrCombineFactor_t       TextureCombineAFactor;
    FxBool                  TextureCombineRGBInvert;
    FxBool                  TextureCombineAInvert;
    GrOriginLocation_t      OriginInformation;
    TexSourceStruct         TexSource;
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
};

struct GlideStruct
{
    int                     ActiveVoodoo;
    // Frame Buffer Stuff
    FxU32                   WindowWidth;
    FxU32                   WindowHeight;
    FxU32                   WindowTotalPixels; 
    int                     NumBuffers;
    int                     AuxBuffers;
    FxU8                    FogTableData[GR_FOG_TABLE_SIZE*2]; //hack for vc6, lacks __declspec(align)
    // States and Constants
    FxU8*                   FogTable;
    FxU32                   TexMemoryMaxPosition;
    bool                    CLocal;
    bool                    COther;
    bool                    ALocal;
    bool                    AOther;
    GlideState              State;
    BufferStruct            SrcBuffer;
    BufferStruct            DstBuffer;
    GLuint                  LFBTexture;
    FxU32                   LFBTextureSize;
    int                     TextureMemory;
};

struct OpenGLStruct
{
    bool                    GlideInit;
    bool                    WinOpen;
    FxU32                   DesktopWidth;
    FxU32                   DesktopHeight;
    GLsizei                 WindowWidth;
    GLsizei                 WindowHeight;
    FxU32                   WindowTotalPixels;
    GLfloat                 Gamma;
    OGLStateT<GLfloat>      AlphaReferenceValue;
    OGLStateT<GLenum>       AlphaTestFunction;
    OGLStateT<GLboolean>    DepthBufferWritting;
    OGLStateT<FxU32>        DepthBiasLevel;
    OGLStateT<GLenum>       DepthFunction;
    OGLStateT<GLenum>       RenderBuffer;
    GLenum                  SClampMode;
    GLenum                  TClampMode;
    GLenum                  MinFilterMode;
    GLenum                  MagFilterMode;
    GLenum                  TextureMode;
    OGLStateT<GLenum>       SrcBlend;
    OGLStateT<GLenum>       DstBlend;
    OGLStateT<GLenum>       SrcAlphaBlend;
    OGLStateT<GLenum>       DstAlphaBlend;
    FxU32                   ClipMinX;
    FxU32                   ClipMaxX;
    FxU32                   ClipMinY;
    FxU32                   ClipMaxY;
    FxU32                   ClipOffsetX; //move to center
    FxU32                   ClipOffsetY;
    float                   ScaleX;
    float                   ScaleY;
    GLuint                  Refresh;
    GLboolean               ColorMask;
    GLfloat                 ConstantColor[ 4 ];
    GLfloat                 AlphaColor[ 4 ];
    GLfloat                 ZNear;
    GLfloat                 ZFar;
    GLfloat                 FogColor[ 4 ];
    FxU8                    FogTable[ OPENGLFOGTABLESIZE ];
    OGLByteColor            ChromaColor;
    OGLStateT<bool>         Fog;
    bool                    Texture;
    bool                    ColorTexture;
    bool                    AlphaTexture;
    OGLStateT<bool>         Blend;
    bool                    AlphaBuffer;
    bool                    ChromaKey;
    int                     MultiTextureTMUs;
    OGLStateT<int>          DepthBufferType;
    int                     WaitSignal;
    FxU32                   *tmpBuf;
};

// Extern variables
extern GlideStruct          Glide;                  // Glide Internal
extern OpenGLStruct         OpenGL;                 // OpenGL equivalents
extern double               ClockFreq;
extern GLIDEERRORFUNCTION   ExternErrorFunction;

// Profiling variables
extern FxI64            InitialTick;
extern FxI64            FinalTick;
extern FxU32            Frame;
extern double           Fps;
extern double           FpsAux;

#define OpenGL_AlphaTest_Enable (OpenGL.AlphaTexture && (OpenGL.AlphaTestFunction != GR_CMP_ALWAYS))

// Genral Prototypes
void ConvertColor4B( GrColor_t GlideColor, FxU32 &C );
void ConvertColorB( GrColor_t GlideColor, FxU8 &R, FxU8 &G, FxU8 &B, FxU8 &A );
void ConvertColorF( GrColor_t GlideColor, float &R, float &G, float &B, float &A );
GrColor_t ConvertConstantColor( float R, float G, float B, float A );
bool InitWindow( FxU hWnd );
void InitOpenGL( void );
void InitLib( void );   //library setup: logs/configs

int DetectMMX();

#endif
