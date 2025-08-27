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
//*              this file was added by crazii
//**************************************************************

#ifndef __OGLFBO_H__
#define __OGLFBO_H__
#include "OpenGlide.h"
#include "GLExtensions.h"
#include "OGLShaders.h"
#include "PGTexture.h"

class OGLFBO
{
public:
    static inline FxU32 int_log2 (FxU32 val) {
        return BSR(val-1);
    }

    //setup fixed-function pipeline projection matrix
    //this is used especially when shaders are enabled but the drawcalls are not using shaders
    //also used when shaders are not enabled, but client uses clip space coords (clip space projection matrix) - it will overwrite the pipeline
    //clip space projecion matrix with a normal windowed projection matrix.
    static void SetupProjection()
    {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        //same flip as grClipWindow
        if ( Glide.State.OriginInformation == GR_ORIGIN_LOWER_LEFT )
            glOrtho(0.0, GlideWindowWidthD, 0.0, GlideWindowHeightD, -1.0, 1.0);
        else
            glOrtho(0.0, GlideWindowWidthD, GlideWindowHeightD, 0.0, -1.0, 1.0);
    }

    static void DrawTexture(float mins, float mint, float maxs, float maxt, float invw, float invh, bool screen, bool flip, GLProgram* program)
    {
        //LOGD(LFB, "fbo draw texture s=%f,%f, t=%f,%f w=%f, h=%f screen=%d flip=%d, shader=%x vpw=%f vph=%f\n", \
        //    mins, maxs, mint, maxt, 1.0f/invw, 1.0f/invh, screen, flip, program, GlideWindowWidthF, GlideWindowHeightF);
            
        //Note: add half texel offset to avoid bilinear bleeding
        // mins += 0.5f; 
        // mint += 0.5f;
        // maxs -= 0.5f;
        // maxt -= 0.5f;

        //FFP multi textures disable
        if(!program && OpenGL.MultiTextureTMUs > 1)
        {
            for(int t = 1; t < OpenGL.ActiveTMUs; ++t)
            {
                p_glActiveTextureARB(GL_TEXTURE0_ARB+t);
                glDisable(GL_TEXTURE_2D);
            }
            p_glActiveTextureARB(GL_TEXTURE0_ARB);
        }
        glEnable(GL_TEXTURE_2D);
        glDisable( GL_BLEND );
        glDisable(GL_SCISSOR_TEST);
        glDisable( GL_ALPHA_TEST );
        glDisable( GL_DEPTH_TEST );
        glDisable( GL_FOG );
        glDepthMask( GL_FALSE );
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);

        //setup projection and viewport
        if(screen || program)
            grClipWindow(0, 0, Glide.WindowWidth, Glide.WindowHeight); //GL view size (screen), update SU_VIEWPORT, flip applied for GR_ORIGIN_UPPER_LEFT
        if(!screen)
            glViewport(0, 0, Glide.WindowWidth, Glide.WindowHeight); //Glide window size (offscreen, to texture or AUX)


        //check & reverse flip
        flip = ((!!flip) != (Glide.State.OriginInformation == GR_ORIGIN_UPPER_LEFT));
        float minx = 0.0f, miny = flip ? GlideWindowHeightF : 0, maxx = GlideWindowWidthF, maxy = flip ? 0 : GlideWindowHeightF;

        if(program)
        {
            assert(program->WindowCoords); //minx, miny, maxx, maxy are in window coords, shader should match
            
            //set full screen viewport (shader SU_VIEWPORT)
            LOGD(LFB, "fbo draw texture using shader.\n");

            int tmu_count = OpenGL.ActiveTMUs;
            OpenGL.ActiveTMUs = 1;
            Textures[0]->OverrideAspect(true, invw, invh);
            OGLShader_Apply(program);

            glBegin(GL_QUADS);
                glColor3f(255.0f, 255.0f, 255.0f); //r,g,b
                glNormal3f(0.0f, 255.0f, 1.0f); //ooz, a, oow

                glTexCoord3f( mins, mint, 1.0f); //tmuvtx[0]
                glVertex3f( minx, miny, 1.0f); //xyz

                glTexCoord3f(maxs, mint, 1.0f);
                glVertex3f( maxx, miny, 1.0f);

                glTexCoord3f( maxs, maxt, 1.0f);
                glVertex3f( maxx, maxy, 1.0f);

                glTexCoord3f( mins, maxt, 1.0f);
                glVertex3f( minx, maxy, 1.0f);
            glEnd();

            OpenGL.ActiveTMUs = tmu_count;
            Textures[0]->OverrideAspect(false);
            LOGD(LFB, "fbo draw texture shader disable shader.\n");
            OGLShaders_Disable();
        }
        else
        {
            LOGD(LFB, "fbo draw texture ffp disable shader.\n");
            OGLShaders_Disable();

            //always set custom projection matrix, ignoring the glide pipeline settings(clip or window coords)
            SetupProjection();

            glMatrixMode(GL_TEXTURE);
            glLoadIdentity();
            glScalef(invw, invh, 1.0f);
            glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );

