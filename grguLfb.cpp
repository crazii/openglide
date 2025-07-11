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

#define BLUE_SCREEN             (0x07FF)
#define PIXELPIPELINE_STENCIL   1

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
static FakePGTexture* fake_tex;

GLuint LFB_ReadTexture565;
GLuint LFB_ReadTextureDepth;
GLenum LFB_TextureFilter = GL_NEAREST;

static inline FxU32 int_log2 (FxU32 val) {
    return BSR(val-1);
}

static void LFB_DrawTexture(float s, float t, float w, float h, bool flip)
{
    OGLShaders_Disable(); //temp fix

    //setup projection and viewport
    int viewports[4] = {(int)OpenGL.ViewOffsetX, (int)OpenGL.ViewOffsetY, (int)OpenGL.ViewWidth, (int)OpenGL.ViewHeight};
    glGetIntegerv(GL_VIEWPORT, viewports); //backup view ports
    glViewport(0, 0, Glide.WindowWidth, Glide.WindowHeight);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, 1, 0, 1, -1, 1);

    glMatrixMode(GL_TEXTURE);
    glPushMatrix();
    glLoadIdentity();

    GLboolean texenable = 0;
    glGetBooleanv(GL_TEXTURE_2D, &texenable);
    glEnable(GL_TEXTURE_2D);

    GLint old_tex_env = GL_MODULATE;
    glGetTexEnviv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, &old_tex_env);
    glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );

    glDisable( GL_BLEND );
    GLboolean scissor;
    glGetBooleanv(GL_SCISSOR_TEST, &scissor);
    glDisable(GL_SCISSOR_TEST);
    glDisable( GL_ALPHA_TEST );

    glDepthMask( GL_FALSE );
    GLint dt = GL_FALSE;
    glGetIntegerv(GL_DEPTH_TEST, &dt);
    glDisable( GL_DEPTH_TEST );
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, FALSE);

    float minx = 0, miny = 0, maxx = 1.0f, maxy = 1.0f; 

    float mint = 0.5f/h, maxt = (t-0.5f)/h;
    if(flip) {float t = mint; mint = maxt; maxt = t;} //msvc6 has no std::swap

    glBegin( GL_QUADS );
        glColor3f( 1.0f, 1.0f, 1.0f );
        //Note: add half texel offset to avoid bilinear bleeding
        glTexCoord2f( 0.5f/w, mint );
        glVertex2f( minx, miny );

        glTexCoord2f((s-0.5f)/w, mint );
        glVertex2f( maxx, miny );

        glTexCoord2f( (s-0.5f)/w, maxt );
        glVertex2f( maxx, maxy );

        glTexCoord2f( 0.5f/w, maxt );
        glVertex2f( minx, maxy );
    glEnd( );

    //resstore client states
    grColorMask(Glide.State.ColorMask, Glide.State.AlphaMask);
    if(!OpenGL_IsAlphaTest_Enable())
        glDisable( GL_ALPHA_TEST );
    if(scissor)
        glEnable( GL_SCISSOR_TEST );
    if(OpenGL.Blend)
        glEnable(GL_BLEND);
    if(dt)
        glEnable(GL_DEPTH_TEST);

    glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, old_tex_env );
    glDepthMask( OpenGL.DepthBufferWritting );
    if(!texenable)
        glDisable(GL_TEXTURE_2D);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glViewport(viewports[0], viewports[1], viewports[2], viewports[3]);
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

    if(!FmtMatch || !DimMatch || flip)
    {
        //scale and fmt convert the GL frame buffer to texture.
        //this is slow compared to using FBO, but should be still faster than CPU.
        //lock depth for read UNTESTED.

        GLuint old;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, (GLint*)&old); 

        //copy
        glReadBuffer( (buffer == GR_BUFFER_BACKBUFFER || buffer == GR_BUFFER_DEPTHBUFFER || buffer == GR_BUFFER_ALPHABUFFER)
                    ? GL_BACK : GL_FRONT );
        glBindTexture(GL_TEXTURE_2D, isDepth ? LFBDepthTexture : LFBTexture);
        //glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, LFB_TextureFilter );
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, 0, 0, OpenGL.ViewWidth, OpenGL.ViewHeight);
        //LOGD(LFB, "vx=%d vy=%d vw=%d vh=%d\n", OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight);

        //scale
        glDrawBuffer(GL_AUX0);
        LFB_DrawTexture(OpenGL.ViewWidth, OpenGL.ViewHeight, LFBTextureWidth, LFBTextureHeight, flip);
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
        glDrawBuffer(OpenGL.RenderBuffer);
        glBindTexture(GL_TEXTURE_2D, old);
    }
    else
    {
        glReadBuffer( buffer == GR_BUFFER_BACKBUFFER
                    ? GL_BACK : GL_FRONT );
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

    glReadBuffer( buffer == GR_BUFFER_BACKBUFFER
                    ? GL_BACK : GL_FRONT );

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

    FxU32 ReadTexWidth = Glide.WindowWidth;
    FxU32 ReadTexHeight = Glide.WindowHeight;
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
    glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, LFBTextureWidth, LFBTextureHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );

    glGenTextures(1, &LFBDepthTexture);
    glBindTexture( GL_TEXTURE_2D, LFBDepthTexture );
    glTexImage2D( GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, LFBTextureWidth, LFBTextureHeight, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, NULL );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

    glGenTextures(1, &LFB_ReadTexture565);
    glBindTexture( GL_TEXTURE_2D, LFB_ReadTexture565 );
    glTexImage2D( GL_TEXTURE_2D, 0, GL_RGB, ReadTexWidth, ReadTexHeight, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, NULL );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

    glGenTextures(1, &LFB_ReadTextureDepth);
    glBindTexture( GL_TEXTURE_2D, LFB_ReadTextureDepth );
    glTexImage2D( GL_TEXTURE_2D, 0, GL_RED, ReadTexWidth, ReadTexHeight, 0, GL_RED, GL_UNSIGNED_SHORT, NULL );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

    glBindTexture( GL_TEXTURE_2D, 0 );

    for(FxU32 i = 0; i < LFB_Size; ++i)
        LFB_Data[i] = LFB_Backup[i] = BLUE_SCREEN;

    fake_tex = new FakePGTexture(0, TexDB_Instance);
}

