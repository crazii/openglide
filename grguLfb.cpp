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
    FakePGTexture(int tmu, TexDB* db) :PGTexture(tmu,db) {}
    void Init(float waspect, float haspect)
    {
        m_wAspect = 1.0f/waspect;
        m_hAspect = 1.0f/haspect;
        m_valid = false; //don't do anything on makeready
    }
};

static BufferStruct            SrcBuffer;
static BufferStruct            DstBuffer;
static GLuint                  LFBTexture;
static FxU32                   LFBTextureSize;
static FxU32                   *tmpBuf;
static FxBool                  LFB_Inited;

static FxU16 constDepth = 0;
static GrAlpha_t constAlpha = 0xFF;
static FakePGTexture* fake_tex;

static inline FxU32 int_log2 (FxU32 val) {
    return BSR(val);
}

void LFB_Open()
{
    if(LFB_Inited)
        return;

    LFB_Inited = FXTRUE;
    tmpBuf = new FxU32[ OpenGL.WindowTotalPixels ];
    SrcBuffer.Address = new FxU16[ Glide.WindowTotalPixels ];
    DstBuffer.Address = new FxU16[ Glide.WindowTotalPixels ];
    LFBTextureSize = 2 << int_log2(Glide.WindowWidth > Glide.WindowHeight ? (Glide.WindowWidth-1) : (Glide.WindowHeight-1));

    glGenTextures( 1, &LFBTexture );
    glBindTexture( GL_TEXTURE_2D, LFBTexture );

    //this texture is a 1:1 content for glide framebuffer, despite of some unused portions if its larger.
    //so bilinear is not needed, and it will cause lines missing because of interpolation.
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT );
    glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, LFBTextureSize, LFBTextureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
    glBindTexture( GL_TEXTURE_2D, 0 );

    // Just checking
    if ( ( !SrcBuffer.Address ) || ( !DstBuffer.Address ) || ( !tmpBuf ) )
    {
        LOGE(INIT, "Could NOT allocate sufficient memory for Buffers... Sorry\n" );
        exit( -1 );
    }

    ZeroMemory( SrcBuffer.Address, Glide.WindowTotalPixels * 2 );

    for( FxU32 i = 0; i < Glide.WindowTotalPixels; i++ )
    {
        DstBuffer.Address[i] = BLUE_SCREEN;
    }

    fake_tex = new FakePGTexture(0, TexDB_Instance);
    fake_tex->Init(LFBTextureSize, LFBTextureSize);
}

void LFB_Close()
{
    glDeleteTextures(1, &LFBTexture);
    delete[] SrcBuffer.Address;
    delete[] DstBuffer.Address;
    delete[] tmpBuf;
    delete fake_tex;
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
    LOGD(CRITICAL|LFB, "grLfbLock( %d, %d, %d, %d, %d, --- )\n", dwType, dwBuffer, dwWriteMode, dwOrigin, bPixelPipeline ); 

    RenderDrawPrimitives( );

    // #ifdef WIN32
    // LOGD(CRITICAL|LFB, "tid: %x\n", GetCurrentThreadId());
    // #endif
    LFB_Open(); //multiple context workarounds. TODO: better ways, i.e. context resources.

    if(dwWriteMode && (dwWriteMode != GR_LFBWRITEMODE_ANY && dwWriteMode != GR_LFBWRITEMODE_565)) LOGW(LFB, "lfb wmode: %x\n", dwWriteMode);

    // if(dwWriteMode == GR_LFBWRITEMODE_ANY)
    //     dwWriteMode = GR_LFBWRITEMODE_565;

    if ( dwType & 1 )
    {
        DstBuffer.Lock            = true;
        DstBuffer.Type            = dwType;
        DstBuffer.Buffer          = dwBuffer;
        DstBuffer.WriteMode       = dwWriteMode;
        DstBuffer.PixelPipeline   = bPixelPipeline;

        lfbInfo->lfbPtr = DstBuffer.Address;
    }
    else
    {
        //Note: for read buffer, the format always are RGB565 (or BGR565, depend on the choosed colorformat on init)
        FxU32 j;

        glReadBuffer( dwBuffer == GR_BUFFER_BACKBUFFER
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

        if ( dwOrigin == GR_ORIGIN_UPPER_LEFT )
        {
            // When the OpenGL resolution differs from the Glide resolution,
            // the content of the read buffer must be scaled
            if ( OpenGL.WindowTotalPixels != Glide.WindowTotalPixels ) {
                const FxU32* src;
                const FxU16* src16;
                FxU16* dst = SrcBuffer.Address;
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
                        SrcBuffer.Address + ( j * Glide.WindowWidth ),
                        Glide.WindowWidth );
                    }
                }
                else
                {
                    for ( j = 0; j < Glide.WindowHeight; j++ )
                    {
                        memcpy(SrcBuffer.Address + ( j * Glide.WindowWidth ), 
                            tmpBuf + ( ( ( Glide.WindowHeight ) - 1 - j ) * Glide.WindowWidth ),
                            Glide.WindowWidth );
                    }
                }
            }
        }
        else
        {
            if ( OpenGL.WindowTotalPixels != Glide.WindowTotalPixels ) {
                // Copy and scale
                const FxU32* src;
                const FxU16* src16;
                FxU16* dst = SrcBuffer.Address;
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
                Convert8888to565( tmpBuf, SrcBuffer.Address, Glide.WindowTotalPixels );
                else
                    memcpy(SrcBuffer.Address, tmpBuf, Glide.WindowTotalPixels);
            }
        }

        SrcBuffer.Lock            = true;
        SrcBuffer.Type            = dwType;
        SrcBuffer.Buffer          = dwBuffer;
        SrcBuffer.WriteMode       = dwWriteMode;
        SrcBuffer.PixelPipeline   = bPixelPipeline;

        lfbInfo->lfbPtr = SrcBuffer.Address;
    }

    lfbInfo->writeMode = GR_LFBWRITEMODE_565;
    lfbInfo->strideInBytes = Glide.WindowWidth * 2;

    return FXTRUE;
}

