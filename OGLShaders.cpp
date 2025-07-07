#include "OGLShaders.h"
#include "OpenGlide.h"
#include "GLExtension.h"

#ifdef GLIDE3
#define PROGRAM_COUNT 5
#else
#define PROGRAM_COUNT 3 // 0: no tex, 1: TMU1, 2: TMU2
#endif

const char uniforms[] =
"#if TMU >= 1 \n"
"uniform vec4 stwdiff1; \n"
"uniform sampler2D tex1; \n"
"#if TMU >= 2 \n"
"uniform vec4 stwdiff2; \n"
"uniform sampler2D tex2; \n"
"#if TMU >= 3 \n"
"uniform vec4 stwdiff3; \n"
"uniform sampler2D tex3; \n"
"#if TMU >= 4 \n"
"uniform vec4 stwdiff4; \n"
"uniform sampler2D tex4; \n"
"#endif //TMU >= 4 \n"
"#endif //TMU >= 3 \n"
"#endif //TMU >= 2 \n"
"#endif //TMU >= 1 \n";


const char varyings[] =
"varying vec4 vcolor; \n"
"#if TMU >= 1 \n"
"varying vec4 texcoord1; \n"
"#if TMU >= 2 \n"
"varying vec4 texcoord2; \n"
"#if TMU >= 3 \n"
"varying vec4 texcoord3; \n"
"#if TMU >= 4 \n"
"varying vec4 texcoord4; \n"
"#endif //TMU >= 4 \n"
"#endif //TMU >= 3 \n"
"#endif //TMU >= 2 \n"
"#endif //TMU >= 1 \n";

const char vs2x[] =
"//#version 110 \n"
"void main() { \n"
"    vcolor = gl_Color; \n"
"    float W = 1.0f / gl_Normal.z; \n" // w=1/oow: always to perspective divide
"    gl_Position.xy = gl_Vertex.xy * W; \n"
"    gl_Position.z = gl_Normal.x * W * stwdiff1.z + 1 * stwdiff1.w; \n" /// z/w selection for depth: utilize stwdiff1.zw
"    gl_Position.w = W;"
"    vcolor.a = gl_Normal.y; \n"
"#if TMU >= 1 \n"
"    texcoord1.xy = vec4(gl_MultiTexCoord0.xy, 0, 1);  \n"
"    texcoord1.w = 1 * stwdiff1.x + stwdiff1.y * W * gl_MultiTexCoord0.z;  \n" //GR_STWHINT_W_DIFF_TMU0
"#if TMU >= 2 \n"
"    texcoord2.xy = vec4(gl_MultiTexCoord1.xy*stwdiff2.z + gl_MultiTexCoord0.xy*stwdiff2.w, 0, 1);  \n" //GR_STWHINT_ST_DIFF_TMU1
"    texcoord2.w = 1 * stwdiff2.x + stwdiff2.y * W * gl_MultiTexCoord1.z;  \n" //GR_STWHINT_W_DIFF_TMU1
"#endif //TMU >= 2\n"
"#endif \n"
"} \n";

//the fragment shader is shared by glide2x & glide3x
const char fs[] =
"//#version 110 \n"
"void main() { \n"
//"    gl_FragColor = vcolor; \n"
"#if TMU >= 1 \n"

"   #if TMU >= 2 \n"

"       #if TMU >= 3 \n"

"           #if TMU >= 4 \n"
"               vec4 other4 = texture(tex4, texcoord4.xy); \n"
                //tex combine 3
"               vec4 local3 = texture(tex3, texcoord3.xy); \n"
"               vec4 fc3 = local3*texcombine_factor3.x + other4.a*texcombine_factor3.y + local3.a*texcombine_factor3.z + 1*texcombine_factor3.w; \n"
"               vec4 coeff0_3 = fc3*texcombine_coeff3.x + texcombine_coeff3.y; \n" //a + b*fc3: 0,1,f,1-f
"               vec4 coeff1_3 = fc3*texcombine_coeff3.z + texcombine_coeff3.w; \n"
"               vec4 other3 = coeff0_3*other4 + coeff1_3*local3; \n"
                //tex combine alpha 3
"               vec4 fa3 = local3*texcombine_factor3_a.x + other4.a*texcombine_factor3_a.y + local3.a*texcombine_factor3_a.z + 1*texcombine_factor3_a.w; \n"
"               vec4 coeff0_3a = fa3*texcombine_coeff3_a.x + texcombine_coeff3_a.y; \n" //a + b*fa3: 0,1,f,1-f
"               vec4 coeff1_3a = fa3*texcombine_coeff3_a.z + texcombine_coeff3_a.w; \n"
"               other3.a = (coeff0_3a*other4 + coeff1_3a*local3).a; \n"
"           #else //TMU >= 4"
"               vec4 other3 = texture(tex3, texcoord3.xy); \n"
"           #endif //TMU >= 4 \n"

            //tex combine 2
"           vec4 local2 = texture(tex2, texcoord2); \n"
"           vec4 fc2 = local2*texcombine_factor2.x + other4.a*texcombine_factor2.y + local2.a*texcombine_factor2.z + 1*texcombine_factor2.w; \n"
"           vec4 coeff0_2 = fc3*texcombine_coeff2.x + texcombine_coeff2.y; \n"
"           vec4 coeff1_2 = fc3*texcombine_coeff2.z + texcombine_coeff2.w; \n"
"           vec4 other2 = coeff0_2*other3 + coeff1_2*local2; \n"
            //tex combine alpha 2