            glBegin( GL_QUADS );
                glColor3f( 1.0f, 1.0f, 1.0f );
                glTexCoord2f( mins, mint );
                glVertex2f( minx, miny );

                glTexCoord2f(maxs, mint );
                glVertex2f( maxx, miny );

                glTexCoord2f( maxs, maxt );
                glVertex2f( maxx, maxy );

                glTexCoord2f( mins, maxt );
                glVertex2f( minx, maxy );
            glEnd( );
        }
    }

    inline bool MSAA_Enabled() {return !!m_MSAAFBO;}

    void Init()
    {
        //pre-converted floats
        GlideWindowWidthF = Glide.WindowWidth;
        GlideWindowHeightF = Glide.WindowHeight;
        GlideWindowWidthD = GlideWindowWidthF;
        GlideWindowHeightD = GlideWindowHeightF;

        OpenGLViewOffsetX = OpenGL.ViewOffsetX;
        OpenGLViewOffsetY = OpenGL.ViewOffsetY;
        OpenGLViewWidth = OpenGL.ViewWidth;
        OpenGLViewHeight = OpenGL.ViewHeight;
        OpenGLViewMaxX = OpenGLViewOffsetX + OpenGLViewWidth;
        OpenGLViewMaxY = OpenGLViewOffsetY + OpenGLViewHeight;

        //sizes
        TextureWidth = OpenGL.WindowWidth;
        TextureHeight = OpenGL.WindowHeight;
        ReadTexWidth = Glide.WindowWidth;
        ReadTexHeight = Glide.WindowHeight;
        DepthTransferTexWidth = OpenGL.ViewWidth;
        DepthTransferTexHeight = OpenGL.ViewHeight;

        //handling NPOT. if npot not present, use GL_TEXTURE_RECTANGLE_ARB? needs defines in shader to switch sampling
        if(!GLExt._GL_ARB_texture_non_power_of_two)
        {
            TextureWidth = 2 << int_log2(TextureWidth);
            TextureHeight = 2 << int_log2(TextureHeight);
            ReadTexWidth = 2 << int_log2(ReadTexWidth);
            ReadTexHeight = 2 << int_log2(ReadTexHeight);
            DepthTransferTexWidth = 2 << int_log2(DepthTransferTexWidth);
            DepthTransferTexHeight = 2 << int_log2(DepthTransferTexHeight);
        }

        InvTexWidth = 1.0f / (float)TextureWidth;
        InvTexHeight = 1.0f / (float)TextureHeight;
        InvReadTexWidth = 1.0f / (float)ReadTexWidth;
        InvReadTexHeight = 1.0f / (float)ReadTexHeight;
        InvDepthTransferTexWidth = 1.0f / (float)DepthTransferTexWidth;
        InvDepthTransferTexHeight = 1.0f / (float)DepthTransferTexHeight;
        
        TextureType565 = (Glide.State.ColorFormat == GR_COLORFORMAT_ARGB || Glide.State.ColorFormat == GR_COLORFORMAT_RGBA) 
            ? GL_UNSIGNED_SHORT_5_6_5 : GL_UNSIGNED_SHORT_5_6_5_REV;
        LOGD(LFB, "FBO tex w=%d,h=%d, read tex w=%d,h=%d, fmt565=%s\n", TextureWidth, TextureHeight, ReadTexWidth, ReadTexHeight, 
            TextureType565 == GL_UNSIGNED_SHORT_5_6_5 ? "R5G6B5" : "B5G6R5_REV");

        glGenTextures(1, &ReadTexture565);
        glBindTexture( GL_TEXTURE_2D, ReadTexture565 );
        glTexImage2D( GL_TEXTURE_2D, 0, GL_RGB, ReadTexWidth, ReadTexHeight, 0, GL_RGB, TextureType565, NULL );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

        glGenTextures(1, &ReadTextureDepth);
        glBindTexture( GL_TEXTURE_2D, ReadTextureDepth );
        //TODO: GL_RED may not supported on legacy HW.
        glTexImage2D( GL_TEXTURE_2D, 0, GL_RED, ReadTexWidth, ReadTexHeight, 0, GL_RED, GL_UNSIGNED_SHORT, NULL );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

        GLenum internalFmtColor = GL_RGBA;
        GLenum FmtColor = GL_RGBA;
        GLenum typeColor = GL_UNSIGNED_BYTE;

        GLenum internalFmtDepth = GLExt._GL_EXT_packed_depth_stencil ? GL_DEPTH_STENCIL_EXT : GL_DEPTH_COMPONENT32_ARB;
        GLenum FmtDepth = GLExt._GL_EXT_packed_depth_stencil ? GL_DEPTH_STENCIL_EXT : GL_DEPTH_COMPONENT;
        GLenum typeDepth = GLExt._GL_EXT_packed_depth_stencil ? GL_UNSIGNED_INT_24_8_EXT : GL_UNSIGNED_INT;
        
        //always use 32bit color for alpha buffering
        //also need to keep original color for dither
        #if !OG_DITHER_16BIT
        if(Glide.ColorBits != 32)
        {
            FmtColor = internalFmtColor = GL_RGB;
            typeColor = TextureType565;
            internalFmtDepth = GL_DEPTH_COMPONENT16_ARB;
            FmtDepth = GL_DEPTH_COMPONENT;
            typeDepth = GL_UNSIGNED_SHORT;
        }
        #endif

        glGenTextures(1, &ColorTexture);
        glBindTexture(GL_TEXTURE_2D, ColorTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, internalFmtColor, TextureWidth, TextureHeight, 0, FmtColor, typeColor, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        LOGD(INIT, "FBO depth texture supported: %d, format=%s\n", GLExt._GL_ARB_depth_texture, 
            internalFmtDepth==GL_DEPTH_STENCIL_EXT ? "D24S8": (internalFmtDepth==GL_DEPTH_COMPONENT32_ARB ? "D32" : "D16"));
        DepthTexture = 0;
        if(GLExt._GL_ARB_depth_texture)
        {
            glGenTextures(1, &DepthTexture);
            glBindTexture(GL_TEXTURE_2D, DepthTexture);
            glTexImage2D(GL_TEXTURE_2D, 0, internalFmtDepth, TextureWidth, TextureHeight, 0, FmtDepth, typeDepth, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        }

        int AA = CFG_GetInt("render.AA");
        if(AA == 1) //linear for FXAA
        {
            glBindTexture(GL_TEXTURE_2D, ColorTexture);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glBindTexture(GL_TEXTURE_2D, 0);
        }

        LOGD(LFB, "FBO init textures: %d %d %d %d\n", ColorTexture, DepthTexture, ReadTexture565, ReadTextureDepth);
        glBindTexture(GL_TEXTURE_2D, 0);

        if(!GLExt._GL_EXT_framebuffer_object)
            return;

        p_glGenFramebuffersEXT(1, &m_FBO);
        p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_FBO); 
        p_glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, ColorTexture, 0);
        if(DepthTexture)
            p_glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_TEXTURE_2D, DepthTexture, 0);
        else
        {
            p_glGenRenderbuffersEXT(1, &m_DepthRenderBuffer);
            p_glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_DepthRenderBuffer);
            p_glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, internalFmtDepth, TextureWidth, TextureHeight);
            p_glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_DepthRenderBuffer);
        }

        p_glGenFramebuffersEXT(1, &m_ReadColorFBO);
        p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_ReadColorFBO);
        p_glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, ReadTexture565, 0);

        p_glGenFramebuffersEXT(1, &m_ReadDepthFBO);
        p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_ReadDepthFBO);
            p_glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, ReadTextureDepth, 0);

        m_DepthTransfer = NULL;
        m_DepthTransferTexture = 0;

        if(AA > 1 && GLExt.MSAA_Available)
        {
            p_glGenFramebuffersEXT(1, &m_MSAAFBO);
            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_MSAAFBO);
            p_glGenRenderbuffersEXT(1, &m_MSAAColor);
            p_glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_MSAAColor);
            p_glRenderbufferStorageMultisampleEXT(GL_RENDERBUFFER, AA, internalFmtColor, TextureWidth, TextureHeight);
            p_glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_RENDERBUFFER, m_MSAAColor);

            p_glGenRenderbuffersEXT(1, &m_MSAADepth);
            p_glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_MSAADepth);
            p_glRenderbufferStorageMultisampleEXT(GL_RENDERBUFFER, AA, internalFmtDepth, TextureWidth, TextureHeight);
            p_glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_MSAADepth);
            LOGD(LFB, "MSAA samples: %d, fbo=%d\n", AA, m_MSAAFBO);
            m_MSAA = AA;
        }
        else
        {
            m_MSAA = 0;
            m_MSAAFBO = 0;
            m_MSAAColor = 0;
            m_MSAADepth = 0;
        }

        p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

        GLint mode = GL_BACK;
        glGetIntegerv(GL_DRAW_BUFFER, &mode);
        LOGD(LFB, "FBO 0 default draw buffer: %x\n", mode);
        DrawBuffer(mode, true);
    }

    void Close()
    {
        LOGD(LFB, "FBO close\n");

        if(GLExt._GL_EXT_framebuffer_object)
            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

        if(m_FBO)
        {
            p_glDeleteFramebuffersEXT(1, &m_FBO);
            m_FBO = 0;
        }

        if(m_ReadColorFBO)
        {
            p_glDeleteFramebuffersEXT(1, &m_ReadColorFBO);
            m_ReadColorFBO = 0;
        }

        if(m_ReadDepthFBO)
        {
            p_glDeleteFramebuffersEXT(1, &m_ReadDepthFBO);
            m_ReadDepthFBO = 0;
        }
       
        if(ColorTexture)
        {
            glDeleteTextures(1, &ColorTexture);
            ColorTexture = 0;
        }
        
        if(DepthTexture)
        {
            glDeleteTextures(1, &DepthTexture);
            DepthTexture = 0;
        }

        if(m_DepthRenderBuffer)
        {
            p_glDeleteRenderbuffersEXT(1, &m_DepthRenderBuffer);
            m_DepthRenderBuffer = 0;
        }

        if(ReadTexture565)
        {
            glDeleteTextures(1, &ReadTexture565);
            ReadTexture565 = 0;
        }
        
        if(ReadTextureDepth)
        {
            glDeleteTextures(1, &ReadTextureDepth);
            ReadTextureDepth = 0;
        }

        if(m_DepthTransfer)
        {
            delete [] m_DepthTransfer;
            m_DepthTransfer = NULL;
        }

        if(m_DepthTransferTexture)
        {
            glDeleteTextures(1, &m_DepthTransferTexture);
            m_DepthTransferTexture = 0;
        }

        if(m_MSAAFBO)
        {
            p_glDeleteFramebuffersEXT(1, &m_MSAAFBO);
            m_MSAAFBO = 0;
        }

        if(m_MSAAColor)
        {
            p_glDeleteRenderbuffersEXT(1, &m_MSAAColor);
            m_MSAAColor = 0;
        }

        if(m_MSAADepth)
        {
            p_glDeleteRenderbuffersEXT(1, &m_MSAADepth);
            m_MSAADepth = 0;
        }

        LOGD(LFB, "FBO close done\n");
    }

    void DrawBuffer(GLenum mode, bool force = false)
    {
        if(!GLExt._GL_EXT_framebuffer_object)
        {
            glDrawBuffer(mode);
            return;
        }

        if(m_DrawBufferMode == mode && !force)
        {
            LOGD(LFB, "fbo draw buffer skip: %x\n", mode);
            return;
        }

        LOGD(LFB, "fbo DrawBuffer: %x\n", mode);

        p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
        glDrawBuffer(mode);
        m_DrawBufferMode = mode;

        if(mode == GL_BACK && m_FBO)
        {
            GLuint fbo = m_MSAAFBO ? m_MSAAFBO : m_FBO;
            LOGD(LFB, "fbo bind: %d\n", fbo);
            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo); 
            glDrawBuffer(GL_COLOR_ATTACHMENT0_EXT); //default

            //DrawBuffer is called to sync fbo states between contextswitching.
            if(fbo == m_MSAAFBO)
            {
                //glEnable(GL_MULTISAMPLE); //enabled by default.

                //Note: A2C cannot completely work becase 1.chromakey is discarded in shader without alpha, except for fixed function pipeline.
                //2.some client may output alpha=0 (through alpha combine) while alpha test and blend is disabled, resulting a 0 coverage.
                //To make A2C work, we need 1.alter the alpha output in shaders.2.use alapha test for chromakey for shader.
                glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE_ARB);
                glEnable(GL_SAMPLE_ALPHA_TO_ONE_ARB);
                LOGD(LFB, "fbo msaa enable A2C\n");
            }
        }
    }

    void ReadFrameBuffer(GLenum frontback, bool depth, bool flip)
    {
        if(GLExt._GL_EXT_framebuffer_object)
        {
            GLint prev = 0;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &prev);

            //special case for non-depth texture, there's no way to copy depth to color, do it manually (less efficient)
            if(depth && !DepthTexture)
            {
                assert(m_DepthRenderBuffer);
                EnsureDepthTransferData();

                ResolveMSAA();

                //download to system memory
                p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_FBO);
                glReadPixels(OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, m_DepthTransfer);
                //upload to texture
                glBindTexture(GL_TEXTURE_2D, m_DepthTransferTexture);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, OpenGL.ViewWidth, OpenGL.ViewHeight, GL_RED, GL_UNSIGNED_SHORT, m_DepthTransfer);
                //scale to target
                p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_ReadDepthFBO);
                OGLFBO::DrawTexture(0, 0, OpenGLViewWidth, OpenGLViewHeight, InvDepthTransferTexWidth, InvDepthTransferTexHeight, false, flip, NULL);
            }
            else
            {
                if(frontback == GL_FRONT && !depth)
                {
                    p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
                    glReadBuffer( frontback );
                    glBindTexture(GL_TEXTURE_2D, depth ? DepthTexture : ColorTexture);
                    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight);
                }
                else
                    ResolveMSAA();

                p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, depth ? m_ReadDepthFBO : m_ReadColorFBO);
                glBindTexture(GL_TEXTURE_2D, depth ? DepthTexture : ColorTexture);
                //TODO: need a special shader to downscale depth, or convert to linear depth before scale
                OGLFBO::DrawTexture(OpenGLViewOffsetX, OpenGLViewOffsetY, OpenGLViewMaxX, OpenGLViewMaxY, InvTexWidth, InvTexHeight, false, flip, NULL);
            }

            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, prev);
        }
        else
        {
            //scale and fmt convert the GL frame buffer to texture.
            //this is slow compared to using FBO, but should be still faster than CPU.
            //lock depth for read UNTESTED.

            //special case for non-depth texture
            if(depth && !DepthTexture)
            {
                EnsureDepthTransferData();
                //download to system memory
                glReadPixels(OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, m_DepthTransfer);
                //upload to texture
                glBindTexture(GL_TEXTURE_2D, m_DepthTransferTexture);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, OpenGL.ViewWidth, OpenGL.ViewHeight, GL_RED, GL_UNSIGNED_SHORT, m_DepthTransfer);
                //scale
                glDrawBuffer(GL_AUX0);
                OGLFBO::DrawTexture(0, 0, OpenGLViewWidth, OpenGLViewHeight, InvDepthTransferTexWidth, InvDepthTransferTexHeight, false, flip, NULL);
            }
            else
            {
                //copy
                glReadBuffer( frontback );
                glBindTexture(GL_TEXTURE_2D, depth ? DepthTexture : ColorTexture);
                glCopyTexSubImage2D(GL_TEXTURE_2D, 0, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight);
                // LOGD(LFB, "error=%x vx=%d vy=%d vw=%d vh=%d tw=%d th=%d\n", glGetError(), OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight, TextureWidth, TextureHeight);

                //scale
                glDrawBuffer(GL_AUX0);
                OGLFBO::DrawTexture(OpenGLViewOffsetX, OpenGLViewOffsetY, OpenGLViewMaxX, OpenGLViewMaxY, InvTexWidth, InvTexHeight, false, flip, NULL);
            }

            //copy
            glBindTexture(GL_TEXTURE_2D, depth ? ReadTextureDepth : ReadTexture565);
            glReadBuffer(GL_AUX0);
            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight);                
        }
    }

    void FinalizeFrame(GLProgram* program)
    {
        if(GLExt._GL_EXT_framebuffer_object)
        {
            GLint prev = 0;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &prev);
            //on some rare cases, some client may occasionally switch to frontbuffer before swapbuffer(),
            //need switch to backbuffer and blit, then restore to frontbuffer
            //or we can: blit to frontbuffer directly, and skip swapbuffer() if current draws to front - which might be a little bit faster, but make swapbuffer()'s behavior weird.
            LOGD(LFB, "FBO FinalizeFrame: fbo texture to %s. fbo=%d, %d %d\n", (m_DrawBufferMode==GL_BACK?"backbuffer":"frontbuffer"),  prev, m_FBO, m_MSAAFBO);
            //assert(prev == m_FBO || prev == m_MSAAFBO);
            ResolveMSAA();
            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
            if(m_DrawBufferMode != GL_BACK)
                glDrawBuffer(GL_BACK);

            glBindTexture(GL_TEXTURE_2D, ColorTexture);
            OGLFBO::DrawTexture(OpenGLViewOffsetX, OpenGLViewOffsetY, OpenGLViewMaxX, OpenGLViewMaxY, InvTexWidth, InvTexHeight, true, false, program);

            if(m_DrawBufferMode != GL_BACK)
                glDrawBuffer(m_DrawBufferMode);
            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, prev);
        }
        else
        {
            //glReadBuffer(m_DrawBufferMode); //same as using FBO
            glReadBuffer(GL_BACK);
            glBindTexture(GL_TEXTURE_2D, ColorTexture);
            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight);
            LOGD(LFB, "FBO FinalizeFrame glCopyTexSubImage2D error=%x. %d %d %d %d %d %d %x\n", glGetError(), OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, 
                OpenGL.ViewWidth, OpenGL.ViewHeight, TextureWidth, TextureHeight, program);
            //glBindTexture(GL_TEXTURE_2D, OGLFbo.ReadTexture565); //debug test
            glDrawBuffer(GL_BACK);
            OGLFBO::DrawTexture(0, 0, OpenGLViewWidth, OpenGLViewHeight, InvTexWidth, InvTexHeight, true, false, program);
            glDrawBuffer(m_DrawBufferMode);
        }
    }

    //type & dimensions
    GLenum TextureType565;
    GLuint TextureWidth;
    GLuint TextureHeight;
    FxU32 ReadTexWidth;
    FxU32 ReadTexHeight;

    //pre-convereted float dimensions
    float OpenGLViewOffsetX;
    float OpenGLViewOffsetY;
    float OpenGLViewWidth;
    float OpenGLViewHeight;
    float OpenGLViewMaxX;
    float OpenGLViewMaxY;
    float InvTexWidth;
    float InvTexHeight;
    float InvReadTexWidth;
    float InvReadTexHeight;
    static float GlideWindowWidthF;
    static float GlideWindowHeightF;
    static double GlideWindowWidthD;
    static double GlideWindowHeightD;

    //objects
    GLuint ReadTexture565;
    GLuint ReadTextureDepth;
    GLuint ColorTexture;
    GLuint DepthTexture;
