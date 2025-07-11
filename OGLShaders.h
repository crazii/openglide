#ifndef __OGLSHADERS_H__
#define __OGLSHADERS_H__

enum SHADER_UNIFORMS
{
    SU_CONST_COLOR = 0,
    SU_ST_W_DIFF,
    SU_ZBUFFER_MODE,
    SU_VIEWPORT,
    SU_FOG,
    SU_FOGTABLE,
    SU_TEXCOMBINE,
    SU_COLORCOMBINE,
    SU_ALPHACOMBINE,

    SU_COUNT,
};

void OGLShaders_Init();
void OGLShaders_Close();

void OGLShaders_UpdateUniform(SHADER_UNIFORMS su, int index = 0 /*only used form tex combine*/);

void OGLShaders_Apply();

void OGLShaders_Disable();

#endif //__OGLSHADERS_H__