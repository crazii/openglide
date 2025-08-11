//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*               Linear Frame Buffer Functions
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#include "OpenGlide.h"
#include "GLExtensions.h"
#include "GLRender.h"
#include "FormatConversion.h"
#include "PGTexture.h"
#include "OGLShaders.h"
#include "OGLFBO.h"
#include "platform/error.h"

OGLFBO OGLFbo;
float OGLFBO::GlideWindowWidthF;
float OGLFBO::GlideWindowHeightF;
double OGLFBO::GlideWindowWidthD;
double OGLFBO::GlideWindowHeightD;

//changed for fast memset. the highbye and lowbyte MUST be equal
//which works for memset and FxU16 compare.
#define BLUE_SCREEN             (0x9F9FUL)

#define PIXELPIPELINE_STENCIL   1

#define LFB_MAX_TEX             2

#define LFB_565_TO_GLRGBA(c, a) (a << 24L)              |   /*A*/ \
                                ( (c) & 0x001F ) << 19  |   /*B*/ \
                                ( (c) & 0x07E0 ) << 5   |   /*G*/ \
                                ( (c) >> 8 )                /*R*/

#define LFB_565REV_TO_GLRGBA(c, a) (a << 24L)           |   /*A*/ \
                                ( (c) & 0xF100 ) << 8   |   /*B*/ \
                                ( (c) & 0x07E0 ) << 5   |   /*G*/ \
                                ( (c & 0x001F ) << 3 )      /*R*/

struct BufferStruct
{
    bool                    Lock;
    GrLock_t                Type;
    GrLfbWriteMode_t        WriteMode;
    GrBuffer_t              Buffer;
    FxBool                  PixelPipeline;
    FxU16                   *Address;
};

static BufferStruct SrcBuffer;
static BufferStruct DstBuffer;


class FakePGTexture : public PGTexture
{
public:
    FakePGTexture(int tmu, TexDB* db) :PGTexture(tmu,db) {m_valid = false;}
    void Init(float w, float h) {m_wAspect = 1.0f/w; m_hAspect = 1.0f/h;}
};

struct LfbLockState
{
    GLint viewports[4];
    GLint clipwindow[4];
    GLboolean scissor;

    GLboolean texenable[LFB_MAX_TEX];
    GLuint texbinding[LFB_MAX_TEX];
    GLint texenv;
    GLint samplers[LFB_MAX_TEX];

    GLboolean depthtest;

    void Reset()
    {
        memset(this, 0, sizeof(*this));
    }

    int lockcount;
    void Save()
    {
        if(++lockcount == 1)
        {
            glMatrixMode(GL_PROJECTION);
            glPushMatrix();
            glMatrixMode(GL_TEXTURE);
            glPushMatrix();

            glGetIntegerv(GL_VIEWPORT, viewports);
            clipwindow[0] = Glide.State.ClipMinX;
            clipwindow[1] = Glide.State.ClipMinY;
            clipwindow[2] = Glide.State.ClipMaxX;
            clipwindow[3] = Glide.State.ClipMaxY;

            glGetBooleanv(GL_SCISSOR_TEST, &scissor);
            glGetBooleanv(GL_DEPTH_TEST, &depthtest);
            glGetTexEnviv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, &texenv);

            glGetBooleanv(GL_TEXTURE_2D, &texenable[0]);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, (GLint*)&texbinding[0]);
            if(GLExt._GL_ARB_sampler_objects)
                glGetIntegerv(GL_SAMPLER_BINDING, &samplers[0]);
            //LOGD(LFB, "LFB lockstate save bind texture %d %d\n", 0, texbinding[0]);
            if(GLExt.MultiTexCount > 1)
            {
                for(int i = 1; i <  LFB_MAX_TEX; ++i)
                {
                    p_glActiveTextureARB(GL_TEXTURE0_ARB+i);
                    glGetBooleanv(GL_TEXTURE_2D, &texenable[i]);
                    glGetIntegerv(GL_TEXTURE_BINDING_2D, (GLint*)&texbinding[i]);
                    //LOGD(LFB, "LFB lockstate save bind texture %d %d\n", i, texbinding[i]);
                    if(GLExt._GL_ARB_sampler_objects)
                        glGetIntegerv(GL_SAMPLER_BINDING, &samplers[i]);
                }
                p_glActiveTextureARB(GL_TEXTURE0_ARB);
            }
        }
    }

    enum RestoreType
    {
        VIEWPORT = 0x01,
        STATES = 0x02,
        TEXTURES = 0x04,

        ALL = 0xFFFFFFFF,
    };

    void Restore(int type = ALL)
    {
        if((!DstBuffer.Lock && !SrcBuffer.Lock) || type )
        {
            if((type == ALL) && (!DstBuffer.Lock && !SrcBuffer.Lock) && lockcount)
            {
                //LOGD(OPENGL_DEBUG, "lfb state pop matrix: type=%d, rlock=%d, wlock=%d, lockcount=%d\n", type, DstBuffer.Lock, SrcBuffer.Lock, lockcount);
                glMatrixMode(GL_TEXTURE);
                glPopMatrix();
                glMatrixMode(GL_PROJECTION);
                glPopMatrix();
            }

            if(type&VIEWPORT)
            {
                glViewport(viewports[0], viewports[1], viewports[2], viewports[3]); //the clip window may not changed, thus not restored, but internal viewport may change.
                grClipWindow(clipwindow[0], clipwindow[1], clipwindow[2], clipwindow[3]);
            }
            
            if(type&STATES)
            {
                if(scissor)
                    glEnable(GL_SCISSOR_TEST);
                else
                    glDisable(GL_SCISSOR_TEST);
                if(depthtest)
                    glEnable(GL_DEPTH_TEST);
                else
                    glDisable(GL_DEPTH_TEST);

                glStencilMask(0);
                glDisable(GL_STENCIL_TEST);

                if(OpenGL_IsAlphaTest_Enable())
                    glEnable(GL_ALPHA_TEST);
                else
                    glDisable(GL_ALPHA_TEST);
                if(OpenGL.Blend)
                    glEnable(GL_BLEND);
                else
                    glDisable(GL_BLEND);
                glAlphaFunc(OpenGL.AlphaTestFunction, OpenGL.AlphaReferenceValue);
                glColorMask(Glide.State.ColorMask, Glide.State.ColorMask, Glide.State.ColorMask, Glide.State.AlphaMask);
                glDepthMask(OpenGL.DepthBufferWritting);
                OGLFbo.DrawBuffer(OpenGL.RenderBuffer);
            }

            if(type&TEXTURES)
            {
                glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, texenv);
                //LOGD(LFB, "LFB lockstate restore bind texture %d %d\n", 0, texbinding[0]);
                glBindTexture(GL_TEXTURE_2D, texbinding[0]);
                if(texenable[0])
                    glEnable(GL_TEXTURE_2D);
                else
                    glDisable(GL_TEXTURE_2D);

                if(GLExt._GL_ARB_sampler_objects)
                    p_glBindSampler(0, samplers[0]);

                if(GLExt.MultiTexCount > 1)
                {
                    for(int i = 1; i <  LFB_MAX_TEX; ++i)
                    {
                        p_glActiveTextureARB(GL_TEXTURE0_ARB+i);
                        //LOGD(LFB, "LFB lockstate restore bind texture %d %d\n", i, texbinding[i]);
                        glBindTexture(GL_TEXTURE_2D, texbinding[i]);
                        if(texenable[i])
                            glEnable(GL_TEXTURE_2D);
                        else
                            glDisable(GL_TEXTURE_2D);

                        if(GLExt._GL_ARB_sampler_objects)
                            p_glBindSampler(i, samplers[i]);
                    }
                    p_glActiveTextureARB(GL_TEXTURE0_ARB);
                }
            }

            if((type == ALL) && (!DstBuffer.Lock && !SrcBuffer.Lock))
                lockcount = 0;
        }
    }

};

static LfbLockState LFBLockstate;

static GLint LFB_RGBASwizzle[4][4] =
{
    {GL_BLUE, GL_GREEN, GL_RED, GL_ALPHA}, //GR_COLORFORMAT_ARGB
    {GL_RED, GL_GREEN, GL_BLUE, GL_ALPHA}, //GR_COLORFORMAT_ABGR
    {GL_ALPHA, GL_BLUE, GL_GREEN, GL_RED}, //GR_COLORFORMAT_RGBA
    {GL_GREEN, GL_BLUE, GL_ALPHA, GL_RED}, //GR_COLORFORMAT_BGRA
};