void LFB_Close()
{
    glDeleteTextures(1, &LFBTexture);
    glDeleteTextures(1, &LFBDepthTexture);
    glDeleteTextures(1, &LFB_ReadTexture565);
    glDeleteTextures(1, &LFB_ReadTextureDepth);

    delete[] LFB_Data;
    delete[] LFB_Backup;
    LFB_Backup = LFB_Data = NULL;
    delete[] tmpBuf;
    tmpBuf = NULL;
    delete fake_tex;
    fake_tex = NULL;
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
        LOGW(LFB, "lfb lock unspported %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
        return FXFALSE;
    }
    //not supported yet, wbuffer needs CPU processing, (4 exp 12 mantissa)
    if(dwBuffer == GR_BUFFER_DEPTHBUFFER && (Glide.State.DepthBufferMode == GR_DEPTHBUFFER_WBUFFER || Glide.State.DepthBufferMode == GR_DEPTHBUFFER_WBUFFER_COMPARE_TO_BIAS))
    {
        LOGW(LFB, "lfb lock unspported %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
        return FXFALSE;
    }

    if(dwWriteMode == GR_LFBWRITEMODE_ANY)
    {
        if(dwBuffer == GR_BUFFER_FRONTBUFFER || dwBuffer == GR_BUFFER_BACKBUFFER)
            dwWriteMode = GR_LFBWRITEMODE_565;
        else if(dwBuffer == GR_BUFFER_DEPTHBUFFER || dwBuffer == GR_BUFFER_ALPHABUFFER)
            dwWriteMode = GR_LFBWRITEMODE_ZA16;
    }

    if((dwBuffer == GR_BUFFER_FRONTBUFFER || dwBuffer == GR_BUFFER_BACKBUFFER) && dwWriteMode != GR_LFBWRITEMODE_565)
    {
        LOGW(LFB, "lfb lock unspported %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
        return FXFALSE; //not supported
    }

    if(dwOrigin == GR_ORIGIN_ANY)
        dwOrigin = Glide.State.OriginInformation;

    if ( dwType & 1 )
    {
        if(dwBuffer == GR_BUFFER_DEPTHBUFFER) //texture to depth needs special shader
            return FXFALSE;

        if(SrcBuffer.Lock)
            memcpy(LFB_Backup, LFB_Data, LFB_Stride*sizeof(FxU16)*Glide.WindowHeight);

        lfbInfo->lfbPtr = DstBuffer.Address = LFB_Data;
        DstBuffer.Lock            = true;
        DstBuffer.Type            = dwType;
        DstBuffer.Buffer          = dwBuffer;
        DstBuffer.WriteMode       = dwWriteMode;
        DstBuffer.PixelPipeline   = bPixelPipeline;
    }
    else
    {
        //Note: for read buffer, the format always are RGB565 (or BGR565, depend on the choosed colorformat on init)

        if(!DstBuffer.Lock)
        {
            if(!LFB_LockImpl(dwBuffer, dwOrigin, LFB_ReadTexture565, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, LFB_Data))
            {
                LOGW(LFB, "lfb lock failed %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
                return FXFALSE;
            }
        }
        else
        {
            if(!LFB_LockImpl(dwBuffer, dwOrigin, LFB_ReadTexture565, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, tmpBuf))
            {
                LOGW(LFB, "lfb lock failed %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline );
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
                    LFB_Backup[idx] = tmp[idx];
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
                    LFB_Data[ idx ] = BLUE_SCREEN;
                else
                {
                    if(LFB_Data[idx] == LFB_Backup[idx])
                        LFB_Data[idx] = BLUE_SCREEN;
                    LFB_Backup[idx] = BLUE_SCREEN;
                }
            }
        } 
        return FXTRUE; 
    }

    if ( ! DstBuffer.Lock )
        return FXFALSE;
    
    FxU32 maxx = 0,
        maxy = 0,
        minx = Glide.WindowWidth,
        miny = Glide.WindowHeight;

    const FxU32 alpha = (OG_LFB_PIXELPIPELINE && DstBuffer.PixelPipeline) ? ((FxU32)constAlpha<<24) : 0;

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

                tmpBuf[ ii ] = alpha                       |  // A
                ( LFB_Data[ ii ] & 0x001F ) << 19 |  // B
                ( LFB_Data[ ii ] & 0x07E0 ) << 5  |  // G
                ( LFB_Data[ ii ] >> 8 );             // R
                
                if(!SrcBuffer.Lock)
                    LFB_Data[ ii ] = BLUE_SCREEN;
            } else
                tmpBuf[ ii ] = 0xFFFFFFFF & (~alpha);
            
            if(SrcBuffer.Lock)
                LFB_Backup[ii] = BLUE_SCREEN;
        }
    }

    //LOGD(LFB, "minx=%d maxx=%d miny=%d maxy=%d\n", minx, maxx, miny, maxy);

    if ( maxx >= minx )
    {
        //maxx++; maxy++;
        FxU32 ysize = maxy - miny + 1;

        RenderDrawPrimitives();

        GLuint old;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, (GLint*)&old); 
        GLboolean texenable = 0;
        glGetBooleanv(GL_TEXTURE_2D, &texenable);
        glEnable(GL_TEXTURE_2D);

        glBindTexture( GL_TEXTURE_2D, LFBTexture );
        glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, Glide.WindowWidth, ysize, GL_RGBA,
            GL_UNSIGNED_BYTE, tmpBuf + ( miny * Glide.WindowWidth ) );
        
        GLint old_tex_env = GL_MODULATE;
        glGetTexEnviv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, &old_tex_env);
        glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );

        glDrawBuffer( DstBuffer.Buffer == GR_BUFFER_BACKBUFFER
                ? GL_BACK : GL_FRONT );

        glMatrixMode(GL_TEXTURE);
        glPushMatrix();
        glLoadIdentity();

    //Note: although the pixel pipline includes color & alpha combine,
    //when using LFB, the color & alpha combine is NOT applied.
    //only depth test, alpha test & blend, chroma key and fog are applied.
    //and alpha/test will not be written except there is LFB buffer with alpha and depth.
