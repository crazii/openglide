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
#include "platform/error.h"

//changed for fast memset. the highbye and lowbyte MUST be equal
//which works for memset and FxU16 compare.
#define BLUE_SCREEN             (0x9F9FU)

#define PIXELPIPELINE_STENCIL   1

#define LFB_MAX_TEX             2

//TODO: check 565_REV
#define LFB_565_TO_GLRGBA(c, a) (a)                     |   /*A*/ \
                                ( (c) & 0x001F ) << 19  |   /*B*/ \
                                ( (c) & 0x07E0 ) << 5   |   /*G*/ \
                                ( (c) >> 8 )                /*R*/

struct BufferStruct
{
    bool                    Lock;
    GrLock_t                Type;
    GrLfbWriteMode_t        WriteMode;
    GrBuffer_t              Buffer;
    FxBool                  PixelPipeline;
    FxU16                   *Address;
};

class FakePGTexture : public PGTexture
{
public:
    FakePGTexture(int tmu, TexDB* db) :PGTexture(tmu,db) {m_valid = false;}
    void Init(float w, float h) {m_wAspect = 1.0f/w; m_hAspect = 1.0f/h;}
};

enum LFBFormat
{
    LFBF_565,
    LFBF_8888,
    LFBF_5551,

    LFBF_COUNT,
    LFBF_UNDEFINED,
};

GLenum LFB_GLFMT_InternalFmt[] =
{
    GL_RGB,
    GL_RGB,
    GL_RGBA, //GL_RGB5
};

GLenum LFB_GLFMT[] =
{
    GL_RGB,
    GL_RGBA,
    GL_RGBA,
};

GLenum LFB_GLFMT_Type[] =
{
    GL_UNSIGNED_SHORT_5_6_5,
    GL_UNSIGNED_BYTE,
    GL_UNSIGNED_SHORT_5_5_5_1_EXT,
};

static int LFBFormatMap[] = 
{
    LFBF_565, //GR_LFBWRITEMODE_565
    LFBF_UNDEFINED, //LFBF_5551, //GR_LFBWRITEMODE_555 - not implemented
    LFBF_UNDEFINED, //LFBF_5551, //GR_LFBWRITEMODE_1555 - not implemented
    LFBF_UNDEFINED, //GR_LFBWRITEMODE_RESERVED1
    LFBF_UNDEFINED, //GR_LFBWRITEMODE_888
    LFBF_8888, //GR_LFBWRITEMODE_8888
    LFBF_UNDEFINED, //GR_LFBWRITEMODE_RESERVED2
    LFBF_UNDEFINED, //GR_LFBWRITEMODE_RESERVED3
    LFBF_UNDEFINED, //GR_LFBWRITEMODE_RESERVED4
    LFBF_UNDEFINED, //GR_LFBWRITEMODE_RESERVED5
    LFBF_UNDEFINED, //GR_LFBWRITEMODE_RESERVED6
    LFBF_UNDEFINED, //GR_LFBWRITEMODE_RESERVED7
    LFBF_UNDEFINED, //GR_LFBWRITEMODE_565_DEPTH
    LFBF_UNDEFINED, //GR_LFBWRITEMODE_555_DEPTH
    LFBF_UNDEFINED, //GR_LFBWRITEMODE_1555_DEPTH
};

GLint LFB_RGBASwizzle[4][4] =
{
    {GL_BLUE, GL_GREEN, GL_RED, GL_ALPHA}, //GR_COLORFORMAT_ARGB
    {GL_RED, GL_GREEN, GL_BLUE, GL_ALPHA}, //GR_COLORFORMAT_ABGR
    {GL_ALPHA, GL_BLUE, GL_GREEN, GL_RED}, //GR_COLORFORMAT_RGBA
    {GL_GREEN, GL_BLUE, GL_ALPHA, GL_RED}, //GR_COLORFORMAT_BGRA
};

static FxU32                   GlideWindowTotalPixels;
static FxU32                   OpenGLWindowTotalPixels;
static BufferStruct            SrcBuffer;
static BufferStruct            DstBuffer;
static GLuint                  LFBTexture;
static GLuint                  LFBTextureWidth;
static GLuint                  LFBTextureHeight;
static GLuint                  LFBDepthTexture;
static FxU32                   *tmpBuf;

//frame buffers
static FxU16*                  LFB_Data;
static FxU16*                  LFB_Backup;
static FxU32                   LFB_Size;
static FxU32                   LFB_Stride; //stride in FxU16, not in bytes

static FxU16 constDepth = 0;
static GrAlpha_t constAlpha = 0xFF;
static FakePGTexture* fake_tex[2];
static FakePGTexture* fake_drawtex;

FxU32 ReadTexWidth;
FxU32 ReadTexHeight;
GLuint LFB_ReadTexture565;
GLuint LFB_ReadTextureDepth;
GrLfbWriteMode_t LFB_CurrrentWriteMode;
GLenum LFB_TextureFilter = GL_NEAREST;
GLenum LFB_TextureType565;

GLuint LFB_ShaderTexture565;
GLProgram* LFB_ShaderWrite;
GLProgram* LFB_ShaderWritePipeline;
GLProgram* LFB_ShaderPostProcessing;
bool LFB_UseShader;