static GLint LFB_5551Swizzle[4][4] =
{
    {0, 0, 0, 0}, //GR_COLORFORMAT_ARGB
    {0, 0, 0, 0}, //GR_COLORFORMAT_ABGR
    {GL_RED, GL_GREEN, GL_BLUE, GL_ALPHA}, //GR_COLORFORMAT_RGBA
    {GL_BLUE, GL_GREEN, GL_RED, GL_ALPHA}, //GR_COLORFORMAT_BGRA
};

static GLint LFB_1555Swizzle[4][4] =
{
    {GL_BLUE, GL_GREEN, GL_RED, GL_ALPHA}, //GR_COLORFORMAT_ARGB
    {GL_RED, GL_GREEN, GL_BLUE, GL_ALPHA}, //GR_COLORFORMAT_ABGR
    {0, 0, 0, 0}, //GR_COLORFORMAT_RGBA
    {0, 0, 0, 0}, //GR_COLORFORMAT_BGRA
};

static FxU32                   GlideWindowTotalPixels;
static FxU32                   OpenGLWindowTotalPixels;
static FxU32                   *LFB_Buff;
//frame buffers
static FxU16*                  LFB_Data;
static FxU16*                  LFB_Backup;
static FxU32                   LFB_Size;
static FxU32                   LFB_Stride; //stride in FxU16, not in bytes

static FxU16 constDepth = 0;
static GrAlpha_t constAlpha = 0xFF;
static FakePGTexture* fake_tex[2];

static GrLfbWriteMode_t LFB_CurrrentWriteMode;

static GLuint LFB_ShaderTexture565;
static GLuint LFB_Texture8888; //use for FBO enabled.
static int LFB_Texture8888_Width;
static int LFB_Texture8888_Height;
static float BlueScreenChromaKey[4];

enum
{
    LFB_SHADER2 = 0,
    LFB_SHADER_PIPELINE2 = 1,
    LFB_SHADER1 = 2,
    LFB_SHADER_PIPELINE1 = 3,
    LFB_SHADER_PP = 4,
    LFB_SHADER_COUNT,
};

static OGLShader_ExtInfo LFBShaderInfo[LFB_SHADER_COUNT] = 
{
    {2, false, false, false,},
    {2, true, true, false,},
    {1, false, true, false,},
    {1, true, true, false,},
    {1, false, false, false,},
};

static GLProgram* LFB_Shaders[LFB_SHADER_COUNT];
static bool LFB_UseShader;

static FxBool LFB_LockRead(GrBuffer_t buffer, GrOriginLocation_t ori, void* dest)
{
    bool isAlpha;// = (buffer == GR_BUFFER_ALPHABUFFER);
    bool isDepth;// = (buffer == GR_BUFFER_DEPTHBUFFER);

    if(buffer == GR_BUFFER_AUXBUFFER)
    {
        //it is not correct to check the states here.
        //whether depth or alpha was written should be recorded on draw calls.
        isDepth = (Glide.State.DepthBufferMode != GR_DEPTHBUFFER_DISABLE);
        isAlpha = (Glide.State.AlphaMask != 0) &&
            ( 
            (Glide.State.AlphaBlendRgbSf == GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendRgbSf == GR_BLEND_ONE_MINUS_DST_ALPHA) ||
            (Glide.State.AlphaBlendRgbDf == GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendRgbDf == GR_BLEND_ONE_MINUS_DST_ALPHA) ||
            (Glide.State.AlphaBlendAlphaSf== GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendAlphaSf == GR_BLEND_ONE_MINUS_DST_ALPHA) ||
            (Glide.State.AlphaBlendAlphaDf == GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendAlphaDf == GR_BLEND_ONE_MINUS_DST_ALPHA)
            );
        
        if((!isDepth && !isAlpha))
        {
            LOGW(LFB, "LFB lock read auxbuffer without alpha buffering or depth buffering.\n");
            return FXFALSE;
        }
        if(isDepth && isAlpha)
        {
            LOGW(LFB, "LFB lock read auxbuffer with both alpha buffering and depth buffering enabled.\n");
            return FXFALSE;
        }
    }
    
    bool FmtMatch = isDepth || (Glide.ColorBits == 16);
    bool DimMatch = (OpenGL.ViewOffsetX == 0 && OpenGL.ViewOffsetY == 0 && OpenGL.ViewWidth == Glide.WindowWidth && OpenGL.ViewHeight == Glide.WindowHeight);
    bool flip = (ori == GR_ORIGIN_UPPER_LEFT);
    GLenum glbuffer = (buffer == GR_BUFFER_FRONTBUFFER ? GL_FRONT : GL_BACK);

    if(!FmtMatch || !DimMatch || flip || GLExt.ShaderEnabled || GLExt._GL_EXT_framebuffer_object)
    {
        OGLFbo.ReadFrameBuffer(glbuffer, isDepth, flip);
        glBindTexture(GL_TEXTURE_2D, isDepth ? OGLFbo.ReadTextureDepth : OGLFbo.ReadTexture565);
        //download to system memory
        if(isDepth)
        {
            LOGD(LFB, "lfb reading depth\n");
            glGetTexImage(GL_TEXTURE_2D, 0, GL_RED, GL_UNSIGNED_SHORT, dest);
        }
        else
            glGetTexImage(GL_TEXTURE_2D, 0, GL_RGB, OGLFbo.TextureType565, dest);
    }
    else
    {
        glReadBuffer(glbuffer);
        if(isDepth)
            glReadPixels( 0, 0,
                    Glide.WindowWidth, Glide.WindowHeight,
                    GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT,
                    dest);
        else
            glReadPixels( 0, 0,
                    Glide.WindowWidth, Glide.WindowHeight,
                    GL_RGB, OGLFbo.TextureType565,
                    dest);
    }
    return FXTRUE;
}


//**************************************************************
// LFB Write Modes
//**************************************************************

struct LFBWriteMode
{
    GLenum InternalFmt;
    GLenum Fmt;
    GLenum Type;
    FxU32 PixelBytes;
    int TexCount;
    FxBool HasAlpha;

    GLuint Tex; //gl tex num
    void*  Data;
    float InvWidth;
    float InvHeight;
    FxU32 BlueScreen;
    
    virtual ~LFBWriteMode() {}

    virtual void WriteLock() = 0;

    //Shader
    virtual void WriteUnlock_Shader() = 0;
    virtual void WriteUnlock_End() {}

    //CPU
    virtual bool PixelChanged(FxU32 loc, FxU32& changed_GLRGBA) = 0;
};

struct LFBWriteMode565 : public LFBWriteMode
{
    LFBWriteMode565(void* data, GLint tex, float width, float height)
    {
        Fmt = InternalFmt = GL_RGB;
        Type = OGLFbo.TextureType565;
        PixelBytes = sizeof(FxU16);
        TexCount = 2;
        HasAlpha = 0;
        Tex = tex; //unused
        Data = data;
        InvWidth = 1.0f/width;
        InvHeight = 1.0f/height;
        BlueScreen = BLUE_SCREEN;
    }

    virtual void WriteLock()
    {
        if(SrcBuffer.Lock && !LFB_UseShader)
            memcpy(LFB_Backup, LFB_Data, LFB_Stride*sizeof(FxU16)*Glide.WindowHeight);
    }
    virtual void WriteUnlock_Shader()
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, LFB_ShaderTexture565);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, OGLFbo.ReadTexWidth);
        //LOGD(DEFAULT, "uploading tex, middle=%x\n", ((FxU16*)Data)[LFB_Stride*Glide.WindowHeight/2+Glide.WindowWidth/2]);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight, Fmt, Type, Data);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

        p_glActiveTextureARB(GL_TEXTURE0_ARB+1);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, OGLFbo.ReadTexture565); //read texture should be BLUE_SCREEN if srcbuffer not locked, otherwise it should be the GL frame buffer content
        p_glActiveTextureARB(GL_TEXTURE0_ARB);
    }

    virtual bool PixelChanged(FxU32 loc, FxU32& changed_GLRGBA)
    {
        bool changed = LFB_Data[loc] != LFB_Backup[loc];
        if(changed)
            changed_GLRGBA = (Type == GL_UNSIGNED_SHORT_5_6_5) ? LFB_565_TO_GLRGBA(LFB_Data[loc], 0xFFUL) : LFB_565REV_TO_GLRGBA(LFB_Data[loc], 0xFFUL);
        return changed;
    }
};