#if OG_LFB_PIXELPIPELINE            
        if(DstBuffer.PixelPipeline)
        {
            float mins = (float)(minx+0.5f)/LFBTextureWidth, maxs = (float)(maxx-0.5f)/LFBTextureHeight;
            float mint = 0.5f/LFBTextureWidth, maxt = (float)(ysize-0.5f)/LFBTextureHeight;

            //LOGD(LFB, "uv: %f %f %f %f, rect %d %d %d %d\n", mins, maxs, mint, maxt, minx, miny, maxx, maxy);

            //stencil only available in 32 bit color depth. TODO: need a shader to discard a magic color for unwritten area.
#if PIXELPIPELINE_STENCIL && !defined(GLIDE3)
            glEnable(GL_STENCIL_TEST);
            glStencilMask(0xFF);

            //temporarily alter alpha test to write stencil
            glAlphaFunc( GL_EQUAL, constAlpha * D1OVER255 );
            glEnable( GL_ALPHA_TEST );

            glStencilFunc(GL_ALWAYS, 1, 0xFF);
            glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE);
            glClear(GL_STENCIL_BUFFER_BIT);
            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
            glDepthMask(GL_FALSE); //lfb color writes don't write depth
            //write stencil directly
            glBegin( GL_QUADS );
                glColor3f( 1.0f, 1.0f, 1.0f );

                glTexCoord2f( mins, mint );
                glVertex2f( minx, miny );

                glTexCoord2f( maxs, mint );
                glVertex2f( maxx, miny );

                glTexCoord2f( maxs, maxt );
                glVertex2f( maxx, maxy );

                glTexCoord2f( mins, maxt );
                glVertex2f( minx, maxy );
            glEnd( );

            //restore pipeline alpha test
            glAlphaFunc( OpenGL.AlphaTestFunction, OpenGL.AlphaReferenceValue );
            if(!OpenGL_IsAlphaTest_Enable())
                glDisable( GL_ALPHA_TEST );
            //restore pipeline color mask
            grColorMask(Glide.State.ColorMask, 0); //lfb color writes don't alpha

            glStencilFunc(GL_EQUAL, 1, 0xFF);
            glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