struct LfbLockState
{
    GLint viewports[4];
    GLint clipwindow[4];
    GLboolean texenable[LFB_MAX_TEX];
    GLuint texbinding[LFB_MAX_TEX];
    GLint texenv;
    GLboolean scissor;
    GLboolean depthtest;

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
            if(GLExt.MultiTexCount > 1)
            {
                for(int i = 1; i <  LFB_MAX_TEX; ++i)
                {
                    p_glActiveTextureARB(GL_TEXTURE0_ARB+i);
                    glGetBooleanv(GL_TEXTURE_2D, &texenable[i]);
                    glGetIntegerv(GL_TEXTURE_BINDING_2D, (GLint*)&texbinding[i]);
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
            if(type == ALL)
            {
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
                grColorMask(Glide.State.ColorMask, Glide.State.AlphaMask);
                glDepthMask(OpenGL.DepthBufferWritting);
                glDrawBuffer(OpenGL.RenderBuffer);
            }

            if(type&TEXTURES)
            {
                glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, texenv);
                glBindTexture(GL_TEXTURE_2D, texbinding[0]);
                if(texenable[0])
                    glEnable(GL_TEXTURE_2D);
                else
                    glDisable(GL_TEXTURE_2D);

                if(GLExt.MultiTexCount > 1)
                {
                    for(int i = 1; i <  LFB_MAX_TEX; ++i)
                    {
                        p_glActiveTextureARB(GL_TEXTURE0_ARB+i);
                        glBindTexture(GL_TEXTURE_2D, texbinding[i]);
                        if(texenable[i])
                            glEnable(GL_TEXTURE_2D);
                        else
                            glDisable(GL_TEXTURE_2D);
                    }
                    p_glActiveTextureARB(GL_TEXTURE0_ARB);
                }
            }

            if(type == ALL)
                lockcount = 0;
        }
    }

}LFBLockstate;


static inline FxU32 int_log2 (FxU32 val) {
    return BSR(val-1);
}

static void LFB_DrawTexture(float s, float t, float w, float h, bool flip, GLProgram* program)
{
    glEnable(GL_TEXTURE_2D);
    glDisable( GL_BLEND );
    glDisable(GL_SCISSOR_TEST);
    glDisable( GL_ALPHA_TEST );
    glDisable( GL_DEPTH_TEST );
    glDepthMask( GL_FALSE );
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);

    float mins = 0.5f, maxs = (s-0.5f);
    float mint = 0.5f, maxt = (t-0.5f);

    if(program)
    {
        //set full screen viewport (shader SU_VIEWPORT)
        LOGD(LFB, "lfb draw texture using shader.\n");
        grClipWindow(0, 0, Glide.WindowWidth, Glide.WindowHeight); //GL view size

        int tmu_count = OpenGL.ActiveTMUs;
        OpenGL.ActiveTMUs = 1;
        PGTexture* TMU0 = Textures[0];
        fake_drawtex->Init(w, h);
        Textures[0] = fake_drawtex;
        OpenGL.ActiveTMUs = tmu_count;

        OGLShader_ApplyLFB(program);

        float minx = 0.0f, miny = flip ? (float)Glide.WindowHeight : 0.0f, maxx = Glide.WindowWidth, maxy = flip ? 0 : (float)Glide.WindowHeight;

        GrVertex vtx[4] = 
        {
            {(float)minx,(float)miny,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, 0.0f /*ooz*/, 255.0f /*alpha*/, 1.0f /*oow*/, {mins,mint,1.0f, mins, mint, 1.0f}, /*GrTmuVertex tmuvtx*/},
            {(float)maxx,(float)miny,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, 0.0f /*ooz*/, 255.0f /*alpha*/, 1.0f /*oow*/, {maxs,mint,1.0f, maxs, mint, 1.0f}, /*GrTmuVertex tmuvtx*/},
            {(float)maxx,(float)maxy,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, 0.0f /*ooz*/, 255.0f /*alpha*/, 1.0f /*oow*/, {maxs,maxt,1.0f, maxs, maxt, 1.0f}, /*GrTmuVertex tmuvtx*/},
            {(float)minx,(float)maxy,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, 0.0f /*ooz*/, 255.0f /*alpha*/, 1.0f /*oow*/, {mins,maxt,1.0f, mins, maxt, 1.0f}, /*GrTmuVertex tmuvtx*/},
        };

        glBegin(GL_TRIANGLE_FAN);
        for(int i = 0; i < ARRAYSIZE(vtx); ++i)
        {
            glColor3f(vtx[i].r, vtx[i].g, vtx[i].b);
            glNormal3f(vtx[i].ooz, vtx[i].a, vtx[i].oow);
            glTexCoord3f(vtx[i].tmuvtx[0].sow, vtx[i].tmuvtx[0].tow, vtx[i].tmuvtx[0].oow);
            glVertex3f(vtx[i].x, vtx[i].y, vtx[i].z);
        }
        glEnd();

        Textures[0] = TMU0;
        LOGD(LFB, "lfb draw texture shader disable shader.\n");
        OGLShaders_Disable();
    }
    else
    {
        LOGD(LFB, "lfb draw texture ffp disable shader.\n");
        OGLShaders_Disable();
        //setup projection and viewport
        //LOGD(LFB, "glViewport: %d %d %d %d\n", 0, 0, Glide.WindowWidth, Glide.WindowHeight);
        glViewport(0, 0, Glide.WindowWidth, Glide.WindowHeight); //Glide window size
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, 1, flip ? 1 : 0, flip ? 0 : 1, -1, 1);

        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glScalef(1.0f/w, 1.0f/h, 1.0f);
        glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );

        float minx = 0, miny = 0, maxx = 1.0f, maxy = 1.0f; 

        glBegin( GL_QUADS );
            glColor3f( 1.0f, 1.0f, 1.0f );
            //Note: add half texel offset to avoid bilinear bleeding
            glTexCoord2f( mins, mint );
            glVertex2f( minx, miny );

            glTexCoord2f(maxs, mint );
            glVertex2f( maxx, miny );

            glTexCoord2f( maxs, maxt );
            glVertex2f( maxx, maxy );

            glTexCoord2f( mint, maxt );
            glVertex2f( minx, maxy );
        glEnd( );
        LFBLockstate.Restore(LfbLockState::VIEWPORT);
    }
}