struct LFBWriteMode8888 : public LFBWriteMode
{
    LFBWriteMode8888(void* data, GLint tex, float width, float height, bool alpha)
    {
        Fmt = InternalFmt = GL_RGBA;
        Type = GL_UNSIGNED_BYTE;
        PixelBytes = sizeof(FxU32);
        TexCount = 1;
        HasAlpha = alpha;

        Tex = tex;
        Data = data;
        InvWidth = 1.0f/width;
        InvHeight = 1.0f/height;

        //LOGD(LFB, "init write mode 8888:  w=%f,h=%f,tex=%d\n", width, height, tex);

        FxU32 rgba = (OGLFbo.TextureType565 == GL_UNSIGNED_SHORT_5_6_5) ? LFB_565_TO_GLRGBA(BLUE_SCREEN, 0) : LFB_565REV_TO_GLRGBA(BLUE_SCREEN, 0);
        BlueScreen = ConvertColor(rgba, GR_COLORFORMAT_ABGR);
    }

    virtual void WriteLock()
    {
        FxU32* buff = (FxU32*)Data;
        //GL_RGBA (byte order) is glide ABGR (logical order) on little endian platform.
        //convert GR_COLORFORMAT_ABGR to LFB format (glide state).
        //Note: although the fmt of the texture object is GL_RGBA, it will be swizzled on use.
        for(FxU32 i = 0; i < Glide.WindowHeight; ++i)
        {
            for(FxU32 j = 0; j < Glide.WindowWidth; ++j)
                buff[i*LFB_Stride+j] = BlueScreen;
        } 
    }
    virtual void WriteUnlock_Shader()
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture( GL_TEXTURE_2D, Tex );
        glPixelStorei(GL_UNPACK_ROW_LENGTH, OGLFbo.ReadTexWidth);
        glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight, Fmt,
            Type, Data);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

        if(GLExt._GL_ARB_texture_swizzle)
            glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, LFB_RGBASwizzle[Glide.State.ColorFormat]);
    }

    virtual void WriteUnlock_End()
    {
        if(GLExt._GL_ARB_texture_swizzle) //restore swizzle if the texture is shared for other use.
            glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, LFB_RGBASwizzle[GR_COLORFORMAT_ABGR]);
    }

    virtual bool PixelChanged(FxU32 loc, FxU32& changed_GLRGBA)
    {
        FxU32* buff = (FxU32*)Data;
        bool changed = buff[loc] != BlueScreen;
        if(changed)
        {
            FxU8 r,g,b,a;
            ConvertColorB(buff[loc], r, g, b, a);
            //may work for alpha blend using src alpha, or alpha test EQ or GE, but it depends on the client,
            //if the client write a=0 but use pipeline alpha blend/test that a=0 is valid, 
            if(!(OG_LFB_PIXELPIPELINE && DstBuffer.PixelPipeline) || !HasAlpha) a = 0xFF;

            changed_GLRGBA = ((FxU32)r) | (((FxU32)g)<<8) | (((FxU32)b)<<16) | (((FxU32)a)<<24);
        }
        return changed;
    }
};

//UNTESTED
struct LFBWriteMode5551 : public LFBWriteMode
{
    GLint (*Swizzle)[4];
    FxU16 Alpha;
    FxU16* CustomData;

    typedef FxU32 (*Convert_GLRGBA)(FxU16, FxU16);
    static Convert_GLRGBA CvtFn[4];
    static FxU32 Cvt5551toRGBA(FxU16 c, FxU16 a)
    {
        return (((c|a)&0x1)<<31) | ((c&0x3E) << 18) | ((c&0x7C0)<<5) | ((c&0xF800)>>8);
    }
    static FxU32 Cvt5551toRGBA_Swap(FxU16 c, FxU16 a)
    {
        return (((c|a)&0x1)<<31) | ((c&0x3E) << 2) | ((c&0x7C0)<<5) | ((c&0xF800)<<8);
    }
    static FxU32 Cvt1555toRGBA(FxU16 c, FxU16 a)
    {
        return (((c|a)&0x8000)<<16) | ((c&0x1F)<<3) | ((c&0x3E0)<<6) | ((c&0x7C00)<<9);
    }
    static FxU32 Cvt1555toRGBA_Swap(FxU16 c, FxU16 a)
    {
        return (((c|a)&0x8000)<<16) | ((c&0x1F)<<19) | ((c&0x3E0)<<6) | ((c&0x7C00)>>7);
    }

    LFBWriteMode5551(void* data, bool alpha)
    {
        if(Glide.State.ColorFormat == GR_COLORFORMAT_ABGR || Glide.State.ColorFormat == GR_COLORFORMAT_ARGB)
        {
            Fmt = GL_RGBA;
            InternalFmt = GL_BGRA_EXT;
            Type = GL_UNSIGNED_SHORT_1_5_5_5_REV;
            Swizzle = LFB_1555Swizzle;

            BlueScreen = ((BLUE_SCREEN&0xFFC0) >> 1) | (BLUE_SCREEN&0x1F); //GR_COLORFORMAT_ARGB
            if(Glide.State.ColorFormat == GR_COLORFORMAT_ABGR)
                BlueScreen = (BlueScreen&0x3E0) | ((BlueScreen&0x7C00)>>10) | ((BlueScreen&0x1F)<<10);
        }
        else
        {
            Fmt = GL_RGBA;
            InternalFmt = GL_RGBA;
            Type = GL_UNSIGNED_SHORT_5_5_5_1_EXT;
            Swizzle = LFB_5551Swizzle;

            BlueScreen = ((BLUE_SCREEN&0x3FF) << 1) | (BLUE_SCREEN&0xF800); //GR_COLORFORMAT_RGBA
            if(Glide.State.ColorFormat == GR_COLORFORMAT_BGRA)
                BlueScreen = (BlueScreen&0x7C0) | ((BlueScreen&0xF800)>>10) | ((BlueScreen&0x3E)<<10);
        }
        PixelBytes = sizeof(FxU16);
        TexCount = 1;
        HasAlpha = alpha;
        Alpha = alpha ? 0 : 0xFFFF; //if has no alpha, set to 1

        Tex = 0;
        Data = data;
        InvWidth = OGLFbo.InvReadTexWidth;
        InvHeight = OGLFbo.InvReadTexHeight;

        CustomData = NULL;
    }

    ~LFBWriteMode5551()
    {
        if(Tex)
            glDeleteTextures(1, &Tex);
        if(CustomData)
            delete[] CustomData;
    }

    virtual void WriteLock()
    {
        if(Data == NULL)
            Data = CustomData = new FxU16[OGLFbo.ReadTexWidth*OGLFbo.ReadTexHeight];

        FxU16* buff = (FxU16*)Data;
        for(FxU32 i = 0; i < Glide.WindowHeight; ++i)
        {
            for(FxU32 j = 0; j < Glide.WindowWidth; ++j)
                buff[i*LFB_Stride+j] = BlueScreen;
        } 
    }
    virtual void WriteUnlock_Shader()
    {
        if(Tex == 0)
        {
            glGenTextures(1, &Tex);
            glBindTexture( GL_TEXTURE_2D, Tex );
            glTexImage2D(GL_TEXTURE_2D, 0, InternalFmt, OGLFbo.ReadTexWidth, OGLFbo.ReadTexHeight, 0, Fmt, Type, NULL);
            if(GLExt._GL_ARB_texture_swizzle)
                glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, Swizzle[Glide.State.ColorFormat]);
        }

        glEnable(GL_TEXTURE_2D);
        glBindTexture( GL_TEXTURE_2D, Tex );
        glPixelStorei(GL_UNPACK_ROW_LENGTH, OGLFbo.ReadTexWidth);
        glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight, Fmt,
            Type, Data);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    }

    virtual bool PixelChanged(FxU32 loc, FxU32& changed_GLRGBA)
    {
        FxU16* buff = (FxU16*)Data;
        bool changed = buff[loc] != BlueScreen;
        if(changed)
            changed_GLRGBA = CvtFn[Glide.State.ColorFormat](buff[loc], Alpha);
        return changed;
    }
};

LFBWriteMode5551::Convert_GLRGBA LFBWriteMode5551::CvtFn[4] = 
{
    LFBWriteMode5551::Cvt1555toRGBA_Swap,
    LFBWriteMode5551::Cvt1555toRGBA,
    LFBWriteMode5551::Cvt5551toRGBA,
    LFBWriteMode5551::Cvt5551toRGBA_Swap,
};