#endif //PIXELPIPELINE_STENCIL

            float oow = 1;
            if(OpenGL.DepthBufferType == 2)
                oow = (65535-constDepth)/65535.0f;

            //mins = minx+0.5f; mint = 0.5f; maxs = maxx-0.5f; maxt = ysize-0.5f; //not need alter this, now use texture matrices but fake pgtexture skipped.

            #ifndef GLIDE3
            //since GL state is not altered, so draw a quad will work for alph test/blend and depth test, but it will skip the chroma key emulation and fog.
            GrVertex vtx[4] = 
            {
                {(float)minx,(float)miny,1 /*xyz*/, 255,255,255 /*rgb*/, constDepth/65535.0f /*ooz*/, 255 /*alpha*/, oow /*oow*/, {mins,mint,1, 0, 0, 1}, /*GrTmuVertex tmuvtx*/},
                {(float)maxx,(float)miny,1 /*xyz*/, 255,255,255 /*rgb*/, constDepth/65535.0f /*ooz*/, 255 /*alpha*/, oow /*oow*/, {maxs,mint,1, 0, 0, 1}, /*GrTmuVertex tmuvtx*/},
                {(float)maxx,(float)maxy,1 /*xyz*/, 255,255,255 /*rgb*/, constDepth/65535.0f /*ooz*/, 255 /*alpha*/, oow /*oow*/, {maxs,maxt,1, 0, 0, 1}, /*GrTmuVertex tmuvtx*/},
                {(float)minx,(float)maxy,1 /*xyz*/, 255,255,255 /*rgb*/, constDepth/65535.0f /*ooz*/, 255 /*alpha*/, oow /*oow*/, {mins,maxt,1, 0, 0, 1}, /*GrTmuVertex tmuvtx*/},
            };
            #else
            //needs setup layout.
            #error not implemented.
            #endif

            //call grDraw polygon or triangles with LFBTexture
            int tmu_count = OpenGL.ActiveTMUs; //only alter the texture bindings, nothing else changed in the pixel pipline.
            OpenGL.ActiveTMUs = 1;
            PGTexture* TMU0 = Textures[0];
            Textures[0] = fake_tex;

            int indices[] = {0, 1, 2, 3,};
            #ifndef GLIDE3
            grDrawPlanarPolygon(4, indices, vtx); //draw applying the pixel pipeline
            RenderDrawPrimitives();
            #else
            #endif

            if ( DstBuffer.Buffer != GR_BUFFER_BACKBUFFER )
            {
                glFlush( );
            }