#if 1
static FxBool LFB_LockImpl(GrBuffer_t buffer, GrOriginLocation_t ori, GLuint gltex, GLenum format, GLenum type, void* dest)
{
    bool isDepth = (buffer == GR_BUFFER_DEPTHBUFFER);
    bool depthbuferring = (Glide.State.DepthBufferMode != GR_DEPTHBUFFER_DISABLE);
    if(isDepth && !depthbuferring)
        return FXFALSE;

    //usesless code, not supported, kept for future use.
    #if 0
    bool isAlpha = (buffer == GR_BUFFER_ALPHABUFFER);
    bool alphabuffering = (Glide.State.AlphaMask != 0) || 
        (Glide.State.AlphaBlendRgbSf == GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendRgbSf == GR_BLEND_ONE_MINUS_DST_ALPHA) ||
        (Glide.State.AlphaBlendRgbDf == GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendRgbDf == GR_BLEND_ONE_MINUS_DST_ALPHA) ||
        (Glide.State.AlphaBlendAlphaSf== GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendAlphaSf == GR_BLEND_ONE_MINUS_DST_ALPHA) ||
        (Glide.State.AlphaBlendAlphaDf == GR_BLEND_DST_ALPHA || Glide.State.AlphaBlendAlphaDf == GR_BLEND_ONE_MINUS_DST_ALPHA);
    if(isAlpha && (!alphabuffering || Glide.ColorBits == 16))
        return FALSE;
    #endif
    
    bool FmtMatch = isDepth || (Glide.ColorBits == 16 && format == GL_RGB && type == GL_UNSIGNED_SHORT_5_6_5) ||
                (Glide.ColorBits == 32 && format == GL_RGBA && type == GL_UNSIGNED_BYTE);
    bool DimMatch = (OpenGL.ViewOffsetX == 0 && OpenGL.ViewOffsetY == 0 && OpenGL.ViewWidth == Glide.WindowWidth && OpenGL.ViewHeight == Glide.WindowHeight);
    bool flip = (ori == GR_ORIGIN_UPPER_LEFT); //custom ortho needs right flip 

    if(!FmtMatch || !DimMatch || flip || GLExt.ShaderSupported)
    {
        //scale and fmt convert the GL frame buffer to texture.
        //this is slow compared to using FBO, but should be still faster than CPU.
        //lock depth for read UNTESTED.

        //copy
        glReadBuffer( buffer == GR_BUFFER_FRONTBUFFER
                    ? GL_FRONT : GL_BACK );
        glBindTexture(GL_TEXTURE_2D, isDepth ? LFBDepthTexture : LFBTexture);
        //glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, LFB_TextureFilter );
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight);
        //LOGD(LFB, "vx=%d vy=%d vw=%d vh=%d\n", OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight);

        //scale
        glDrawBuffer(GL_AUX0);
        LFB_DrawTexture(OpenGL.ViewWidth, OpenGL.ViewHeight, LFBTextureWidth, LFBTextureHeight, flip, NULL);
        //glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

        //copy
        glBindTexture(GL_TEXTURE_2D, isDepth ? LFB_ReadTextureDepth : gltex);
        glReadBuffer(GL_AUX0);
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight);

        //download to system memory
        if(isDepth)
            glGetTexImage(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, dest);
        else
            glGetTexImage(GL_TEXTURE_2D, 0, format, type, dest);
    }
    else
    {
        glReadBuffer( buffer == GR_BUFFER_FRONTBUFFER
                    ? GL_FRONT : GL_BACK );
        if(isDepth)
            glReadPixels( 0, 0,
                    Glide.WindowWidth, Glide.WindowHeight,
                    GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT,
                    dest);
        else
            glReadPixels( 0, 0,
                    Glide.WindowWidth, Glide.WindowHeight,
                    format, type,
                    dest);
    }
    return FXTRUE;
}
#else
//this is the original code of openglide
static FxBool LFB_LockImpl(GrBuffer_t buffer, GrOriginLocation_t ori, GLuint gltex, GLenum format, GLenum type, void* dest)
{
    FxU32 j;

    glReadBuffer( buffer == GR_BUFFER_FRONTBUFFER
                    ? GL_FRONT : GL_BACK );

    // BGRA has been tested to be the fastest way to read pixels
    // Reading pixels in one of the 565 modes is way slower than reading BGRA and converting to 565 later
    // This may change with new drivers/graphics hardware...
    // if anyone can show a faster way to read pixels, suggestions welcome :-)
    if(Glide.ColorBits == 32)
    {
        glReadPixels( OpenGL.ViewOffsetX, OpenGL.ViewOffsetY,
                    OpenGL.ViewWidth, OpenGL.ViewHeight,
                    GL_BGRA, GL_UNSIGNED_BYTE, //logical order is ARGB on little endian platforms, wich matech the Convert8888to565 input
                    (void *)tmpBuf );
    }
    else
    {
        glReadPixels( OpenGL.ViewOffsetX, OpenGL.ViewOffsetY,
                    OpenGL.ViewWidth, OpenGL.ViewHeight,
                    GL_RGB, GL_UNSIGNED_SHORT_5_6_5,
                    (void *)tmpBuf );
    }

    if ( ori == GR_ORIGIN_UPPER_LEFT )
    {
        // When the OpenGL resolution differs from the Glide resolution,
        // the content of the read buffer must be scaled
        if ( OpenGLWindowTotalPixels != GlideWindowTotalPixels ) {
            const FxU32* src;
            const FxU16* src16;
            FxU16* dst = (FxU16*)dest;
            const FxU32 xratio = (OpenGL.ViewHeight << 16) / (Glide.WindowWidth);
            const FxU32 yratio = (OpenGL.ViewHeight << 16) / (Glide.WindowHeight);
            FxU32 u, v = 0, x, y;
            for ( y = 0; y < Glide.WindowHeight; y++ )
            {
                src = tmpBuf + (OpenGL.ViewHeight -1 - (v >> 16)) * OpenGL.ViewWidth;
                src16 = (FxU16*)tmpBuf + (OpenGL.ViewHeight -1 - (v >> 16)) * OpenGL.ViewWidth;
                u = 0;

                for ( x = 0; x < Glide.WindowWidth; x++ )
                {
                    // Resize and convert from 888 to 565
                    if(Glide.ColorBits == 32 )
                    {
                        FxU32 pixel = src[u >> 16];
                        *dst++ = ( FxU16 ) (
                            ( pixel & 0x00F80000 ) >> 8 |
                            ( pixel & 0x0000FC00 ) >> 5 |
                            ( pixel & 0x000000F8 ) >> 3 );
                    }
                    else
                        *dst++ = src16[u>>16];
                    u += xratio;
                }
                v += yratio;
            }
        } else {
            if(Glide.ColorBits == 32)
            {
                for ( j = 0; j < Glide.WindowHeight; j++ )
                {
                    Convert8888to565( tmpBuf + ( ( ( Glide.WindowHeight ) - 1 - j ) * Glide.WindowWidth ),
                        (FxU16*)dest + ( j * Glide.WindowWidth ),
                        Glide.WindowWidth );
                }
            }
            else
            {
                for ( j = 0; j < Glide.WindowHeight; j++ )
                {
                    memcpy((FxU16*)dest + ( j * Glide.WindowWidth ), 
                        tmpBuf + ( ( ( Glide.WindowHeight ) - 1 - j ) * Glide.WindowWidth ),
                        Glide.WindowWidth );
                }
            }
        }
    }
    else
    {
        if ( OpenGLWindowTotalPixels != GlideWindowTotalPixels ) {
            // Copy and scale
            const FxU32* src;
            const FxU16* src16;
            FxU16* dst = (FxU16*)dest;
            const FxU32 xratio = (OpenGL.ViewWidth << 16) / Glide.WindowWidth;
            const FxU32 yratio = (OpenGL.ViewWidth << 16) / Glide.WindowHeight;
            FxU32 u, v = 0, x, y;
            for ( y = 0; y < Glide.WindowHeight; y++ )
            {
                src = tmpBuf + (v >> 16) * OpenGL.ViewWidth;
                src16 = (FxU16*)tmpBuf + (v >> 16) * OpenGL.ViewWidth;
                u = 0;
                for( x = 0; x < Glide.WindowWidth; x++ )
                {
                    // Resize and convert from 888 to 565
                    if(Glide.ColorBits == 32 )
                    {
                    FxU32 pixel = src[u >> 16];
                    *dst++ = ( FxU16 ) (
                        ( pixel & 0x00F80000 ) >> 8 |
                        ( pixel & 0x0000FC00 ) >> 5 |
                        ( pixel & 0x000000F8 ) >> 3 );
                    }
                    else
                        *dst++ = src16[u>>16];
                    u += xratio;
                }
                v += yratio;
            }
        } else {
            if(Glide.ColorBits == 32)
                Convert8888to565( tmpBuf, (FxU16*)dest, GlideWindowTotalPixels );
            else
                memcpy(dest, tmpBuf, GlideWindowTotalPixels);
        }
    }
    return FXTRUE;
}
#endif

