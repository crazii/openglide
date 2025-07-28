#ifndef __OGLFBO_H__
#define __OGLFBO_H__
#include "OpenGlide.h"
#include "GLExtensions.h"
#include "OGLShaders.h"
#include "PGTexture.h"

static inline FxU32 int_log2 (FxU32 val) {
    return BSR(val-1);
}

static void FBO_DrawTexture(float mins, float mint, float maxs, float maxt, float w, float h, bool screen, bool flip, GLProgram* program)
{
    //LOGD(LFB, "fbo draw texture s=%f,%f, t=%f,%f w=%f, h=%f screen=%d flip=%d, shader=%x\n", \
        mins, maxs, mint, maxt, w, h, screen, flip, program);
        
    //Note: add half texel offset to avoid bilinear bleeding
    // mins += 0.5f; 
    // mint += 0.5f;
    // maxs -= 0.5f;
    // maxt -= 0.5f;

    glEnable(GL_TEXTURE_2D);
    glDisable( GL_BLEND );
    glDisable(GL_SCISSOR_TEST);
    glDisable( GL_ALPHA_TEST );
    glDisable( GL_DEPTH_TEST );
    glDepthMask( GL_FALSE );
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);

    //setup projection and viewport
    if(screen || program)
        grClipWindow(0, 0, Glide.WindowWidth, Glide.WindowHeight); //GL view size (screen), update SU_VIEWPORT, flip applied
    if(!screen)
        glViewport(0, 0, Glide.WindowWidth, Glide.WindowHeight); //Glide window size (offscreen, to texture or AUX)

    //reverse flip
    float minx = 0.0f, miny = !flip ? (float)Glide.WindowHeight : 0, maxx = (float)Glide.WindowWidth, maxy = !flip ? 0 : (float)Glide.WindowHeight;
    //float minx = 0.0f, miny = 0, maxx = (float)Glide.WindowWidth, maxy = (float)Glide.WindowHeight;

    if(program)
    {
        //set full screen viewport (shader SU_VIEWPORT)
        LOGD(LFB, "fbo draw texture using shader.\n");

        int tmu_count = OpenGL.ActiveTMUs;
        OpenGL.ActiveTMUs = 1;
        Textures[0]->OverrideAspect(true, 1.0f/w, 1.0f/h);
        OGLShader_Apply(program);

        GrVertex vtx[4] = 
        {
            {(float)minx,(float)miny,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, 0.0f /*ooz*/, 255.0f /*alpha*/, 1.0f /*oow*/, {mins,mint,1.0f, mins, mint, 1.0f}, /*GrTmuVertex tmuvtx*/},
            {(float)maxx,(float)miny,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, 0.0f /*ooz*/, 255.0f /*alpha*/, 1.0f /*oow*/, {maxs,mint,1.0f, maxs, mint, 1.0f}, /*GrTmuVertex tmuvtx*/},
            {(float)maxx,(float)maxy,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, 0.0f /*ooz*/, 255.0f /*alpha*/, 1.0f /*oow*/, {maxs,maxt,1.0f, maxs, maxt, 1.0f}, /*GrTmuVertex tmuvtx*/},
            {(float)minx,(float)maxy,1.0f /*xyz*/, 255.0f,255.0f,255.0f /*rgb*/, 0.0f /*ooz*/, 255.0f /*alpha*/, 1.0f /*oow*/, {mins,maxt,1.0f, mins, maxt, 1.0f}, /*GrTmuVertex tmuvtx*/},
        };

        glBegin(GL_QUADS);
        for(int i = 0; i < ARRAYSIZE(vtx); ++i)
        {
            glColor3f(vtx[i].r, vtx[i].g, vtx[i].b);
            glNormal3f(vtx[i].ooz, vtx[i].a, vtx[i].oow);
            glTexCoord3f(vtx[i].tmuvtx[0].sow, vtx[i].tmuvtx[0].tow, vtx[i].tmuvtx[0].oow);
            glVertex3f(vtx[i].x, vtx[i].y, vtx[i].z);
        }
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

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        //same flip as grClipWindow
        if ( Glide.State.OriginInformation == GR_ORIGIN_LOWER_LEFT )
            glOrtho(0, Glide.WindowWidth, 0, Glide.WindowHeight, -1, 1);
        else
            glOrtho(0, Glide.WindowWidth, Glide.WindowHeight, 0, -1, 1);

        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glScalef(1.0f/w, 1.0f/h, 1.0f);
        glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE );

        glBegin( GL_QUADS );
            glColor3f( 1.0f, 1.0f, 1.0f );
            glTexCoord2f( mins, mint );
            glVertex2f( minx, miny );

            glTexCoord2f(maxs, mint );
            glVertex2f( maxx, miny );

            glTexCoord2f( maxs, maxt );
            glVertex2f( maxx, maxy );

            glTexCoord2f( mint, maxt );
            glVertex2f( minx, maxy );
        glEnd( );
    }
}