"           vec4 fa2 = local2*texcombine_factor2_a.x + other3.a*texcombine_factor2_a.y = local2.a*texcombine_factor2_a.z + 1*texcombine_factor2_a.w; \n"
"           vec4 coeff0_2a = fa2*texcombine_coeff2_a.x + texcombine_coeff2_a.y; \n"
"           vec4 coeff1_2a = fa2*texcombine_coeff2_a.z + texcombine_coeff2_a.w; \n"
"           other2.a = (coeff0_2a*other3 + coeff1_2a*local2).a; \n" 
"       #else //TMU >= 3 \n"
"           vec4 other2 = texture(tex2, texcoord2.xy); \n"
"       #endif //TMU >= 3 \n";

            //tex combine 1
"           vec4 local2 = texture(tex2, texcoord2.xy); \n"
"           vec4 fc1 = local2*texcombine_factor1.x + other4.a*texcombine_factor1.y + local2.a*texcombine_factor1.z + 1*texcombine_factor1.w; \n"
"           vec4 coeff0_1 = fc1*texcombine_coeff1.x + texcombine_coeff1.y; \n"
"           vec4 coeff1_1 = fc1*texcombine_coeff1.z + texcombine_coeff1.w; \n"
"           vec4 texcolor = coeff0_1*other3 + coeff1_1*local2; \n"
            //tex combine alpha 1
"           vec4 fa1 = local2*texcombine_factor1_a.x + other3.a*texcombine_factor1_a.y = local2.a*texcombine_factor1_a.z + 1*texcombine_factor1_a.w; \n"
"           vec4 coeff0_1a = fa1*texcombine_coeff1_a.x + texcombine_coeff1_a.y; \n"
"           vec4 coeff1_1a = fa1*texcombine_coeff1_a.z + texcombine_coeff1_a.w; \n"
"           texcolor.a = (coeff0_1a*other3 + coeff1_a*local2).a; \n" 
"   #else //TMU >= 2 \n"
"           vec4 texcolor = texture(tex1, texcoord1.xy); \n"
"   #endif //TMU >= 2 \n"

"#else //TMU >= 1 \n"
"       vec4 texcolor = vec4(1,1,1,0); \n"
"#endif //TMU >= 1 \n";

//color combine


"} \n";

struct GLProgram
{
    GLhandleARB Handle;
    GLint ActiveTMU;
    GLint STWDiffLoc[4];
}
programs[PROGRAM_COUNT]; //active TMUs

void OGLShaders_Init()
{
    if(GLExt._GL_ARB_shader_objects && GLExt.GL_ARB_vertex_shader && GLExt.GL_ARB_fragment_shader)
        OpenGL.ShaderSupported = true;

    if(!OpenGL.ShaderSupported)
        return;

    
    for(int i = 0; i < ARRAYSIZE(programs); ++i)
    {
        GLhandleARB p = p_glCreateProgramObjectARB();

        char buff[8192];
        char* p = buff;
        p = snprintf(p, buff-p-1, "#version 110 \n");
        p = snprintf(p, buff-p-1, "#define TMU %d \n", i);
        p = snprintf(p, buff-p-1, "%s\n", uniforms);
        p = snprintf(p, buff-p-1, "%s\n", varyings);
        p = snprintf(p, buff-p-1, "%s\n", vs2x);
        GLhandleARB vs = p_glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);
        int vslen = strlen(buff);
        p_glShaderSourceARB(vs, 1, &buff, &vslen);
        p_glCompileshaderARB(vs);
        p_glAttachObjectARB(p, vs);

        GLhandleARB fs = p_glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);
        p = buff;
        p = snprintf(p, buff-p-1, "#version 110 \n");
        p = snprintf(p, buff-p-1, "#define TMU %d \n", i);
        p = snprintf(p, buff-p-1, "%s\n", uniforms);
        p = snprintf(p, buff-p-1, "%s\n", varyings);
        p = snprintf(p, buff-p-1, "%s\n", fs);
        int fslen = strlen(buff);
        p_glShaderSourceARB(vs, 1, &buff, &fslen);
        p_glCompileshaderARB(fs);
        p_glAttachObjectARB(p, fs);

        p_glLinkProgramARB(p); //TODO: store program binary, or lazy compile (compile on use)?

        p_glDetachObjectARB(p, vs);
        p_glDetachObjectARB(p, fs);
        p_glDeleteObjectARB(vs);
        p_glDeleteObjectARB(fs);

        programs[i].Handle = p;
        programs[i].ActiveTMU = i;

        for(int j = 0; j < i; ++j)
        {
            sprintf(buff, sizeof(buff)-1, "stwdiff%d", j+1);
            programs[i].STWDiffLoc[j] = p_glGetUniformLocationARB(p, buff);
        }
    }
}

void OGLShaders_Close()
{
    if(!OpenGL.ShaderSupported)
        return;
    for(int i = 0; i < ARRAYSIZE(programs); ++i)
        p_glDeleteObjectARB(programs[i].Handle);
}

void OGLShaders_Apply()
{

}