void LFB_Open()
{
    LFB_Close();

    OpenGLWindowTotalPixels = (FxU32)( OpenGL.ViewWidth * OpenGL.ViewHeight );
    GlideWindowTotalPixels = Glide.WindowWidth * Glide.WindowHeight;

    LFBTextureWidth = OpenGL.ViewWidth;
    LFBTextureHeight = OpenGL.ViewHeight;

    ReadTexWidth = Glide.WindowWidth;
    ReadTexHeight = Glide.WindowHeight;
    //handling NPOT
    if(!GLExt._GL_ARB_texture_non_power_of_two)
    {
        LFBTextureWidth = 2 << int_log2(LFBTextureWidth);
        LFBTextureHeight = 2 << int_log2(LFBTextureHeight);
        ReadTexWidth = 2 << int_log2(ReadTexWidth);
        ReadTexHeight = 2 << int_log2(ReadTexHeight);
    }

    LFB_Size = ReadTexWidth*ReadTexHeight;
    LFB_Stride = ReadTexWidth;

    tmpBuf = new FxU32[ OpenGLWindowTotalPixels ];
    LFB_Data = new FxU16[ LFB_Size ];
    LFB_Backup = new FxU16[ LFB_Size ];

    assert(LFB_Size <= OpenGLWindowTotalPixels);
    //LOGD(INIT|LFB|DEFAULT, "lfb src=%x dest=%x\n", LFB_Data, LFB_Backup);
    memset(LFB_Data, BLUE_SCREEN, LFB_Size*sizeof(FxU16));
    memset(LFB_Backup, BLUE_SCREEN, LFB_Size*sizeof(FxU16));

    // Just checking
    if ( ( !LFB_Data ) || ( !LFB_Backup ) || ( !tmpBuf ) )
    {
        LOGE(INIT, "Could NOT allocate sufficient memory for Buffers... Sorry\n" );
        exit( -1 );
    }

    LFB_TextureFilter = ((OpenGLWindowTotalPixels == GlideWindowTotalPixels) ? GL_NEAREST : GL_LINEAR);

    glGenTextures( 1, &LFBTexture );
    glBindTexture( GL_TEXTURE_2D, LFBTexture );

    //bilinear will cause lines missing because of interpolation.
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT );

    LOGD(INIT|LFB, "lfb texsize: %d %d\n", LFBTextureWidth, LFBTextureHeight);

    // GLenum type32[] = 
    // {
    //     GL_BGRA_EXT, //GR_COLORFORMAT_ARGB
    //     GL_RGBA, //GR_COLORFORMAT_ABGR
    //     GL_ABGR_EXT, //GR_COLORFORMAT_RGBA
    //     GL_ABGR_EXT, //GR_COLORFORMAT_BGRA, need swizzle: ARGB
    // }; //NOT USED, always use swizzle
    glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, LFBTextureWidth, LFBTextureHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
    if(!GLExt._GL_ARB_texture_swizzle)
        LOGE(INIT, "GL_ARB_texture_swizzle not supported, LFB functions may not work properly.\n");

    glGenTextures(1, &LFBDepthTexture);
    glBindTexture( GL_TEXTURE_2D, LFBDepthTexture );
    glTexImage2D( GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, LFBTextureWidth, LFBTextureHeight, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, NULL );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

    LFB_CurrrentWriteMode = GR_LFBWRITEMODE_565;
    LFB_TextureType565 = (Glide.State.ColorFormat == GR_COLORFORMAT_ARGB || Glide.State.ColorFormat == GR_COLORFORMAT_RGBA) ? GL_UNSIGNED_SHORT_5_6_5 : GL_UNSIGNED_SHORT_5_6_5_REV;
    glGenTextures(1, &LFB_ReadTexture565);
    glBindTexture( GL_TEXTURE_2D, LFB_ReadTexture565 );
    glTexImage2D( GL_TEXTURE_2D, 0, GL_RGB, ReadTexWidth, ReadTexHeight, 0, GL_RGB, LFB_TextureType565, LFB_Backup );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

    if(GLExt.ShaderSupported)
    {
        OGLShader_GenLFBProgram(LFB_ShaderWrite, LFB_ShaderWritePipeline, LFB_ShaderPostProcessing, LFB_MAX_TEX);
        LFB_UseShader = (LFB_ShaderWrite != NULL && LFB_ShaderWritePipeline != NULL && LFB_ShaderPostProcessing != NULL);

        if(LFB_UseShader)
        {
            glGenTextures(1, &LFB_ShaderTexture565);
            glBindTexture( GL_TEXTURE_2D, LFB_ShaderTexture565 );
            glTexImage2D( GL_TEXTURE_2D, 0, GL_RGB, ReadTexWidth, ReadTexHeight, 0, GL_RGB, LFB_TextureType565, NULL );
            glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
            glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
        }
    }

    glGenTextures(1, &LFB_ReadTextureDepth);
    glBindTexture( GL_TEXTURE_2D, LFB_ReadTextureDepth );
    glTexImage2D( GL_TEXTURE_2D, 0, GL_RED, ReadTexWidth, ReadTexHeight, 0, GL_RED, GL_UNSIGNED_SHORT, NULL );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

    glBindTexture( GL_TEXTURE_2D, 0 );

    fake_tex[0] = new FakePGTexture(0, TexDB_Instance);
    fake_tex[0]->Init(ReadTexWidth, ReadTexHeight);
    fake_tex[1] = new FakePGTexture(1, TexDB_Instance);
    fake_tex[1]->Init(ReadTexWidth, ReadTexHeight);
    fake_drawtex = new FakePGTexture(0, TexDB_Instance);
    LOGD(INIT, "LFB init done.\n");
}