class OGLFBO
{
public:

    void Init()
    {
        TextureWidth = OpenGL.WindowWidth;
        TextureHeight = OpenGL.WindowHeight;
        ReadTexWidth = Glide.WindowWidth;
        ReadTexHeight = Glide.WindowHeight;

        //handling NPOT
        if(!GLExt._GL_ARB_texture_non_power_of_two)
        {
            TextureWidth = 2 << int_log2(TextureWidth);
            TextureHeight = 2 << int_log2(TextureHeight);
            ReadTexWidth = 2 << int_log2(ReadTexWidth);
            ReadTexHeight = 2 << int_log2(ReadTexHeight);
        }
        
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
        glTexImage2D( GL_TEXTURE_2D, 0, GL_RED, ReadTexWidth, ReadTexHeight, 0, GL_RED, GL_UNSIGNED_SHORT, NULL );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );

        GLenum internalFmtColor = GL_RGBA;
        GLenum FmtColor = GL_RGBA;
        GLenum typeColor = GL_UNSIGNED_BYTE;

        GLenum internalFmtDepth = GLExt._GL_EXT_packed_depth_stencil ? GL_DEPTH_STENCIL_EXT : GL_DEPTH_COMPONENT32_ARB;
        GLenum FmtDepth = GLExt._GL_EXT_packed_depth_stencil ? GL_DEPTH_STENCIL_EXT : GL_DEPTH_COMPONENT;
        GLenum typeDepth = GLExt._GL_EXT_packed_depth_stencil ? GL_UNSIGNED_INT_24_8_EXT : GL_UNSIGNED_INT;
        
        if(Glide.ColorBits != 32)
        {
            FmtColor = internalFmtColor = GL_RGB;
            typeColor = TextureType565;
            internalFmtDepth = GL_DEPTH_COMPONENT16_ARB;
            FmtDepth = GL_DEPTH_COMPONENT;
            typeDepth = GL_UNSIGNED_SHORT;
        }

