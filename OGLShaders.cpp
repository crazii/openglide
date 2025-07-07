#include "OGLShaders.h"
#include "OpenGlide.h"
#include "GLExtension.h"

void OGLShaders_Init()
{
    if(GLExt._GL_ARB_shader_objects && GLExt.GL_ARB_vertex_shader && GLExt.GL_ARB_fragment_shader)
        OpenGL.ShaderSupported = true;

    if(!OpenGL.ShaderSupported)
        return;

    
}

void OGLShaders_Close()
{

}

void OGLShaders_Apply()
{

}