#if PIXELPIPELINE_STENCIL && !defined(GLIDE3)
            glStencilMask(0);
            glDisable(GL_STENCIL_TEST);
#endif //PIXELPIPELINE_STENCIL
            OpenGL.ActiveTMUs = tmu_count;
            Textures[0] = TMU0;
        }
        else
#endif //OG_LFB_PIXELPIPELINE
        {
            OGLShaders_Disable();
            
            // Draw a textured quad
            glDisable( GL_BLEND );
            GLboolean scissor;
            glGetBooleanv(GL_SCISSOR_TEST, &scissor);
            glDisable(GL_SCISSOR_TEST);

            glAlphaFunc( GL_EQUAL, 0 );
            glEnable( GL_ALPHA_TEST );

            glDepthMask( GL_FALSE );
            GLint dt = GL_FALSE;
            glGetIntegerv(GL_DEPTH_TEST, &dt);
            glDisable( GL_DEPTH_TEST );
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, FALSE);

            glBegin( GL_QUADS );
                glColor3f( 1.0f, 1.0f, 1.0f );
                //Note: add half texel offset to avoid bilinear bleeding
                glTexCoord2f( (float)(minx+0.5f)/LFBTextureWidth, 0.5f/LFBTextureHeight );
                glVertex2f( (float)minx, (float)miny );

                glTexCoord2f((float)(maxx-0.5f)/LFBTextureWidth, 0.5f/LFBTextureHeight );
                glVertex2f( (float)maxx, (float)miny );

                glTexCoord2f( (float)(maxx-0.5f)/LFBTextureWidth, (float)(ysize-0.5f)/LFBTextureHeight );
                glVertex2f( (float)maxx, (float)maxy );

                glTexCoord2f( (float)(minx+0.5f)/LFBTextureWidth, (float)(ysize-0.5f)/LFBTextureHeight );
                glVertex2f( (float)minx, (float)maxy );
            glEnd( );

            if ( DstBuffer.Buffer != GR_BUFFER_BACKBUFFER )
            {
                glFlush( );
            }
            //resstore client states
            glAlphaFunc( OpenGL.AlphaTestFunction, OpenGL.AlphaReferenceValue );
            grColorMask(Glide.State.ColorMask, Glide.State.AlphaMask);
            if(!OpenGL_IsAlphaTest_Enable())
                glDisable( GL_ALPHA_TEST );
            if(scissor)
                glEnable( GL_SCISSOR_TEST );
            if(OpenGL.Blend)
                glEnable(GL_BLEND);
            if(dt)
                glEnable(GL_DEPTH_TEST);
        }
        glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, old_tex_env );
        glDrawBuffer( OpenGL.RenderBuffer );
        glDepthMask( OpenGL.DepthBufferWritting );
        glBindTexture( GL_TEXTURE_2D, old );
        if(!texenable)
            glDisable(GL_TEXTURE_2D);
        glPopMatrix();
    }
    else
        LOGW(LFB, "lfb write lock without writes.\n");
    DstBuffer.Lock = false;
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
                 FXFALSE,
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