//*************************************************
FX_ENTRY FxBool FX_CALL
grLfbUnlock( GrLock_t dwType, GrBuffer_t dwBuffer )
{ 
    LOGD(CRITICAL|LFB, "grLfbUnlock( %d, %d )\n", dwType, dwBuffer );

    if ( dwType & 1 )
    {
        if ( ! DstBuffer.Lock )
        {
            return FXFALSE;
        }

        FxU32 ii,
            x,
            y,
            maxx = 0,
            maxy = 0,
            minx = Glide.WindowWidth,
            miny = Glide.WindowHeight;

        const FxU32 alpha = (OG_LFB_PIXELPIPELINE && DstBuffer.PixelPipeline) ? ((FxU32)constAlpha<<24) : 0;

        for ( ii = 0, x = 0, y = 0; ii < Glide.WindowTotalPixels; ii++ )
        {
            if ( DstBuffer.Address[ ii ] != BLUE_SCREEN )
            {
                if ( x > maxx ) maxx = x;
                if ( y > maxy ) maxy = y;
                if ( x < minx ) minx = x;
                if ( y < miny ) miny = y;

                tmpBuf[ ii ] = alpha                       |  // A
                ( DstBuffer.Address[ ii ] & 0x001F ) << 19 |  // B
                ( DstBuffer.Address[ ii ] & 0x07E0 ) << 5  |  // G
                ( DstBuffer.Address[ ii ] >> 8 );             // R
                
                DstBuffer.Address[ ii ] = BLUE_SCREEN;
            } else
                tmpBuf[ ii ] = 0xFFFFFFFF & (~alpha);

            x++;
            if ( x == Glide.WindowWidth )
            {
                x = 0;
                y++;
            }
        }

        //LOGD(LFB, "minx=%d maxx=%d miny=%d maxy=%d\n", minx, maxx, miny, maxy);

        if ( maxx >= minx )
        {
            maxx++; maxy++;
            FxU32 ysize = maxy - miny;

            RenderDrawPrimitives();

            GLuint old;
            glGetIntegerv(GL_TEXTURE_BINDING_2D, (GLint*)&old); 
            GLboolean texenable = 0;
            glGetBooleanv(GL_TEXTURE_2D, &texenable);

            glEnable( GL_TEXTURE_2D );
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
                float mins = (float)(minx+0.5f)/LFBTextureSize, maxs = (float)(maxx-0.5f)/LFBTextureSize;
                float mint = 0.5f/LFBTextureSize, maxt = (float)(ysize-0.5f)/LFBTextureSize;

                //LOGD(LFB, "uv: %f %f %f %f, rect %d %d %d %d\n", mins, maxs, mint, maxt, minx, miny, maxx, maxy);

                //stencil only available in 32 bit color depth. TODO: need a shader to discard a magic color for unwritten area.
#if PIXELPIPELINE_STENCIL
                glEnable(GL_STENCIL_TEST);
                glStencilMask(0xFF);

                //temporarily alter alpha test to write stencil
                glAlphaFunc( GL_EQUAL, constAlpha * D1OVER255 );
                glEnable( GL_ALPHA_TEST );

                glStencilFunc(GL_ALWAYS, 1, 0xFF);
                glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE);
                glClear(GL_STENCIL_BUFFER_BIT);
                glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
                glDepthMask(GL_FALSE);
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
                grColorMask(Glide.State.ColorMask, Glide.State.AlphaMask);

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
#if PIXELPIPELINE_STENCIL
                glStencilMask(0);
                glDisable(GL_STENCIL_TEST);
#endif //PIXELPIPELINE_STENCIL
                OpenGL.ActiveTMUs = tmu_count;
                Textures[0] = TMU0;
            }
            else
#endif //OG_LFB_PIXELPIPELINE
            {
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
                    glTexCoord2f( (float)(minx+0.5f)/LFBTextureSize, 0.5f/LFBTextureSize );
                    glVertex2f( (float)minx, (float)miny );

                    glTexCoord2f((float)(maxx-0.5f)/LFBTextureSize, 0.5f/LFBTextureSize );
                    glVertex2f( (float)maxx, (float)miny );

                    glTexCoord2f( (float)(maxx-0.5f)/LFBTextureSize, (float)(ysize-0.5f)/LFBTextureSize );
                    glVertex2f( (float)maxx, (float)maxy );

                    glTexCoord2f( (float)(minx+0.5f)/LFBTextureSize, (float)(ysize-0.5f)/LFBTextureSize );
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
            glMatrixMode(GL_MODELVIEW);
        }
        else
            LOGW(LFB, "lfb write lock without writes.\n");
        DstBuffer.Lock = false;
        return FXTRUE;
    }
    else
    {
        if ( SrcBuffer.Lock )
        {
            SrcBuffer.Lock = false;

            return FXTRUE; 
        }
        else
        {
            return FXFALSE; 
        }
    }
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

