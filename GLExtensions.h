//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                 OpenGL Extensions Header
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#ifndef __GLEXTENSIONS__
#define __GLEXTENSIONS__

#include "sdk2_3dfx.h"
#include "sdk2_glide.h"
#include <GL/gl.h>

#ifdef _MSC_VER
#include "glext.h"
#else
#ifndef GL_GLEXT_VERSION
#include <GL/glext.h>
#endif
#endif

#ifdef __linux__
#include <GL/glx.h>
#endif


struct GLExtensions
{
    int     OGLVersion;
    int     MultiTexCount; //make it self contained
    bool    ShaderEnabled;
    bool    MSAA_Available;
    bool    MMXEnable;

    #define GLEXT_REF(n, r, t, d) FxBool _##n; //need a prefix to avoid conflict with GLEXT defined macros
    #include "glext_list.h"
    #undef GLEXT_REF
};

//GL extension from GL, but a little of them may be turned off by configs
extern GLExtensions         GLExt;

void GLEXT_Init();

// Extensions Functions Declarations
// This cannot have the same name as the prototype functions
// in glext.h, else compiler complains about object being
// redeclared as different type of symbol (func->variable).
extern PFNGLCLIENTACTIVETEXTUREARBPROC          p_glClientActiveTexture;
extern PFNGLMULTITEXCOORD4FARBPROC              p_glMultiTexCoord4fARB;
extern PFNGLMULTITEXCOORD3FARBPROC              p_glMultiTexCoord3fARB;
extern PFNGLMULTITEXCOORD4FVARBPROC             p_glMultiTexCoord4fvARB;
extern PFNGLACTIVETEXTUREARBPROC                p_glActiveTextureARB;
extern PFNGLSECONDARYCOLOR3UBVEXTPROC           p_glSecondaryColor3ubvEXT;
extern PFNGLSECONDARYCOLOR3UBEXTPROC            p_glSecondaryColor3ubEXT;
extern PFNGLSECONDARYCOLORPOINTEREXTPROC        p_glSecondaryColorPointerEXT;
extern PFNGLFOGCOORDFEXTPROC                    p_glFogCoordfEXT;
extern PFNGLFOGCOORDPOINTEREXTPROC              p_glFogCoordPointerEXT;
extern PFNGLSECONDARYCOLOR3FVEXTPROC            p_glSecondaryColor3fvEXT;
extern PFNGLSECONDARYCOLOR3FEXTPROC             p_glSecondaryColor3fEXT;
extern PFNGLSECONDARYCOLOR3BVEXTPROC            p_glSecondaryColor3bvEXT;
extern PFNGLSECONDARYCOLOR3SVEXTPROC            p_glSecondaryColor3svEXT;
extern PFNGLSECONDARYCOLOR3USVEXTPROC           p_glSecondaryColor3usvEXT;
extern PFNGLSECONDARYCOLOR3IVEXTPROC            p_glSecondaryColor3ivEXT;

extern PFNGLCOLORTABLEEXTPROC                   p_glColorTableEXT;
extern PFNGLCOLORSUBTABLEEXTPROC                p_glColorSubTableEXT;
extern PFNGLGETCOLORTABLEEXTPROC                p_glGetColorTableEXT;
extern PFNGLGETCOLORTABLEPARAMETERIVEXTPROC     p_glGetColorTableParameterivEXT;
extern PFNGLGETCOLORTABLEPARAMETERFVEXTPROC     p_glGetColorTableParameterfvEXT;

extern PFNGLBLENDFUNCSEPARATEEXTPROC            p_glBlendFuncSeparateEXT;

typedef void (APIENTRY *PFNSETSWAPINTERVALEXT)(int);
extern PFNSETSWAPINTERVALEXT p_wglSwapIntervalEXT;

#ifdef __linux__
typedef void (*PFNGLXSWAPINTERVALEXT)(Display *dpy, GLXDrawable drawable, int interval);
extern PFNGLXSWAPINTERVALEXT p_glXSwapIntervalEXT;
#endif