//GR_LFBWRITEMODE_565 ... GR_LFBWRITEMODE_ZA16
static LFBWriteMode* LFBWriteModes[0x10];

//**************************************************************
// public functions
//**************************************************************

void LFB_Open()
{
    LFB_Close();
    OGLFbo.Init();
    LFBLockstate.Reset();

    OpenGLWindowTotalPixels = OpenGL.ViewWidth * OpenGL.ViewHeight;
    GlideWindowTotalPixels = Glide.WindowWidth * Glide.WindowHeight;

    LFB_Size = OGLFbo.ReadTexWidth*OGLFbo.ReadTexHeight;
    LFB_Stride = OGLFbo.ReadTexWidth;

    LFB_Buff = new FxU32[ OpenGLWindowTotalPixels ];
    LFB_Data = new FxU16[ LFB_Size ];
    LFB_Backup = new FxU16[ LFB_Size ];

    // Just checking
    if ( ( !LFB_Data ) || ( !LFB_Backup ) || ( !LFB_Buff ) )
    {
        LOGE(INIT, "Could NOT allocate sufficient memory for Buffers... Sorry\n" );
        exit( -1 );
    }

    assert(LFB_Size <= OpenGLWindowTotalPixels);
    //LOGD(INIT|LFB|DEFAULT, "lfb src=%x dest=%x\n", LFB_Data, LFB_Backup);
    memset(LFB_Data, BLUE_SCREEN, LFB_Size*sizeof(FxU16));
    memset(LFB_Backup, BLUE_SCREEN, LFB_Size*sizeof(FxU16));

    if(!GLExt._GL_ARB_texture_swizzle)
        LOGE(INIT, "GL_ARB_texture_swizzle not supported, LFB functions may not work properly.\n");

    LFB_CurrrentWriteMode = GR_LFBWRITEMODE_565;

    glBindTexture(GL_TEXTURE_2D, OGLFbo.ReadTexture565);
    glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight, GL_RGB, OGLFbo.TextureType565, LFB_Backup );

    if(GLExt.ShaderEnabled)
    {
        static int AA = CFG_GetInt("render.AA");
        LFBShaderInfo[LFB_SHADER_PP].fxaa = (AA == 1);
        LFB_UseShader = OG_LFB_SHADER && OGLShader_GenPrograms(LFB_Shaders, LFBShaderInfo, LFB_SHADER_COUNT, LFB_MAX_TEX);

        if(LFB_UseShader)
        {
            glGenTextures(1, &LFB_ShaderTexture565);
            glBindTexture( GL_TEXTURE_2D, LFB_ShaderTexture565 );
            glTexImage2D( GL_TEXTURE_2D, 0, GL_RGB, OGLFbo.ReadTexWidth, OGLFbo.ReadTexHeight, 0, GL_RGB, OGLFbo.TextureType565, NULL );
            glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
            glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
        }
    }

    if(GLExt._GL_EXT_framebuffer_object || Glide.ColorBits != 32)
    {
        //cannot sampling color texture to render to color texture itself, no re-use
        glGenTextures(1, &LFB_Texture8888);
        glBindTexture( GL_TEXTURE_2D, LFB_Texture8888 );
        glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, OGLFbo.ReadTexWidth, OGLFbo.ReadTexHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
        LFB_Texture8888_Width = OGLFbo.ReadTexWidth;
        LFB_Texture8888_Height = OGLFbo.ReadTexHeight;
    }
    else
    {
        //re-use color texture
        LFB_Texture8888 = OGLFbo.ColorTexture;
        LFB_Texture8888_Width = OGLFbo.TextureWidth;
        LFB_Texture8888_Height = OGLFbo.TextureHeight;
    }

    glBindTexture( GL_TEXTURE_2D, 0 );

    fake_tex[0] = new FakePGTexture(0, TexDB_Instance);
    fake_tex[0]->Init(OGLFbo.ReadTexWidth, OGLFbo.ReadTexHeight);
    fake_tex[1] = new FakePGTexture(1, TexDB_Instance);
    fake_tex[1]->Init(OGLFbo.ReadTexWidth, OGLFbo.ReadTexHeight);

    //write modes
    LFBWriteModes[GR_LFBWRITEMODE_565] = new LFBWriteMode565(LFB_Data, 0, OGLFbo.ReadTexWidth, OGLFbo.ReadTexHeight);
    LFBWriteModes[GR_LFBWRITEMODE_8888] = new LFBWriteMode8888(LFB_Buff, LFB_Texture8888, LFB_Texture8888_Width, LFB_Texture8888_Height, true);
    LFBWriteModes[GR_LFBWRITEMODE_888] = new LFBWriteMode8888(LFB_Buff, LFB_Texture8888, LFB_Texture8888_Width, LFB_Texture8888_Height, false);
    //re-use LFB_Backup, assume client only use one write mode: if 555/5551 is used, it won't use rgb565, otherwise the data is messed up.
    LFBWriteModes[GR_LFBWRITEMODE_1555] = new LFBWriteMode5551(LFB_Backup, true);
    LFBWriteModes[GR_LFBWRITEMODE_555] = new LFBWriteMode5551(LFB_Backup, false);

    FxU32 rgba = (OGLFbo.TextureType565 == GL_UNSIGNED_SHORT_5_6_5) ? LFB_565_TO_GLRGBA(BLUE_SCREEN, 0) : LFB_565REV_TO_GLRGBA(BLUE_SCREEN, 0);
    GrColor_t bluescreen = ConvertColor(rgba, GR_COLORFORMAT_ABGR);
    ConvertColorF(bluescreen, BlueScreenChromaKey[0], BlueScreenChromaKey[1], BlueScreenChromaKey[2], BlueScreenChromaKey[3]);
    BlueScreenChromaKey[3] = 1.0f; //w=enable/disable

    LOGD(INIT, "LFB init done.\n");
}

void LFB_Close()
{
    LOGD(DEFAULT, "LFB close\n");
    if(LFB_ShaderTexture565)
        glDeleteTextures(1, &LFB_ShaderTexture565);
    LFB_ShaderTexture565 = 0;

    if(LFB_Texture8888 != OGLFbo.ColorTexture)
        glDeleteTextures(1, &LFB_Texture8888);
    LFB_Texture8888 = 0;

    for(int i = 0; i < ARRAYSIZE(LFBWriteModes); ++i)
    {
        delete LFBWriteModes[i];
        LFBWriteModes[i] = NULL;
    }

    delete[] LFB_Data;
    delete[] LFB_Backup;
    LFB_Backup = LFB_Data = NULL;
    delete[] LFB_Buff;
    LFB_Buff = NULL;
    delete fake_tex[0];
    fake_tex[0] = NULL;
    delete fake_tex[1];
    fake_tex[1] = NULL;

    OGLFbo.Close();
    LOGD(INIT, "LFB close done.\n");
}

void LFB_PostProcess(FxBool frameCleared)
{
    LOGD(LFB, "lfb pp buffer=%x gamma %f %f %f\n", (GLenum)OpenGL.RenderBuffer, OpenGL.Gamma[0], OpenGL.Gamma[1], OpenGL.Gamma[2]);

    if(!GLExt._GL_EXT_framebuffer_object)
    {
        if(!frameCleared)
            return;
        if(!LFB_UseShader)
            return;
        if(!(OG_SHADER_GAMMA_CORRECTION && OpenGL.GammaCorretion || LFBShaderInfo[LFB_SHADER_PP].fxaa))
            return;
    }

    LFBLockstate.Save();
    //LOGD(LFB, "LFB_PostProcess save states %d\n", LFBLockstate.lockcount);

    if(GLExt._GL_ARB_sampler_objects)
        p_glBindSampler(0, 0); //use texture sampler states

    //disable gamma correction for non-fullscreen rendering, otherwise the gamma correction is performed multiple times and
    //accumulated, making colors brighter each frame.
    //or we can set shader program to NULL, but the postprocess shader may have new features in the future.
    if(!frameCleared && OpenGL.GammaCorretion && LFB_Shaders[LFB_SHADER_PP])
    {
        p_glUseProgramObjectARB(LFB_Shaders[LFB_SHADER_PP]->Handle);
        p_glUniform4fARB(LFB_Shaders[LFB_SHADER_PP]->Gamma, 1, 1, 1, 1);
        LFB_Shaders[LFB_SHADER_PP]->UniformDirtyMask &= ~(1<<SU_GAMMA); //dirty hack: internal detail
    }

    OGLFbo.FinalizeFrame(LFB_Shaders[LFB_SHADER_PP]);

    if(!frameCleared && OpenGL.GammaCorretion && LFB_Shaders[LFB_SHADER_PP])
    {
        p_glUseProgramObjectARB(LFB_Shaders[LFB_SHADER_PP]->Handle);
        p_glUniform4fvARB(LFB_Shaders[LFB_SHADER_PP]->Gamma, 1, OpenGL.Gamma);
    }

    if((!DstBuffer.Lock && !SrcBuffer.Lock))
    {
        //LOGD(LFB, "LFB_PostProcess restore states\n");
        LFBLockstate.Restore();
    }
}