void LFB_Close()
{
    glDeleteTextures(1, &LFBTexture);
    glDeleteTextures(1, &LFBDepthTexture);
    glDeleteTextures(1, &LFB_ReadTexture565);
    glDeleteTextures(1, &LFB_ReadTextureDepth);
    if(LFB_UseShader)
        glDeleteTextures(1, &LFB_ShaderTexture565);

    delete[] LFB_Data;
    delete[] LFB_Backup;
    LFB_Backup = LFB_Data = NULL;
    delete[] tmpBuf;
    tmpBuf = NULL;
    delete fake_tex[0];
    fake_tex[0] = NULL;
    delete fake_tex[1];
    fake_tex[1] = NULL;
    delete fake_drawtex;
    fake_drawtex = NULL;
    LOGD(INIT, "LFB close done.\n");
}

void LFB_PostProcess(GLenum buffer)
{
    if(!LFB_UseShader)
        return;
    LOGD(LFB, "lfb gamma %x %f %f %f\n", buffer, OpenGL.Gamma[0], OpenGL.Gamma[1], OpenGL.Gamma[2]);
    if(!OpenGL.GammaCorretion)
       return;
    if(!OG_SHADER_GAMMA_CORRECTION)
        return;

    LFBLockstate.Save();

    bool flip = (Glide.State.OriginInformation == GR_ORIGIN_UPPER_LEFT);
    glReadBuffer(buffer);
    glBindTexture(GL_TEXTURE_2D, LFBTexture);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight); //TODO: need FBO to optimize this
    LOGD(LFB, "lfb gamma correction error=%x %d %d %d %d %d %d %d %x\n", glGetError(), OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, 
        OpenGL.ViewWidth, OpenGL.ViewHeight, LFBTextureWidth, LFBTextureHeight, flip, LFB_ShaderPostProcessing);
    //glBindTexture(GL_TEXTURE_2D, LFB_ReadTexture565); //debug test
    LFB_DrawTexture(OpenGL.ViewWidth, OpenGL.ViewHeight, LFBTextureWidth, LFBTextureHeight, flip, LFB_ShaderPostProcessing);

    if((!DstBuffer.Lock && !SrcBuffer.Lock))
        LFBLockstate.Restore();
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

    LOGD(CRITICAL|LFB, "grLfbLock( %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline ); 

    RenderDrawPrimitives( );

    // #ifdef WIN32
    // LOGD(LFB, "tid: %x\n", GetCurrentThreadId());
    // #endif
    //LFB_Open(); //multiple context workarounds. TODO: better ways, i.e. context resources. - now use shared contexts

    if(dwWriteMode && (dwWriteMode != GR_LFBWRITEMODE_ANY && dwWriteMode != GR_LFBWRITEMODE_565)) LOGW(LFB, "lfb wmode: %x\n", dwWriteMode);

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

    if(dwWriteMode == GR_LFBWRITEMODE_ANY)
    {
        if(dwBuffer == GR_BUFFER_FRONTBUFFER || dwBuffer == GR_BUFFER_BACKBUFFER)
            dwWriteMode = GR_LFBWRITEMODE_565;
        else if(dwBuffer == GR_BUFFER_DEPTHBUFFER || dwBuffer == GR_BUFFER_ALPHABUFFER)
            dwWriteMode = GR_LFBWRITEMODE_ZA16;
    }

    if ( (dwType & 1) && dwBuffer == GR_BUFFER_DEPTHBUFFER )
        return FXFALSE; //texture to depth needs special shader

    if((dwBuffer == GR_BUFFER_FRONTBUFFER || dwBuffer == GR_BUFFER_BACKBUFFER) && dwWriteMode != LFB_CurrrentWriteMode)
    {
        if(LFBFormatMap[dwWriteMode] == LFBF_UNDEFINED)
        {
            LOGW(LFB|DEFAULT, "lfb lock unsupported %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
            lfbInfo->lfbPtr = tmpBuf; //just for safety
            return FXFALSE; //not supported
        }
        LFB_CurrrentWriteMode = dwWriteMode;
    }

    if(dwOrigin == GR_ORIGIN_ANY)
        dwOrigin = Glide.State.OriginInformation;

    if ( dwType & 1 )
    {
        LFBLockstate.Save();

        DstBuffer.Lock            = true;
        DstBuffer.Type            = dwType;
        DstBuffer.Buffer          = dwBuffer;
        DstBuffer.WriteMode       = dwWriteMode;
        DstBuffer.PixelPipeline   = bPixelPipeline;

        if(dwWriteMode == GR_LFBWRITEMODE_565)
        {
            if(SrcBuffer.Lock && !LFB_UseShader)
                memcpy(LFB_Backup, LFB_Data, LFB_Stride*sizeof(FxU16)*Glide.WindowHeight);
            lfbInfo->lfbPtr = DstBuffer.Address = LFB_Data;
        }
        else
        {
            //GL_RGBA (byte order) is glide ABGR (logical order) on little endian platform.
            //convert GR_COLORFORMAT_ABGR to LFB format (glide state).
            //Note: although the fmt of the texture object is GL_RGBA, it will be swizzled on use.
            FxU32 c = ConvertColor(LFB_565_TO_GLRGBA(BLUE_SCREEN, 0), GR_COLORFORMAT_ABGR);
            for(FxU32 i = 0; i < Glide.WindowHeight; ++i)
            {
                for(FxU32 j = 0; j < Glide.WindowWidth; ++j)
                    tmpBuf[i*LFB_Stride+j] = c;
            } 
            lfbInfo->lfbPtr = tmpBuf;
            lfbInfo->writeMode = dwWriteMode;
            lfbInfo->strideInBytes = LFB_Stride*sizeof(FxU32);
            return FXTRUE;
        }
    }
    else
    {
        LFBLockstate.Save();

        //Note: for read buffer, the format always are RGB565 (or BGR565, depend on the choosed colorformat on init)
        if(!DstBuffer.Lock)
        {
            if(!LFB_LockImpl(dwBuffer, dwOrigin, LFB_ReadTexture565, GL_RGB, LFB_TextureType565, LFB_Data))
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
                if(!LFB_LockImpl(dwBuffer, dwOrigin, LFB_ReadTexture565, GL_RGB, LFB_TextureType565, tmpBuf))
                {
                    LOGE(LFB, "lfb lock failed %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
                    LFBLockstate.Restore();
                    return FXFALSE;
                }
                FxU16* tmp = (FxU16*)tmpBuf;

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
                if(!LFB_LockImpl(dwBuffer, dwOrigin, LFB_ReadTexture565, GL_RGB, LFB_TextureType565, LFB_Data))
                {
                    LOGE(LFB, "lfb lock failed %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
                    LFBLockstate.Restore();
                    return FXFALSE;
                }
            }
        }

        lfbInfo->lfbPtr = SrcBuffer.Address = LFB_Data;
        SrcBuffer.Lock            = true;
        SrcBuffer.Type            = dwType;
        SrcBuffer.Buffer          = dwBuffer;
        SrcBuffer.WriteMode       = dwWriteMode;
        SrcBuffer.PixelPipeline   = bPixelPipeline;
    }

    lfbInfo->writeMode = dwWriteMode;
    lfbInfo->strideInBytes = LFB_Stride*sizeof(FxU16);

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
            glBindTexture(GL_TEXTURE_2D, LFB_ReadTexture565);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, LFB_Backup);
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
    bool lfb_alpha = false;

    glEnable(GL_TEXTURE_2D);
    if(LFB_UseShader)
    {
        //TODO: the code now is messy and will be even more if more write mode added, need refactor
        if(LFB_CurrrentWriteMode != GR_LFBWRITEMODE_565)
        {
            glBindTexture( GL_TEXTURE_2D, LFBTexture );
            glPixelStorei(GL_UNPACK_ROW_LENGTH, ReadTexWidth);
            glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight, GL_RGBA,
                GL_UNSIGNED_BYTE, tmpBuf);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

            if(GLExt._GL_ARB_texture_swizzle)
                glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, LFB_RGBASwizzle[Glide.State.ColorFormat]);

            bool flip = (Glide.State.OriginInformation == GR_ORIGIN_UPPER_LEFT);
            glDrawBuffer(GL_AUX0);
            
            if(SrcBuffer.Lock)
            {
                LOGD(LFB, "lfb merge 8888 with 565\n");
                glBindTexture(GL_TEXTURE_2D, LFB_ReadTexture565);
                LFB_DrawTexture(Glide.WindowWidth, Glide.WindowHeight, Glide.WindowWidth, Glide.WindowHeight, flip, NULL);
                glBindTexture( GL_TEXTURE_2D, LFBTexture );
                //use chroma key to write modified data
                GrChromakeyMode_t cmk = Glide.State.ChromaKeyMode;
                GrColor_t cmv = Glide.State.ChromakeyValue;
                grChromakeyMode(GR_CHROMAKEY_ENABLE);
                grChromakeyValue(ConvertColor(LFB_565_TO_GLRGBA(BLUE_SCREEN, 0), GR_COLORFORMAT_ABGR));
                LFB_DrawTexture(Glide.WindowWidth, Glide.WindowHeight, LFBTextureWidth, LFBTextureHeight, flip, LFB_ShaderWritePipeline); //TODO: viewport incorrect when using programs.
                grChromakeyMode(cmk);
                grChromakeyValue(cmv);
            }
            else
            {
                LFB_DrawTexture(Glide.WindowWidth, Glide.WindowHeight, LFBTextureWidth, LFBTextureHeight, false, NULL);
            }

            if(GLExt._GL_ARB_texture_swizzle)
                glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, LFB_RGBASwizzle[GR_COLORFORMAT_ABGR]);

            //TODO: by copying RGBA8888 to RGB565, the alpha written to LFB is lost.
            glBindTexture(GL_TEXTURE_2D, LFB_ShaderTexture565);
            glReadBuffer(GL_AUX0);
            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight);
        }
        else
        {
            glBindTexture(GL_TEXTURE_2D, LFB_ShaderTexture565);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, ReadTexWidth);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, LFB_Data);
            glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        }
        
        p_glActiveTextureARB(GL_TEXTURE0_ARB+1);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, LFB_ReadTexture565); //read texture should be BLUE_SCREEN if srcbuffer not locked, otherwise it should be the GL frame buffer content
        p_glActiveTextureARB(GL_TEXTURE0_ARB);

        mins = mint = 0;