private:
    //private objects
    GLuint m_FBO;
    GLuint m_ReadColorFBO;
    GLuint m_ReadDepthFBO;
    GLuint m_DepthRenderBuffer;

    GLenum m_DrawBufferMode;

    //MSAA
    GLuint m_MSAAFBO;
    GLuint m_MSAAColor;
    GLuint m_MSAADepth;
    int m_MSAA;
    void ResolveMSAA()
    {
        if(m_MSAAFBO)
        {
            LOGD(LFB, "MSAA resolve\n");
            p_glBindFramebufferEXT(GL_READ_FRAMEBUFFER_EXT, m_MSAAFBO);
            p_glBindFramebufferEXT(GL_DRAW_FRAMEBUFFER, m_FBO);
            p_glBlitFramebufferEXT(OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewOffsetX+OpenGL.ViewWidth, OpenGL.ViewOffsetY+OpenGL.ViewHeight,
                OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewOffsetX+OpenGL.ViewWidth, OpenGL.ViewOffsetY+OpenGL.ViewHeight, GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT, GL_NEAREST);
        }
    }

    //depth workarounds, lazy init
    unsigned short* m_DepthTransfer;
    GLuint m_DepthTransferTexture;
    FxU32 DepthTransferTexWidth;
    FxU32 DepthTransferTexHeight;
    float InvDepthTransferTexWidth;
    float InvDepthTransferTexHeight;
    void EnsureDepthTransferData()
    {
        if(!m_DepthTransfer)
            m_DepthTransfer = new unsigned short[OpenGL.ViewWidth*OpenGL.ViewHeight];
        if(!m_DepthTransferTexture)
        {
            glGenTextures(1, &m_DepthTransferTexture);
            glBindTexture(GL_TEXTURE_2D, m_DepthTransferTexture);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, DepthTransferTexWidth, DepthTransferTexHeight, 0, GL_RED, GL_UNSIGNED_SHORT, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        }
    }
};

extern OGLFBO OGLFbo;


#endif //__OGLFBO_H__