extern PFNGLARRAYELEMENTEXTPROC p_glArrayElementEXT;
extern PFNGLCOLORPOINTEREXTPROC p_glColorPointerEXT;
extern PFNGLDRAWARRAYSEXTPROC p_glDrawArraysEXT;
extern PFNGLEDGEFLAGPOINTEREXTPROC p_glEdgeFlagPointerEXT;
extern PFNGLGETPOINTERVEXTPROC p_glGetPointervEXT;
extern PFNGLINDEXPOINTEREXTPROC p_glIndexPointerEXT;
extern PFNGLNORMALPOINTEREXTPROC p_glNormalPointerEXT;
extern PFNGLVERTEXPOINTEREXTPROC p_glVertexPointerEXT;
extern PFNGLTEXCOORDPOINTEREXTPROC p_glTexCoordPointerEXT;

typedef void (APIENTRY *GLDEBUGPROCARB)(GLenum source, GLenum type, 
   GLuint id, GLenum severity, GLsizei length, 
   const char* message, const void* userParam);

#ifndef DEBUG_OUTPUT_SYNCHRONOUS_ARB
#define DEBUG_OUTPUT_SYNCHRONOUS_ARB 0x8242
#endif

#ifndef DEBUG_SEVERITY_HIGH_ARB
#define DEBUG_SEVERITY_HIGH_ARB 0x9146
#endif
#ifndef DEBUG_SEVERITY_MEDIUM_ARB
#define DEBUG_SEVERITY_MEDIUM_ARB 0x9147
#endif
#ifndef DEBUG_SEVERITY_LOW_ARB
#define DEBUG_SEVERITY_LOW_ARB 0x9148
#endif

#ifndef DEBUG_SOURCE_API_ARB
#define DEBUG_SOURCE_API_ARB 0x8246
#endif
#ifndef DEBUG_SOURCE_API_ARB
#define DEBUG_SOURCE_WINDOW_SYSTEM_ARB 0x8247
#endif
#ifndef DEBUG_SOURCE_API_ARB
#define DEBUG_SOURCE_SHADER_COMPILER_ARB 0x8248
#endif
#ifndef DEBUG_SOURCE_API_ARB
#define DEBUG_SOURCE_THIRD_PARTY_ARB 0x8249
#endif
#ifndef DEBUG_SOURCE_API_ARB
#define DEBUG_SOURCE_APPLICATION_ARB 0x824A
#endif
#ifndef DEBUG_SOURCE_API_ARB
#define DEBUG_SOURCE_OTHER_ARB 0x824B
#endif

#ifndef DEBUG_TYPE_ERROR_ARB
#define DEBUG_TYPE_ERROR_ARB 0x824C
#endif
#ifndef DEBUG_TYPE_DEPRECATED_BEHAVIOR_ARB
#define DEBUG_TYPE_DEPRECATED_BEHAVIOR_ARB 0x824D
#endif
#ifndef DEBUG_TYPE_UNDEFINED_BEHAVIOR_ARB
#define DEBUG_TYPE_UNDEFINED_BEHAVIOR_ARB 0x824E
#endif
#ifndef DEBUG_TYPE_PORTABILITY_ARB
#define DEBUG_TYPE_PORTABILITY_ARB 0x824F
#endif
#ifndef DEBUG_TYPE_PERFORMANCE_ARB
#define DEBUG_TYPE_PERFORMANCE_ARB 0x8250
#endif
#ifndef DEBUG_TYPE_OTHER_ARB
#define DEBUG_TYPE_OTHER_ARB 0x8251
#endif

#ifndef WGL_CONTEXT_DEBUG_BIT_ARB
#define WGL_CONTEXT_DEBUG_BIT_ARB 0x00000001
#endif

typedef void (APIENTRY *PFNDEBUGMESSAGECALLBACKARB)(GLDEBUGPROCARB callback,
                                 const void* userParam);

extern PFNDEBUGMESSAGECALLBACKARB p_glDebugMessageCallbackARB;

typedef void (APIENTRY *PFNDEBUGMESSAGECONTROLARB)(GLenum source,
                                GLenum type,
                                GLenum severity,
                                GLsizei count,
                                const GLuint* ids,
                                GLboolean enabled);

extern PFNDEBUGMESSAGECONTROLARB p_glDebugMessageControlARB;