#if GLIDE3
        if(Glide.State.v3.CS == GR_CLIP_COORDS)
        {
            maxs = 1.0f;
            maxt = 1.0f;
            minx = miny = -1;
            maxx = maxy = 1;
        }
        else
#endif
        {
            maxs = (float)Glide.WindowWidth;
            maxt = (float)Glide.WindowHeight;
            minx = miny = 0;
            maxx = Glide.WindowWidth;
            maxy = Glide.WindowHeight;
        }
        //LOGD(LFB, "maxs: %f maxt %f maxx %d maxy %d\n", maxs, maxt, maxx, maxy);
        ooz = constDepth;
    }
    else
    {
        maxx = maxy = 0;
        minx = Glide.WindowWidth;
        miny = Glide.WindowHeight;
        ooz = constDepth/65535.0f;
        texscale_ffp_x = 1.0f/(float)LFBTextureWidth;
        texscale_ffp_y = 1.0f/(float)LFBTextureHeight;
        const FxU32 alpha32 = 0xFF000000;

        if(LFB_CurrrentWriteMode == GR_LFBWRITEMODE_565)
        {
            for(FxU32 y = 0; y < Glide.WindowHeight; ++y)
            {
                for(FxU32 x = 0; x < Glide.WindowWidth; ++x)
                {
                    FxU32 ii = y * LFB_Stride + x;

                    if ( LFB_Data[ ii ] != LFB_Backup[ii] )
                    {
                        if ( x > maxx ) maxx = x;
                        if ( y > maxy ) maxy = y;
                        if ( x < minx ) minx = x;
                        if ( y < miny ) miny = y;

                        tmpBuf[ ii ] = LFB_565_TO_GLRGBA(LFB_Data[ ii ], alpha32);
                    } else
                        tmpBuf[ ii ] = 0xFFFFFFFF & (~alpha32);
                }
            }
        }
        else
        {
            lfb_alpha = true;

            const FxU32 bluescreen = ConvertColor(LFB_565_TO_GLRGBA(BLUE_SCREEN, 0), GR_COLORFORMAT_ABGR);
            FxU8 r,g,b,a;

            for(FxU32 y = 0; y < Glide.WindowHeight; ++y)
            {
                for(FxU32 x = 0; x < Glide.WindowWidth; ++x)
                {
                    FxU32 ii = y * LFB_Stride + x;

                    if ( tmpBuf[ ii ] != bluescreen )
                    {
                        if ( x > maxx ) maxx = x;
                        if ( y > maxy ) maxy = y;
                        if ( x < minx ) minx = x;
                        if ( y < miny ) miny = y;
                        ConvertColorB(tmpBuf[ii], r, g, b, a);
                        //may work for alpha blend using src alpha, or alpha test EQ or GE, but it depends on the client,
                        //if the client write a=0 but use pipeline alpha blend/test that a=0 is valid, 
                        if(!(OG_LFB_PIXELPIPELINE && DstBuffer.PixelPipeline)) a = 0xFF;
                        tmpBuf[ii] = ((FxU32)r) | (((FxU32)g)<<8) | (((FxU32)b)<<16) | (((FxU32)a)<<24);
                    } else
                        tmpBuf[ ii ] = 0;
                }
            }
        }

        if(maxx >= minx)
        {
            FxU32 ysize = maxy - miny + 1;
            ++maxx;
            ++maxy;
            glBindTexture( GL_TEXTURE_2D, LFBTexture );
            glPixelStorei(GL_UNPACK_ROW_LENGTH, ReadTexWidth);
            glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, Glide.WindowWidth, ysize, GL_RGBA,
                GL_UNSIGNED_BYTE, tmpBuf + ( miny * Glide.WindowWidth ) );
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
    GrVertex vtx[4] = 
    {
        {(float)minx,(float)miny,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, ooz /*ooz*/, (float)constAlpha /*alpha*/, 1.0f /*oow*/, {mins,mint,1.0f, mins, mint, 1.0f}, /*GrTmuVertex tmuvtx*/},
        {(float)maxx,(float)miny,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, ooz /*ooz*/, (float)constAlpha /*alpha*/, 1.0f /*oow*/, {maxs,mint,1.0f, maxs, mint, 1.0f}, /*GrTmuVertex tmuvtx*/},
        {(float)maxx,(float)maxy,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, ooz /*ooz*/, (float)constAlpha /*alpha*/, 1.0f /*oow*/, {maxs,maxt,1.0f, maxs, maxt, 1.0f}, /*GrTmuVertex tmuvtx*/},
        {(float)minx,(float)maxy,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, ooz /*ooz*/, (float)constAlpha /*alpha*/, 1.0f /*oow*/, {mins,maxt,1.0f, mins, maxt, 1.0f}, /*GrTmuVertex tmuvtx*/},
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
            UpdateProjectionViewport(false, true);

            glEnable(GL_STENCIL_TEST);
            glStencilMask(0xFF);

            //temporarily alter alpha test to write stencil
            glAlphaFunc( GL_NOTEQUAL, 0.0f );
            glEnable( GL_ALPHA_TEST );
            glDisable(GL_DEPTH_TEST);

            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE);
            glClear(GL_STENCIL_BUFFER_BIT);
            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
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
            grColorMask(Glide.State.ColorMask, 0); //lfb color writes don't write alpha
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

    glDrawBuffer( DstBuffer.Buffer == GR_BUFFER_FRONTBUFFER
            ? GL_FRONT : GL_BACK );
    glDepthMask(GL_FALSE); //lfb color writes don't write depth

    if(LFB_UseShader)
    {
        int tmu_count = OpenGL.ActiveTMUs;
        OpenGL.ActiveTMUs = 2;
        PGTexture* TMU0 = Textures[0];
        PGTexture* TMU1 = Textures[1];
        Textures[0] = fake_tex[0];
        Textures[1] = fake_tex[1];

        GLProgram* lfbwrite = pipeline ? LFB_ShaderWritePipeline : LFB_ShaderWrite;
        OGLShader_ApplyLFB(lfbwrite);

        //disable gamma correction for backbuffer
        if(DstBuffer.Buffer != GR_BUFFER_FRONTBUFFER)
            p_glUniform4fARB(lfbwrite->Gamma, 1, 1, 1, 1);


        glBegin(GL_TRIANGLE_FAN);
        for(int i = 0; i < ARRAYSIZE(vtx); ++i)
        {
            glColor3f(vtx[i].r, vtx[i].g, vtx[i].b);
            glNormal3f(vtx[i].ooz, vtx[i].a, vtx[i].oow);
            p_glMultiTexCoord4fARB(GL_TEXTURE0_ARB, vtx[i].tmuvtx[0].sow, vtx[i].tmuvtx[0].tow, vtx[i].tmuvtx[0].oow, 0);
            p_glMultiTexCoord4fARB(GL_TEXTURE0_ARB+1, vtx[i].tmuvtx[1].sow, vtx[i].tmuvtx[1].tow, vtx[i].tmuvtx[1].oow, 0);
            glVertex3f(vtx[i].x, vtx[i].y, vtx[i].z);
        }
        glEnd();


        if(DstBuffer.Buffer != GR_BUFFER_FRONTBUFFER)
            p_glUniform4fvARB(lfbwrite->Gamma, 1, OpenGL.Gamma);

        OpenGL.ActiveTMUs = tmu_count;
        Textures[0] = TMU0;
        Textures[1] = TMU1;
        LOGD(LFB, "lfb shader write unlock disable shader.\n");
        OGLShaders_Disable();
    }
    else
    {
        LOGD(LFB, "lfb ffp write unlock disable shader.\n");
        OGLShaders_Disable();
        UpdateProjectionViewport(false, true);
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glScalef(texscale_ffp_x, texscale_ffp_y, 1.0f);
        GrAlpha_t alpha = (pipeline && !lfb_alpha) ? constAlpha : 255;
        glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE ); //texture alpha=1, alpha=constAlpha*1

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

