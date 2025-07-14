#ifndef __OGLSHADERS_H__
#define __OGLSHADERS_H__
#include "GLExtensions.h"
#include "openglide_config.h"

#ifdef GLIDE3
#error not implemented.
#else
#define SHADER_ATTRIB_XYZ 0
#define SHADER_ATTRIB_RGB 1
#define SHADER_ATTRIB_OOZ_A_OOW 2
#define SHADER_ATTRIB_TMUVTX0 3
#define SHADER_ATTRIB_TMUVTX1 4
#endif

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

struct GLProgram
{
    GLhandleARB Handle;
    GLint ActiveTMU;
    //uniform locations
    GLint STWDiffLoc[OG_NUM_TMU];
    GLint WH[OG_NUM_TMU];
    GLint Viewport;
    GLint TexCombFactor[OG_NUM_TMU];
    GLint TexCombCoeff[OG_NUM_TMU];
    GLint TexCombAFactor[OG_NUM_TMU];
    GLint TexCombACoeff[OG_NUM_TMU];
    GLint CCombSource;
    GLint CCombFactor;
    GLint CCombCoeff;
    GLint ACombSource;
    GLint ACombFactor;
    GLint ACombCoeff;
    GLint ConstColor;
    GLint FogColor;
    GLint FogTable;
    GLint FogOption;
};

void OGLShaders_Init();
void OGLShaders_Close();

void OGLShaders_UpdateUniform(SHADER_UNIFORMS su, int index = 0 /*only used form tex combine*/);

void OGLShaders_Apply();

void OGLShaders_Disable();

//bad coupling with LFB, just keep it simple.
void OGLShader_GenLFBProgram(GLProgram* prog, GLProgram* pipeline, int texCount);
void OGLShader_ApplyLFB(GLProgram* prog, bool pipeline);

#endif //__OGLSHADERS_H__