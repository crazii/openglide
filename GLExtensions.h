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

#ifdef _MSC_VER
#include "glext.h"
#else
#ifndef GL_GLEXT_VERSION
#include <GL/glext.h>
#endif
#endif


struct GLExtensions
{
    int     OGLVersion;
    int     MultiTexCount; //make it self contained
    bool    MMXEnable;

    #define GLEXT_REF(n, r, t, d) bool _##n; //need a prefix to avoid conflict with GLEXT defined macros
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
extern PFNGLMULTITEXCOORD4FVARBPROC             p_glMultiTexCoord4fvARB;
extern PFNGLACTIVETEXTUREARBPROC                p_glActiveTextureARB;
extern PFNGLSECONDARYCOLOR3UBVEXTPROC           p_glSecondaryColor3ubvEXT;
extern PFNGLSECONDARYCOLOR3UBEXTPROC            p_glSecondaryColor3ubEXT;
extern PFNGLSECONDARYCOLORPOINTEREXTPROC        p_glSecondaryColorPointerEXT;
extern PFNGLFOGCOORDFEXTPROC                    p_glFogCoordfEXT;
extern PFNGLFOGCOORDPOINTEREXTPROC              p_glFogCoordPointerEXT;
extern PFNGLSECONDARYCOLOR3FVEXTPROC            p_glSecondaryColor3fvEXT;
extern PFNGLSECONDARYCOLOR3FEXTPROC             p_glSecondaryColor3fEXT;

extern PFNGLCOLORTABLEEXTPROC                   p_glColorTableEXT;
extern PFNGLCOLORSUBTABLEEXTPROC                p_glColorSubTableEXT;
extern PFNGLGETCOLORTABLEEXTPROC                p_glGetColorTableEXT;
extern PFNGLGETCOLORTABLEPARAMETERIVEXTPROC     p_glGetColorTableParameterivEXT;
extern PFNGLGETCOLORTABLEPARAMETERFVEXTPROC     p_glGetColorTableParameterfvEXT;

extern PFNGLBLENDFUNCSEPARATEEXTPROC            p_glBlendFuncSeparateEXT;

typedef void (APIENTRY *PFNSETSWAPINTERVALEXT)(int);
extern PFNSETSWAPINTERVALEXT p_wglSwapIntervalEXT;

extern PFNGLARRAYELEMENTEXTPROC p_glArrayElementEXT;
extern PFNGLCOLORPOINTEREXTPROC p_glColorPointerEXT;
extern PFNGLDRAWARRAYSEXTPROC p_glDrawArraysEXT;
extern PFNGLEDGEFLAGPOINTEREXTPROC p_glEdgeFlagPointerEXT;
extern PFNGLGETPOINTERVEXTPROC p_glGetPointervEXT;
extern PFNGLINDEXPOINTEREXTPROC p_glIndexPointerEXT;
extern PFNGLNORMALPOINTEREXTPROC p_glNormalPointerEXT;
extern PFNGLVERTEXPOINTEREXTPROC p_glVertexPointerEXT;
extern PFNGLTEXCOORDPOINTEREXTPROC p_glTexCoordPointerEXT;

void APIENTRY DummyV( const void *a );

#endif