extern PFNGLCOMPRESSEDTEXIMAGE2DARBPROC p_glCompressedTexImage2DARB;


extern PFNGLDELETEOBJECTARBPROC p_glDeleteObjectARB;
extern PFNGLGETHANDLEARBPROC p_glGetHandleARB;
extern PFNGLDETACHOBJECTARBPROC p_glDetachObjectARB;
extern PFNGLCREATESHADEROBJECTARBPROC p_glCreateShaderObjectARB;
extern PFNGLSHADERSOURCEARBPROC p_glShaderSourceARB;
extern PFNGLCOMPILESHADERARBPROC p_glCompileshaderARB;
extern PFNGLCREATEPROGRAMOBJECTARBPROC p_glCreateProgramObjectARB;
extern PFNGLATTACHOBJECTARBPROC p_glAttachObjectARB;
extern PFNGLLINKPROGRAMARBPROC p_glLinkProgramARB;
extern PFNGLUSEPROGRAMOBJECTARBPROC p_glUseProgramObjectARB;
extern PFNGLVALIDATEPROGRAMARBPROC p_glValidateProgramARB;
extern PFNGLUNIFORM1IARBPROC p_glUniform1iARB;
extern PFNGLUNIFORM4FARBPROC p_glUniform4fARB;
extern PFNGLUNIFORM4FVARBPROC p_glUniform4fvARB;
extern PFNGLUNIFORM1FVARBPROC p_glUniform1fvARB;
extern PFNGLGETUNIFORMLOCATIONARBPROC p_glGetUniformLocationARB;
extern PFNGLGETINFOLOGARBPROC p_glGetInfoLogARB;
extern PFNGLVERTEXATTRIBPOINTERARBPROC p_glVertexAttribPointerARB;
extern PFNGLENABLEVERTEXATTRIBARRAYARBPROC p_glEnableVertexAttribArrayARB;
extern PFNGLDISABLEVERTEXATTRIBARRAYARBPROC p_glDisableVertexAttribArrayARB;
extern PFNGLBINDATTRIBLOCATIONARBPROC p_glBindAttribLocationARB;
extern PFNGLVERTEXATTRIB1FPROC p_glVertexAttrib1fARB;
extern PFNGLVERTEXATTRIB2FPROC p_glVertexAttrib2fARB;
extern PFNGLVERTEXATTRIB3FPROC p_glVertexAttrib3fARB;
extern PFNGLVERTEXATTRIB4FPROC p_glVertexAttrib4fARB;
extern PFNGLVERTEXATTRIB4NUBPROC p_glVertexAttrib4NubARB;

extern PFNGLGENFRAMEBUFFERSEXTPROC p_glGenFramebuffersEXT;
extern PFNGLDELETEFRAMEBUFFERSEXTPROC p_glDeleteFramebuffersEXT;
extern PFNGLBINDFRAMEBUFFEREXTPROC p_glBindFramebufferEXT;
extern PFNGLFRAMEBUFFERTEXTURE2DEXTPROC p_glFramebufferTexture2DEXT;
extern PFNGLGENRENDERBUFFERSEXTPROC p_glGenRenderbuffersEXT;
extern PFNGLDELETERENDERBUFFERSEXTPROC p_glDeleteRenderbuffersEXT;
extern PFNGLBINDRENDERBUFFEREXTPROC p_glBindRenderbufferEXT;
extern PFNGLRENDERBUFFERSTORAGEEXTPROC p_glRenderbufferStorageEXT;
extern PFNGLFRAMEBUFFERRENDERBUFFEREXTPROC p_glFramebufferRenderbufferEXT;

extern PFNGLGENSAMPLERSPROC p_glGenSamplers;
extern PFNGLDELETESAMPLERSPROC p_glDeleteSamplers;
extern PFNGLBINDSAMPLERPROC p_glBindSampler;
extern PFNGLSAMPLERPARAMETERIPROC p_glSamplerParameteri;

extern PFNGLRENDERBUFFERSTORAGEMULTISAMPLEEXTPROC p_glRenderbufferStorageMultisampleEXT;

extern PFNGLBLITFRAMEBUFFEREXTPROC p_glBlitFramebufferEXT;

void APIENTRY DummyV( const void *a );

#endif
