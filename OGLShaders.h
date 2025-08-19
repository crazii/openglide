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

#ifndef __OGLSHADERS_H__
#define __OGLSHADERS_H__
#include "GLExtensions.h"

#ifdef GLIDE3
#define SHADER3_ATTRIB_XY 0
#define SHADER3_ATTRIB_Z 1
#define SHADER3_ATTRIB_W 2
#define SHADER3_ATTRIB_Q 3
#define SHADER3_ATTRIB_PARGB 4
#define SHADER3_ATTRIB_RGB 5
#define SHADER3_ATTRIB_A 6
#define SHADER3_ATTRIB_ST0 7
#define SHADER3_ATTRIB_ST1 8
#define SHADER3_ATTRIB_ST2 9
#define SHADER3_ATTRIB_ST3 10
#define SHADER3_ATTRIB_Q0 11
#define SHADER3_ATTRIB_Q1 12
#define SHADER3_ATTRIB_Q2 13
#define SHADER3_ATTRIB_Q3 14
#define SHADER3_ATTRIB_FOGEXT 15
#endif

//glide2x
#define SHADER2_ATTRIB_XYZ 0
#define SHADER2_ATTRIB_RGB 1
#define SHADER2_ATTRIB_OOZ_A_OOW 2
#define SHADER2_ATTRIB_ST0 3
#define SHADER2_ATTRIB_ST1 4
#define SHADER2_ATTRIB_Q0 5
#define SHADER2_ATTRIB_Q1 6

enum SHADER_UNIFORMS
{
    SU_CONST_COLOR = 0,
    SU_ST_W_DIFF,
    SU_ZBUFFER_MODE,
    SU_VIEWPORT,
    SU_FOG,
    SU_FOGCOLOR,
    SU_FOGTABLE,
    SU_TEXCOMBINE,
    SU_COLORCOMBINE,
    SU_ALPHACOMBINE,
    SU_CHROMAKEY,
    SU_CHROMAKEYVALUE,
    SU_GAMMA,
#ifdef GLIDE3
    SU_VERTEX_LAYOUT,
    SU_COORD_SPACE,
#endif

    SU_COUNT,
};
static_assert(SU_COUNT <= 24);

struct GLProgram
{
    GLProgram() {Handle = 0;}

    GLhandleARB Handle;
    int id; //debug id
    FxBool External;
    FxBool WindowCoords; //always use window coords
    FxBool FogEnabled;
    FxBool ChromaKeyEnabled;

    GLint ActiveTMU;
    int UniformMask;
    int UniformDirtyMask;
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
    GLint CInvert;
    GLint AInvert;
    GLint ChromaKey;
    GLint Gamma;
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

struct OGLShader_ExtInfo
{
    int texCount;
    bool fog;
    bool chromakey;
    bool fxaa;
    bool windowcoords;
};

bool OGLShader_GenPrograms(GLProgram* programs[], OGLShader_ExtInfo* info, int count, int maxTexCount);
void OGLShader_Apply(GLProgram* prog);

#endif //__OGLSHADERS_H__