//*************************************************
FX_ENTRY FxBool FX_CALL
grLfbLock( GrLock_t dwType, 
           GrBuffer_t dwBuffer, 
           GrLfbWriteMode_t dwWriteMode,
           GrOriginLocation_t dwOrigin, 
           FxBool bPixelPipeline, 
           GrLfbInfo_t *lfbInfo )
{
    #ifdef GLIDE3
    if(lfbInfo == NULL || lfbInfo->size != sizeof(GrLfbInfo_t))
        return FXFALSE;
    #endif

    RenderDrawPrimitives( );

    LOGD(CRITICAL|LFB, "grLfbLock( %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline ); 

    if(dwWriteMode && (dwWriteMode != GR_LFBWRITEMODE_ANY && dwWriteMode != GR_LFBWRITEMODE_565)) LOGW(LFB, "lfb wmode: %x\n", dwWriteMode);

    //Note: according to glid2x/3x manual, only GR_BUFFER_FRONTBUFFER, GR_BUFFER_BACKBUFFER, and GR_BUFFER_AUXBUFFER are supported,
    //so the code checking GR_BUFFER_DEPTHBUFFER may be not needed.
    #define CHECK_ALPHADEPTHBUFFER 0

    #if CHECK_ALPHADEPTHBUFFER
    if(dwBuffer == GR_BUFFER_ALPHABUFFER) //not supported yet, need cpu processing
    {
        LOGW(LFB, "lfb lock unsupported %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
        return FXFALSE;
    }
    //not supported yet, wbuffer needs CPU processing, (4 exp 12 mantissa)
    if(dwBuffer == GR_BUFFER_DEPTHBUFFER && (Glide.State.DepthBufferMode == GR_DEPTHBUFFER_WBUFFER || Glide.State.DepthBufferMode == GR_DEPTHBUFFER_WBUFFER_COMPARE_TO_BIAS))
    {
        LOGW(LFB, "lfb lock unsupported %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
        return FXFALSE;
    }
    if ( (dwType & 1) && dwBuffer == GR_BUFFER_DEPTHBUFFER )
    {
        LOGW(LFB, "lfb lock unsupported %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
        return FXFALSE; //texture to depth needs special shader
    }
    #endif

    if(dwWriteMode == GR_LFBWRITEMODE_ANY)
    {
        if(dwBuffer == GR_BUFFER_FRONTBUFFER || dwBuffer == GR_BUFFER_BACKBUFFER)
            dwWriteMode = GR_LFBWRITEMODE_565;
        #if CHECK_ALPHADEPTHBUFFER
        else if(dwBuffer == GR_BUFFER_DEPTHBUFFER || dwBuffer == GR_BUFFER_ALPHABUFFER)
            dwWriteMode = GR_LFBWRITEMODE_ZA16;
        #endif
    }

    if((dwBuffer == GR_BUFFER_FRONTBUFFER || dwBuffer == GR_BUFFER_BACKBUFFER) && dwWriteMode != LFB_CurrrentWriteMode)
    {
        if(LFBWriteModes[dwWriteMode] == NULL)
        {
            LOGW(LFB|DEFAULT, "lfb lock unsupported %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
            lfbInfo->lfbPtr = LFB_Buff; //just for safety
            return FXFALSE; //not supported
        }
        LFB_CurrrentWriteMode = dwWriteMode;
    }

    if(dwOrigin == GR_ORIGIN_ANY)
        dwOrigin = GR_ORIGIN_UPPER_LEFT; //default value from Glide programming guide

    LFBLockstate.Save();

    if(GLExt._GL_ARB_sampler_objects)
    {
        //use texture sampler states
        p_glBindSampler(0, 0);
        p_glBindSampler(1, 0);
    }

    if ( dwType & 1 )
    {
        DstBuffer.Lock            = true;
        DstBuffer.Type            = dwType;
        DstBuffer.Buffer          = dwBuffer;
        DstBuffer.WriteMode       = dwWriteMode;
        DstBuffer.PixelPipeline   = bPixelPipeline;

        LFBWriteModes[dwWriteMode]->WriteLock();

        lfbInfo->origin = dwOrigin;
        lfbInfo->lfbPtr = LFBWriteModes[dwWriteMode]->Data;
        lfbInfo->writeMode = dwWriteMode;
        lfbInfo->strideInBytes = LFB_Stride*LFBWriteModes[dwWriteMode]->PixelBytes;
    }
    else
    {
        //Note: for read buffer, the format always are RGB565 (or BGR565, depend on the choosed colorformat on init)
        if(!DstBuffer.Lock)
        {
            if(!LFB_LockRead(dwBuffer, dwOrigin, LFB_Data))
            {
                LOGE(LFB, "lfb lock failed %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
                LFBLockstate.Restore();
                return FXFALSE;
            }
        }
        else
        {
            if(LFB_CurrrentWriteMode == GR_LFBWRITEMODE_565)
            {
                if(!LFB_LockRead(dwBuffer, dwOrigin, LFB_Buff))
                {
                    LOGE(LFB, "lfb lock failed %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
                    LFBLockstate.Restore();
                    return FXFALSE;
                }
                FxU16* tmp = (FxU16*)LFB_Buff;

                for(FxU32 i = 0; i < Glide.WindowHeight; ++i)
                {
                    for(FxU32 j = 0; j < Glide.WindowWidth; ++j)
                    {
                        int idx = i*LFB_Stride+j;
                        if(LFB_Data[idx] == LFB_Backup[idx])
                            LFB_Data[idx] = tmp[idx];
                        if(!LFB_UseShader)
                            LFB_Backup[idx] = tmp[idx];
                    }
                } 
            }
            else
            {
                if(!LFB_LockRead(dwBuffer, dwOrigin, LFB_Data))
                {
                    LOGE(LFB, "lfb lock failed %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
                    LFBLockstate.Restore();
                    return FXFALSE;
                }
            }
        }
        LFBLockstate.Restore(LfbLockState::VIEWPORT); //restore for further write locks

        SrcBuffer.Lock            = true;
        SrcBuffer.Type            = dwType;
        SrcBuffer.Buffer          = dwBuffer;
        SrcBuffer.WriteMode       = dwWriteMode;
        SrcBuffer.PixelPipeline   = bPixelPipeline;

        lfbInfo->lfbPtr = SrcBuffer.Address = LFB_Data;
        lfbInfo->origin = dwOrigin;
        lfbInfo->writeMode = dwWriteMode;
        lfbInfo->strideInBytes = LFB_Stride*sizeof(FxU16);
    }
    return FXTRUE;
}

//*************************************************
FX_ENTRY FxBool FX_CALL
grLfbUnlock( GrLock_t dwType, GrBuffer_t dwBuffer )
{ 
    LOGD(CRITICAL|LFB, "grLfbUnlock( %d, %d )\n", dwType, dwBuffer );

    if ( !(dwType & GR_LFB_WRITE_ONLY) )
    {
        if ( !SrcBuffer.Lock )
            return FXFALSE;

        SrcBuffer.Lock = false;

        if(LFB_CurrrentWriteMode == GR_LFBWRITEMODE_565)
        {
            for(FxU32 i = 0; i < Glide.WindowHeight; ++i)
            {
                for(FxU32 j = 0; j < Glide.WindowWidth; ++j)
                {
                    int idx = i*LFB_Stride+j;
                    if(!DstBuffer.Lock)
                        LFB_Data[idx] = BLUE_SCREEN;
                    else
                    {
                        if(LFB_Data[idx] == LFB_Backup[idx])
                            LFB_Data[idx] = BLUE_SCREEN;
                    }
                    if(!LFB_UseShader)
                        LFB_Backup[idx] = BLUE_SCREEN;
                }
            }
            if(LFB_UseShader)
            {
                glBindTexture(GL_TEXTURE_2D, OGLFbo.ReadTexture565);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight, GL_RGB, OGLFbo.TextureType565, LFB_Backup);
            }
        }
        LFBLockstate.Restore();
        return FXTRUE; 
    }

    if ( ! DstBuffer.Lock )
        return FXFALSE;
        
    FxU32 maxx, maxy, minx, miny;
    float mins, mint, maxs, maxt;
    float ooz;
    float texscale_ffp_x, texscale_ffp_y;
    bool lfb_alpha = LFBWriteModes[LFB_CurrrentWriteMode]->HasAlpha;

    if(LFB_UseShader)
    {
        LFBWriteModes[LFB_CurrrentWriteMode]->WriteUnlock_Shader();

        mins = mint = 0;
        maxs = (float)Glide.WindowWidth;
        maxt = (float)Glide.WindowHeight;
        minx = miny = 0;
        maxx = Glide.WindowWidth;
        maxy = Glide.WindowHeight;
        //LOGD(LFB, "maxs: %f maxt %f maxx %d maxy %d\n", maxs, maxt, maxx, maxy);
        ooz = constDepth;
    }
    else
    {
        maxx = maxy = 0;
        minx = Glide.WindowWidth;
        miny = Glide.WindowHeight;
        ooz = constDepth/65535.0f;
        texscale_ffp_x = 1.0f/(float)LFB_Texture8888_Width;
        texscale_ffp_y = 1.0f/(float)LFB_Texture8888_Height;
        const FxU32 alpha32 = 0xFF000000;

        for(FxU32 y = 0; y < Glide.WindowHeight; ++y)
        {
            for(FxU32 x = 0; x < Glide.WindowWidth; ++x)
            {
                FxU32 ii = y * LFB_Stride + x;

                if ( LFBWriteModes[LFB_CurrrentWriteMode]->PixelChanged(ii, LFB_Buff[ii]) )
                {
                    if ( x > maxx ) maxx = x;
                    if ( y > maxy ) maxy = y;
                    if ( x < minx ) minx = x;
                    if ( y < miny ) miny = y;
                } else
                    LFB_Buff[ ii ] = 0xFFFFFFFF & (~alpha32);
            }
        }

        if(maxx >= minx)
        {
            FxU32 ysize = maxy - miny + 1;
            ++maxx;
            ++maxy;
            glEnable(GL_TEXTURE_2D);
            glBindTexture( GL_TEXTURE_2D, LFB_Texture8888 );
            glPixelStorei(GL_UNPACK_ROW_LENGTH, OGLFbo.ReadTexWidth);
            glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, Glide.WindowWidth, ysize, GL_RGBA,
                GL_UNSIGNED_BYTE, LFB_Buff + ( miny * Glide.WindowWidth ) );
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

            //Note: add half texel offset to avoid bilinear bleeding
            mins = (float)(minx+0.5f);
            maxs = (float)(maxx-0.5f);
            mint = 0.5f;
            maxt = (float)(ysize-0.5f);
        }
    }

    if(!SrcBuffer.Lock)
        memset(LFB_Data, BLUE_SCREEN, LFB_Size*sizeof(FxU16));

    //LOGD(LFB, "minx=%d maxx=%d miny=%d maxy=%d\n", minx, maxx, miny, maxy);

    if(!(maxx >= minx || LFB_UseShader))
    {
        LOGW(LFB, "lfb write lock without writes.\n");
        DstBuffer.Lock = false;
        LFBLockstate.Restore();
        return FXTRUE;
    }       

    //LOGD(LFB, "uv: %f %f %f %f, rect %d %d %d %d\n", mins, maxs, mint, maxt, minx, miny, maxx, maxy);
    float vertex_alpha = lfb_alpha ? 255.0f : (float)constAlpha;
    GrVertex vtx[4] = 
    {
        {(float)minx,(float)miny,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, ooz /*ooz*/, vertex_alpha /*alpha*/, 1.0f /*oow*/, {mins,mint,1.0f, mins, mint, 1.0f}, /*GrTmuVertex tmuvtx*/},
        {(float)maxx,(float)miny,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, ooz /*ooz*/, vertex_alpha /*alpha*/, 1.0f /*oow*/, {maxs,mint,1.0f, maxs, mint, 1.0f}, /*GrTmuVertex tmuvtx*/},
        {(float)maxx,(float)maxy,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, ooz /*ooz*/, vertex_alpha /*alpha*/, 1.0f /*oow*/, {maxs,maxt,1.0f, maxs, maxt, 1.0f}, /*GrTmuVertex tmuvtx*/},
        {(float)minx,(float)maxy,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, ooz /*ooz*/, vertex_alpha /*alpha*/, 1.0f /*oow*/, {mins,maxt,1.0f, mins, maxt, 1.0f}, /*GrTmuVertex tmuvtx*/},
    };

    //Note: although the pixel pipline includes color & alpha combine,
    //when using LFB, the color & alpha combine is NOT applied.
    //only depth test, alpha test & blend, chroma key and fog are applied.
    //and alpha/depth will not be written except there is LFB buffer with alpha and depth.
    bool pipeline = (OG_LFB_PIXELPIPELINE && DstBuffer.PixelPipeline);
    if(pipeline)
    {
        LFBLockstate.Restore(LfbLockState::STATES);

        //stencil only available in 32 bit color depth.
        if(!LFB_UseShader)
        {
#if PIXELPIPELINE_STENCIL
            LOGD(LFB, "lfb stencil disable shader.\n");
            OGLShaders_Disable();
            grClipWindow(0, 0, Glide.WindowWidth, Glide.WindowHeight);
            UpdateProjectionViewport(false, true);

            glStencilMask(0xFF);
            glClear(GL_STENCIL_BUFFER_BIT);
            glEnable(GL_STENCIL_TEST);

            //temporarily alter alpha test to write stencil
            glAlphaFunc( GL_NOTEQUAL, 0.0f );
            glEnable( GL_ALPHA_TEST );
            glDisable(GL_DEPTH_TEST);

            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE);

            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
            glDepthMask(GL_FALSE);

            glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );
            glMatrixMode(GL_TEXTURE);
            glLoadIdentity();
            glScalef(texscale_ffp_x, texscale_ffp_y, 1.0f);

            //write stencil directly
            glBegin( GL_QUADS );
                glColor4f( 1.0f, 1.0f, 1.0f, 1.0f);
                glTexCoord2f( vtx[0].tmuvtx[0].sow, vtx[0].tmuvtx[0].tow);
                glVertex2f( vtx[0].x, vtx[0].y);

                glTexCoord2f( vtx[1].tmuvtx[0].sow, vtx[1].tmuvtx[0].tow);
                glVertex2f( vtx[1].x, vtx[1].y);

                glTexCoord2f( vtx[2].tmuvtx[0].sow, vtx[2].tmuvtx[0].tow);
                glVertex2f( vtx[2].x, vtx[2].y);

                glTexCoord2f( vtx[3].tmuvtx[0].sow, vtx[3].tmuvtx[0].tow);
                glVertex2f( vtx[3].x, vtx[3].y);
            glEnd( );

            //restore pipeline alpha test
            glAlphaFunc( OpenGL.AlphaTestFunction, OpenGL.AlphaReferenceValue );
            if(!OpenGL_IsAlphaTest_Enable())
                glDisable( GL_ALPHA_TEST );
            //restore pipeline color mask
            glColorMask(Glide.State.ColorMask, Glide.State.ColorMask, Glide.State.ColorMask, 0); //lfb color writes don't write alpha
            //restore pipeline depth test
            if(Glide.State.DepthBufferMode != GR_DEPTHBUFFER_DISABLE)
                glEnable(GL_DEPTH_TEST);

            glStencilFunc(GL_EQUAL, 1, 0xFF);
            glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
#endif //PIXELPIPELINE_STENCIL
        }
    }
    else
    {
        glDisable( GL_BLEND );
        glDisable(GL_SCISSOR_TEST);

        if(!LFB_UseShader && !pipeline)
        {
            glAlphaFunc( GL_NOTEQUAL, 0.0f );
            glEnable( GL_ALPHA_TEST );
        }

        glDisable( GL_DEPTH_TEST );
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    }

    OGLFbo.DrawBuffer( DstBuffer.Buffer == GR_BUFFER_FRONTBUFFER
            ? GL_FRONT : GL_BACK );
    glDepthMask(GL_FALSE); //lfb color writes don't write depth

    if(LFB_UseShader)
    {
        int tmu_count = OpenGL.ActiveTMUs;
        PGTexture* TMU0 = Textures[0];
        PGTexture* TMU1 = Textures[1];
        int lfbshader;
        OpenGL.ActiveTMUs = LFBWriteModes[LFB_CurrrentWriteMode]->TexCount;
        if(OpenGL.ActiveTMUs == 1)
        {
            Textures[0]->OverrideAspect(true, LFBWriteModes[LFB_CurrrentWriteMode]->InvWidth, LFBWriteModes[LFB_CurrrentWriteMode]->InvHeight);
            lfbshader = pipeline ? LFB_SHADER_PIPELINE1 : LFB_SHADER1;
        }
        else
        {
            Textures[0] = fake_tex[0];
            Textures[1] = fake_tex[1];
            lfbshader = pipeline ? LFB_SHADER_PIPELINE2 : LFB_SHADER2;
        }

        GLProgram* lfbwrite = LFB_Shaders[lfbshader];
        OGLShader_Apply(lfbwrite);

        //disable gamma correction for backbuffer
        if(DstBuffer.Buffer != GR_BUFFER_FRONTBUFFER)
            p_glUniform4fARB(lfbwrite->Gamma, 1, 1, 1, 1);
        if(OpenGL.ActiveTMUs == 1)
            p_glUniform4fvARB(lfbwrite->ChromaKey, 1, BlueScreenChromaKey); //TODO: custom chromakey conflict with pipeline state

        glBegin(GL_QUADS);
        for(int i = 0; i < ARRAYSIZE(vtx); ++i)
        {
            glColor3f(vtx[i].r, vtx[i].g, vtx[i].b);
            glNormal3f(vtx[i].ooz, vtx[i].a, vtx[i].oow);
            if(OpenGL.ActiveTMUs > 1)
            {
                p_glMultiTexCoord4fARB(GL_TEXTURE0_ARB, vtx[i].tmuvtx[0].sow, vtx[i].tmuvtx[0].tow, vtx[i].tmuvtx[0].oow, 0);
                p_glMultiTexCoord4fARB(GL_TEXTURE0_ARB+1, vtx[i].tmuvtx[1].sow, vtx[i].tmuvtx[1].tow, vtx[i].tmuvtx[1].oow, 0);
            }
            else
                glTexCoord3f(vtx[i].tmuvtx[0].sow, vtx[i].tmuvtx[0].tow, vtx[i].tmuvtx[0].oow);
            glVertex3f(vtx[i].x, vtx[i].y, vtx[i].z);
        }
        glEnd();

        if(DstBuffer.Buffer != GR_BUFFER_FRONTBUFFER)
            p_glUniform4fvARB(lfbwrite->Gamma, 1, OpenGL.Gamma);
        
        LFBWriteModes[LFB_CurrrentWriteMode]->WriteUnlock_End();
        OpenGL.ActiveTMUs = tmu_count;
        Textures[0] = TMU0;
        Textures[1] = TMU1;
        Textures[0]->OverrideAspect(false);
        LOGD(LFB, "lfb shader write unlock disable shader.\n");
        OGLShaders_Disable();

        //debug
        #if 0
        glFinish();
        OGLFbo.DrawBuffer(GL_FRONT);
        //glBindTexture(GL_TEXTURE_2D, OGLFbo.ReadTexture565);
        glBindTexture(GL_TEXTURE_2D, LFB_ShaderTexture565);
        OGLFBO::DrawTexture(0, 0, Glide.WindowWidth, Glide.WindowHeight, 1.0f/OGLFbo.ReadTexWidth, 1.0f/OGLFbo.ReadTexHeight, false, true, NULL);

        glFinish();

        Sleep_millisec(300);
        OGLFbo.DrawBuffer( DstBuffer.Buffer == GR_BUFFER_FRONTBUFFER
            ? GL_FRONT : GL_BACK );

        // glBindTexture(GL_TEXTURE_2D, OGLFbo.ColorTexture);
        // OGLFBO::DrawTexture(OpenGL.ViewOffsetX*Glide.WindowWidth/(float)OGLFbo.TextureWidth,
        //     OpenGL.ViewOffsetY*Glide.WindowHeight/(float)OGLFbo.TextureHeight,
        //     (OpenGL.ViewOffsetX+OpenGL.ViewWidth)*Glide.WindowWidth/(float)OGLFbo.TextureWidth,
        //     (OpenGL.ViewOffsetY+OpenGL.ViewHeight)*Glide.WindowHeight/(float)OGLFbo.TextureHeight,
        //     1.0f/Glide.WindowWidth, 1.0f/Glide.WindowHeight, false, true, NULL);
        #endif
    }
    else
    {
        LOGD(LFB, "lfb ffp write unlock disable shader.\n");
        OGLShaders_Disable();
        grClipWindow(0, 0, Glide.WindowWidth, Glide.WindowHeight);
        UpdateProjectionViewport(false, true); //update project matrix (for shader mode, it is not updated)
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glScalef(texscale_ffp_x, texscale_ffp_y, 1.0f);
        GrAlpha_t alpha = (pipeline && !lfb_alpha) ? constAlpha : 255;
        glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE ); //texture alpha=1, alpha=constAlpha*1
        //backup & set filter. LFB_Texture8888 may be linear if FXAA enabled without FBO
        GLint min_filter = GL_NEAREST,mag_filter = GL_NEAREST;
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, &min_filter);
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, &mag_filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        glBegin( GL_QUADS );
        glColor4ub( 255, 255, 255, alpha );
        glTexCoord2f( vtx[0].tmuvtx[0].sow, vtx[0].tmuvtx[0].tow);
        glVertex3f( vtx[0].x, vtx[0].y, vtx[0].ooz );

        glTexCoord2f( vtx[1].tmuvtx[0].sow, vtx[1].tmuvtx[0].tow);
        glVertex3f( vtx[1].x, vtx[1].y, vtx[1].ooz );

        glTexCoord2f( vtx[2].tmuvtx[0].sow, vtx[2].tmuvtx[0].tow);
        glVertex3f( vtx[2].x, vtx[2].y, vtx[2].ooz );

        glTexCoord2f( vtx[3].tmuvtx[0].sow, vtx[3].tmuvtx[0].tow);
        glVertex3f( vtx[3].x, vtx[3].y, vtx[3].ooz );
        glEnd( );

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min_filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag_filter);
    }

    if ( DstBuffer.Buffer == GR_BUFFER_FRONTBUFFER )
    {
        glFlush( );
    }
    DstBuffer.Lock = false;
    LFBLockstate.Restore();
    return FXTRUE;
}

//*************************************************
FX_ENTRY FxBool FX_CALL
grLfbReadRegion( GrBuffer_t src_buffer,
                 FxU32 src_x, FxU32 src_y,
                 FxU32 src_width, FxU32 src_height,
                 FxU32 dst_stride, void *dst_data )
{
    LOGE(NOTDONE|LFB, "grLfbReadRegion( %d, %d, %d, %d, %d, %d, --- )\n",
        src_buffer, src_x, src_y, src_width, src_height, dst_stride );

    // Copied from the linux sst1 driver src
    FxBool rv = FXTRUE;
    GrLfbInfo_t info;

    info.size = sizeof( info );
    if ( grLfbLock( GR_LFB_READ_ONLY,
                src_buffer,
                GR_LFBWRITEMODE_ANY,
                GR_ORIGIN_UPPER_LEFT,
                FXFALSE,
                &info ) )
    {
        FxU32 *srcData;         /* Tracking Source Pointer */
        FxU32 *dstData;         /* Tracking Destination Pointer */
        FxU32 *end;             /* Demarks End of each Scanline */
        FxU32 srcJump;          /* bytes to next scanline */
        FxU32 dstJump;          /* bytes to next scanline */
        FxU32 length;           /* bytes to copy in scanline */
        FxU32 scanline;         /* scanline number */
        int   aligned;          /* word aligned? */

        dstData = ( FxU32 * ) dst_data;
        srcData = ( FxU32 * ) ( ((char*)info.lfbPtr)+
                                (src_y*info.strideInBytes) +
                                (src_x<<1) );
        scanline = src_height;
        length   = src_width * 2;
        dstJump  = dst_stride - length;
        srcJump  = info.strideInBytes - length;
        aligned  = !((FxU)srcData&0x2);

        if ( aligned ) {
            while( scanline-- ) {
                end = (FxU32*)((char*)srcData + length - 2);

                while( srcData < end )
                    *dstData++ = *srcData++;

                if ( ((int)length) & 0x2 ) {
                    (*(FxU16*)dstData) = (*(FxU16*)srcData);
                    dstData = (FxU32*)(((FxU16*)dstData) + 1 );
                    srcData = (FxU32*)(((FxU16*)srcData) + 1 );
                }

                dstData = (FxU32*)(((char*)dstData)+dstJump);
                srcData = (FxU32*)(((char*)srcData)+srcJump);
            }
        } else {
            while( scanline-- ) {
                end = (FxU32*)((char*)srcData + length - 2);

                (*(FxU16*)dstData) = (*(FxU16*)srcData);
                dstData = (FxU32*)(((FxU16*)dstData) + 1 );
                srcData = (FxU32*)(((FxU16*)srcData) + 1 );

                while( srcData < end )
                    *dstData++ = *srcData++;

                if ( !(((int)length) & 0x2) ) {
                    (*(FxU16*)dstData) = (*(FxU16*)srcData);
                    dstData = (FxU32*)(((FxU16*)dstData) + 1 );
                    srcData = (FxU32*)(((FxU16*)srcData) + 1 );
                }

                dstData = (FxU32*)(((char*)dstData)+dstJump);
                srcData = (FxU32*)(((char*)srcData)+srcJump);
            }
        }
        grLfbUnlock( GR_LFB_READ_ONLY, src_buffer );
    } else {
        rv = FXFALSE;
    }

    return rv;
}

//*************************************************
FX_ENTRY FxBool FX_CALL
grLfbWriteRegion( GrBuffer_t dst_buffer,
                  FxU32 dst_x, FxU32 dst_y,
                  GrLfbSrcFmt_t src_format,
                  FxU32 src_width, FxU32 src_height,
#ifdef GLIDE3
                  FxBool pixelPipeline,
#endif
                  FxI32 src_stride, void *src_data )
{
    LOGD(NOTDONE|LFB, "grLfbWriteRegion( %d, %d, %d, %d, %d, %d, %d, --- )\n",
        dst_buffer, dst_x, dst_y, src_format, src_width, src_height, src_stride );

    // Copied from the linux sst1 driver src
    FxBool           rv = FXTRUE;
    GrLfbInfo_t      info;
    GrLfbWriteMode_t writeMode;

    if ( src_format == GR_LFB_SRC_FMT_RLE16 )
        writeMode = GR_LFBWRITEMODE_565;
    else
        writeMode = (GrLfbWriteMode_t)src_format;

    info.size = sizeof( info );

    if ( grLfbLock((GrLock_t)( GR_LFB_WRITE_ONLY | GR_LFB_NOIDLE),
                 dst_buffer,
                 writeMode,
                 GR_ORIGIN_UPPER_LEFT,
#ifdef GLIDE3
                pixelPipeline,
#else
                 FXFALSE,
#endif
                 &info ) )
    {
        FxU32 *srcData;         /* Tracking Source Pointer */
        FxU32 *dstData;         /* Tracking Destination Pointer */
        FxU32 *end;             /* Demarks End of each Scanline */
        FxI32 srcJump;          /* bytes to next scanline */
        FxU32 dstJump;          /* bytes to next scanline */
        FxU32 length;           /* bytes to copy in scanline */
        FxU32 scanline;         /* scanline number */
        int   aligned;          /* word aligned? */

        srcData = ( FxU32 * ) src_data;
        dstData = ( FxU32 * ) ( ((char*)info.lfbPtr)+
                                (dst_y*info.strideInBytes) );
        scanline = src_height;

        switch( src_format ) {
            /* 16-bit aligned */
            case GR_LFB_SRC_FMT_565:
            case GR_LFB_SRC_FMT_555:
            case GR_LFB_SRC_FMT_1555:
            case GR_LFB_SRC_FMT_ZA16:
                dstData = (FxU32*)(((FxU16*)dstData) + dst_x);
                length  = src_width * 2;
                aligned = !((FxU)dstData&0x2);
                srcJump = src_stride - length;
                dstJump = info.strideInBytes - length;
                if ( aligned )
                {
                    while( scanline-- )
                    {
                        end = (FxU32*)((char*)srcData + length - 2);
                        while( srcData < end )
                        {
                            // TODO: swap on bigendian?
                            *dstData = *srcData;
                            dstData++;
                            srcData++;
                        }

                        if ( ((int)length) & 0x2 )
                        {
                            (*(FxU16*)&(dstData[0])) = (*(FxU16*)&(srcData[0]));

                            dstData = (FxU32*)(((FxU16*)dstData) + 1 );
                            srcData = (FxU32*)(((FxU16*)srcData) + 1 );
                        }

                        dstData = (FxU32*)(((char*)dstData)+dstJump);
                        srcData = (FxU32*)(((char*)srcData)+srcJump);
                    }
                }
                else
                {
                    while( scanline-- ) {
                        end = (FxU32*)((char*)srcData + length - 2);

                        // TODO: swap on bigendian?
                        (*(FxU16*)&(dstData[0])) = (*(FxU16*)&(srcData[0]));
                        dstData = (FxU32*)(((FxU16*)dstData) + 1 );
                        srcData = (FxU32*)(((FxU16*)srcData) + 1 );

                        while( srcData < end ) {
                            // TODO: swap on bigendian?
                            *dstData = *srcData;
                            dstData++;
                            srcData++;
                        }

                        if ( !(length & 0x2) )
                        {
                            // TODO: swap on bigendian?
                            (*(FxU16*)&(dstData[0])) = (*(FxU16*)&(srcData[0]));
                            dstData = (FxU32*)(((FxU16*)dstData) + 1 );
                            srcData = (FxU32*)(((FxU16*)srcData) + 1 );
                        }

                        dstData = (FxU32*)(((char*)dstData)+dstJump);
                        srcData = (FxU32*)(((char*)srcData)+srcJump);
                    }
                }
                break;
                /* 32-bit aligned */
                case GR_LFB_SRC_FMT_888:
                case GR_LFB_SRC_FMT_8888:
                case GR_LFB_SRC_FMT_565_DEPTH:
                case GR_LFB_SRC_FMT_555_DEPTH:
                case GR_LFB_SRC_FMT_1555_DEPTH:
                    dstData = ((FxU32*)dstData) + dst_x;
                    length  = src_width * 4;
                    srcJump = src_stride - length;
                    dstJump = info.strideInBytes - length;

                    while( scanline-- ) {
                        end = (FxU32*)((char*)srcData + length);
                        while( srcData < end ) {
                            // TODO: swap on bigendian?
                            *dstData = *srcData;
                            dstData++;
                            srcData++;
                        }
                        dstData = (FxU32*)(((char*)dstData)+dstJump);
                        srcData = (FxU32*)(((char*)srcData)+srcJump);
                    }
                break;
                case GR_LFB_SRC_FMT_RLE16:
	            // TODO: needs to be implemented
	            rv = FXFALSE;
	        break;
                default:
	            rv = FXFALSE;
	            break;
            }
            grLfbUnlock( GR_LFB_WRITE_ONLY, dst_buffer );
        } else {
            rv = FXFALSE;
        }

    return rv;
}

FX_ENTRY void FX_CALL 
grLfbConstantAlpha( GrAlpha_t alpha )
{
    LOGD(CRITICAL|LFB, "grLfbConstantAlpha( %lu )\n", alpha );
    constAlpha = alpha;
}

FX_ENTRY void FX_CALL 
grLfbConstantDepth( FxU16 depth )
{
    LOGD(CRITICAL|LFB, "grLfbConstantDepth( %u )\n", depth );
    constDepth = depth;
}

FX_ENTRY void FX_CALL 
grLfbWriteColorSwizzle( FxBool swizzleBytes, FxBool swapWords )
{
    LOGD(CRITICAL|LFB,"grLfbWriteColorSwizzle( %d, %d )\n",
        swizzleBytes, swapWords );
}

FX_ENTRY void FX_CALL
grLfbWriteColorFormat( GrColorFormat_t colorFormat )
{
    LOGD(CRITICAL|LFB, "grLfbWriteColorFormat( %u )\n", colorFormat );
}