        glGenTextures(1, &ColorTexture);
        glBindTexture(GL_TEXTURE_2D, ColorTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, internalFmtColor, TextureWidth, TextureHeight, 0, FmtColor, typeColor, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        DepthTexture = 0;
        if(GLExt._GL_ARB_depth_texture)
        {
            glGenTextures(1, &DepthTexture);
            glBindTexture(GL_TEXTURE_2D, DepthTexture);
            glTexImage2D(GL_TEXTURE_2D, 0, internalFmtDepth, TextureWidth, TextureHeight, 0, FmtDepth, typeDepth, NULL);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        }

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
            p_glGenRenderbuffersEXT(1, &m_DepthBuffer);
            p_glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, m_DepthBuffer);
            p_glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, GL_DEPTH_COMPONENT, TextureWidth, TextureHeight);
            p_glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_DepthBuffer);
        }

        p_glGenFramebuffersEXT(1, &m_ReadColorFBO);
        p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_ReadColorFBO);
        p_glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, ReadTexture565, 0);

        p_glGenFramebuffersEXT(1, &m_ReadDepthFBO);
        p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_ReadDepthFBO);
        if(DepthTexture)
            p_glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, ReadTextureDepth, 0);
        else
            p_glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, m_DepthBuffer);

        p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

        GLint mode = GL_BACK;
        glGetIntegerv(GL_DRAW_BUFFER, &mode);
        m_DrawBuffer = -1;
        DrawBuffer(mode);
    }

    void Close()
    {
        if(GLExt._GL_EXT_framebuffer_object)
            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

        if(m_FBO)
        {
            p_glDeleteFramebuffersEXT(1, &m_FBO);
            m_FBO = 0;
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

        if(m_DepthBuffer)
        {
            p_glDeleteRenderbuffersEXT(1, &m_DepthBuffer);
            m_DepthBuffer = 0;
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
    }

    void DrawBuffer(GLenum mode)
    {
        if(!GLExt._GL_EXT_framebuffer_object)
        {
            glDrawBuffer(mode);
            return;
        }

        if(m_DrawBuffer == mode)
            return;

        if(mode == GL_FRONT)
        {
            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
            glDrawBuffer(mode);
        }
        else
        {
            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, m_FBO); 
            //glDrawBuffer(GL_COLOR_ATTACHMENT0_EXT); //default
        }
    }

    void ReadFrameBuffer(GLenum frontback, bool depth, bool flip)
    {
        if(GLExt._GL_EXT_framebuffer_object)
        {
            GLint prev = 0;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &prev);

            if(frontback == GL_FRONT)
            {
                p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
                glReadBuffer( frontback );
                glBindTexture(GL_TEXTURE_2D, depth ? DepthTexture : ColorTexture);
                glCopyTexSubImage2D(GL_TEXTURE_2D, 0, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight);
            }

            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, depth ? m_ReadDepthFBO : m_ReadColorFBO);
            glBindTexture(GL_TEXTURE_2D, depth ? DepthTexture : ColorTexture);
            FBO_DrawTexture(OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewOffsetX+OpenGL.ViewWidth, OpenGL.ViewOffsetY+OpenGL.ViewHeight, TextureWidth, TextureHeight, false, flip, NULL);

            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, prev);
        }
        else
        {
            //scale and fmt convert the GL frame buffer to texture.
            //this is slow compared to using FBO, but should be still faster than CPU.
            //lock depth for read UNTESTED.

            //copy
            glReadBuffer( frontback );
            glBindTexture(GL_TEXTURE_2D, depth ? DepthTexture : ColorTexture);

            //not working if xoffset/yoffst is non-zero, (no errors) why?
            // glCopyTexSubImage2D(GL_TEXTURE_2D, 0, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight);
            // LOGD(LFB, "error=%x vx=%d vy=%d vw=%d vh=%d tw=%d th=%d\n", glGetError(), OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight, TextureWidth, TextureHeight);
            // glDrawBuffer(GL_AUX0);
            // FBO_DrawTexture(OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewOffsetX+OpenGL.ViewWidth, OpenGL.ViewOffsetY+OpenGL.ViewHeight, TextureWidth, TextureHeight, false, flip, NULL);


            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight);

            //scale
            glDrawBuffer(GL_AUX0);
            FBO_DrawTexture(0, 0, OpenGL.ViewWidth, OpenGL.ViewHeight, TextureWidth, TextureHeight, false, flip, NULL);

            //copy
            glBindTexture(GL_TEXTURE_2D, depth ? ReadTextureDepth : ReadTexture565);
            glReadBuffer(GL_AUX0);
            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, Glide.WindowWidth, Glide.WindowHeight);                
        }
    }

    void FinalizeFrame(GLProgram* program, GLenum frontback)
    {
        if(GLExt._GL_EXT_framebuffer_object)
        {
            GLint prev = 0;
            glGetIntegerv(GL_FRAMEBUFFER_BINDING_EXT, &prev);
            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);
            glBindTexture(GL_TEXTURE_2D, ColorTexture);
            FBO_DrawTexture(OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewOffsetX+OpenGL.ViewWidth, OpenGL.ViewOffsetY+OpenGL.ViewHeight, TextureWidth, TextureHeight, true, false, program);
            p_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, prev);
        }
        else
        {
            glReadBuffer(frontback);
            glBindTexture(GL_TEXTURE_2D, ColorTexture);
            glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, OpenGL.ViewWidth, OpenGL.ViewHeight);
            LOGD(LFB, "FBO glCopyTexSubImage2D error=%x %d %d %d %d %d %d %x\n", glGetError(), OpenGL.ViewOffsetX, OpenGL.ViewOffsetY, 
                OpenGL.ViewWidth, OpenGL.ViewHeight, TextureWidth, TextureHeight, program);
            //glBindTexture(GL_TEXTURE_2D, OGLFbo.ReadTexture565); //debug test
            FBO_DrawTexture(0, 0, OpenGL.ViewWidth, OpenGL.ViewHeight, TextureWidth, TextureHeight, true, false, program);
        }
    }

    GLuint TextureWidth;
    GLuint TextureHeight;
    FxU32 ReadTexWidth;
    FxU32 ReadTexHeight;
    GLuint ReadTexture565;
    GLuint ReadTextureDepth;
    GLenum TextureType565;
    GLuint ColorTexture;
    GLuint DepthTexture;
private:
    GLuint m_FBO;
    GLuint m_ReadColorFBO;
    GLuint m_ReadDepthFBO;
    GLuint m_DepthBuffer;
    GLenum m_DrawBuffer;
};

extern OGLFBO OGLFbo;


#endif //__OGLFBO_H__