#include "OGLShaders.h"
#include "OpenGlide.h"
#include "GLExtensions.h"
#include "PGTexture.h"
#include <stdio.h>

#ifdef GLIDE3
#define PROGRAM_COUNT 5
#include "GLRender.h"
#else
#define PROGRAM_COUNT 3 // 0: no tex, 1: TMU1, 2: TMU2
#endif

//vertex attributes have to be used for GLIDE3,
//because q(oow), z, w, a(color alpha), w[n] (texcoords) could be sepeareted streams at any offsets (defined by vertexlayout).
//if vertex attributes not used, gl_Normal, gl_SecondaryColor, gl_FogCoord could be used for q, w, a, z, and
//gl_MultiTexCoord4-7 can be used for w[n]. HOWEVER, gl_MultiTexCoord[n], gl_SecondaryColor and gl_FogCoord needs 
//extensions and may not be available.
//The best way is to use vertex attributes.

#ifdef GLIDE3
const char attributes[] =
"attribute vec2 position; \n"
"attribute float pos_z; \n"
"attribute float pos_w; \n" //clip space w
"attribute float pos_q; \n" //window space oow
"attribute vec4 pcolor; \n"
"attribute vec3 color; \n"
"attribute float color_a; \n"
"attribute vec2 st0; \n"
"attribute vec2 st1; \n"
"attribute vec2 st2; \n"
"attribute vec2 st3; \n"
"attribute float q0; \n"
"attribute float q1; \n"
"attribute float q2; \n"
"attribute float q3; \n"
"attribute float fog_ext; \n";
#else
const char attributes[] =
"attribute vec2 position; \n"
"attribute vec3 color; \n"
"attribute vec3 ooz_a_oow; \n"
"attribute vec2 st0; \n"
"attribute float q0; \n"
"attribute vec2 st1; \n"
"attribute float q1; \n";
#endif

const char uniforms[] =
"uniform vec4 stwdiff0; \n" //x: wdiff, y: z/w buffering, z: packed rgba, w: clip coords
"uniform vec4 viewport; \n" //for window coord
"#if TMU >= 1 \n"
"uniform sampler2D tex0; \n"
"uniform vec4 wh0; \n"
"#if TMU >= 2 \n"
"uniform vec4 stwdiff1; \n"
"uniform sampler2D tex1; \n"
"uniform vec4 wh1; \n"
"uniform vec4 texcombine_factor0; \n"
"uniform vec4 texcombine_coeff0; \n"
"uniform vec4 texcombine_factor0_a; \n"
"uniform vec4 texcombine_coeff0_a; \n"
"#if TMU >= 3 \n"
"uniform vec4 stwdiff2; \n"
"uniform sampler2D tex2; \n"
"uniform vec4 wh2; \n"
"uniform vec4 texcombine_factor1; \n"
"uniform vec4 texcombine_coeff1; \n"
"uniform vec4 texcombine_factor1_a; \n"
"uniform vec4 texcombine_coeff1_a; \n"
"#if TMU >= 4 \n"
"uniform vec4 stwdiff3; \n"
"uniform sampler2D tex3; \n"
"uniform vec4 wh3; \n"
"uniform vec4 texcombine_factor2; \n"
"uniform vec4 texcombine_coeff2; \n"
"uniform vec4 texcombine_factor2_a; \n"
"uniform vec4 texcombine_coeff2_a; \n"
"#endif //TMU >= 4 \n"
"#endif //TMU >= 3 \n"
"#endif //TMU >= 2 \n"
"#endif //TMU >= 1 \n"
"uniform vec4 ccombine_source; \n"
"uniform vec4 ccombine_factor; \n"
"uniform vec4 ccombine_coeff; \n"
"uniform vec4 acombine_source; \n"
"uniform vec4 acombine_factor; \n"
"uniform vec4 acombine_coeff; \n"
"uniform vec4 cinvert; \n"
"uniform vec4 ainvert; \n"
//
"uniform vec4 chromakey; \n"
"uniform vec4 gamma; \n"
"uniform vec4 const_color; \n"
"uniform vec4 fog_color; \n"
"uniform vec4 fog_option; \n"
"uniform float fog_table[64]; \n";

const char varyings[] =
"varying vec4 vcolor; \n"
"varying vec4 misc; \n" //x: z (fog z or alpha combine), y: w (fog table)
"#if TMU >= 1 \n"
"varying vec4 texcoord0; \n"
"#if TMU >= 2 \n"
"varying vec4 texcoord1; \n"
"#if TMU >= 3 \n"
"varying vec4 texcoord2; \n"
"#if TMU >= 4 \n"
"varying vec4 texcoord3; \n"
"#endif //TMU >= 4 \n"
"#endif //TMU >= 3 \n"
"#endif //TMU >= 2 \n"
"#endif //TMU >= 1 \n";

//Note: clamp is used to fix invalid vertex inputs (NaN etc.), usually unused rgba for color/alpha combine, or unused oow/tmuvtx.
//because they're not used, clients may not init them, but the shader here always use them for caclulation.
//previously witout shaders, the inavlid inputs will be skipped in CPU (i.e. color combines functions), now it has to be done in shader.
//perhaps a higher GLSL version (1.4+) may not need those clamps, if it support NaN or INF. but 1.1 is chosen for max(legacy) compatibility.
const char vs2x[] =
"//#version 110 \n"
"void main() { \n"
"    misc.x = clamp(ooz_a_oow.x * 0.0000152590219, 0.0, 1.0); \n" //iterated z
"    float oow = clamp(ooz_a_oow.z, 0.00001526, 1.0); \n" //temp oow, slightly larger than 1/65535, making W < 65535
"    misc.y = max(1.0 / oow, 2.0); \n" //for table fog
"    vcolor = clamp(vec4(color.rgb, ooz_a_oow.y), 0.0, 255.0) * 0.003921568627451; \n" // rgba/255
"    gl_Position.xy = (position.xy - 786432.0*step(4096.0, position.x) ) * viewport.xy + viewport.zw; \n"
"    gl_Position.z = mix(-2.0*oow + 1.0, (misc.x * 2.0 - 1.0), stwdiff0.y); \n" /// z/w selection for depth: utilize stwdiff0
"    gl_Position.w = 1.0; \n"
"#if TMU >= 1 \n"
"    texcoord0 = vec4(st0.xy*wh0.xy, 0.0, 1.0);  \n"
//note: it can be pre-divided by w in vs, but for glide3x clip space compatibility, the divide will be performed in fs.
"    texcoord0.w = mix(oow, q0, stwdiff0.x);  \n" //GR_STWHINT_W_DIFF_TMU0
"#if TMU >= 2 \n"
"    texcoord1 = vec4(mix(st0.xy, st1.xy, stwdiff1.y)*wh1.xy, 0.0, 1.0);  \n" //GR_STWHINT_ST_DIFF_TMU1
"    texcoord1.w = mix(oow, q1, stwdiff1.x);  \n" //GR_STWHINT_W_DIFF_TMU1
"#endif //TMU >= 2\n"
"#endif //TMU >= 1\n"
"} \n";

//stwdiff0.w for clip coords. in clip coords, xyz ranges [-w, w], color ranges [0,1], texcoords (STn,Qn) ranges [0,1],
//xy are handled by viewport on CPU side, texcoords are handled on CPU side (wh* set to 1).
const char vs3x[] =
"#line 2001 \n"
"void main() { \n"
"    misc.x = mix(pos_z * 0.000015259 * 2.0 - 1.0, pos_z, stwdiff0.w); \n" //iterated z
"    misc.y = clamp(1.0 / pos_q, 2.0, 65535.0); \n" //W
"    vcolor = mix(vec4(color.rgb, color_a) * mix(0.00392157, 1.0, stwdiff0.w), pcolor.bgra, stwdiff0.z); \n"
"    gl_Position.xy = position.xy * viewport.xy + viewport.zw; \n"
"    float w = mix(1.0, pos_w, stwdiff0.w); \n"
"    gl_Position.z = mix((-2.0*pos_q+1.0)*w, misc.x, stwdiff0.y); \n" /// z/w selection for depth: utilize stwdiff0
"    gl_Position.w = w; \n"
"#if TMU >= 1 \n"
"    texcoord0 = vec4(st0.xy*wh0.xy, 0.0, 1.0);  \n"
"    texcoord0.w = mix(pos_q, q0, stwdiff0.x);  \n" //GR_STWHINT_W_DIFF_TMU0
"#if TMU >= 2 \n"
"    texcoord1 = vec4(mix(st0.xy, st1, stwdiff1.y), 0.0, 1.0);  \n" //GR_STWHINT_ST_DIFF_TMU1
"    texcoord1.w = mix(pos_q, q1, stwdiff1.x);  \n" //GR_STWHINT_W_DIFF_TMU1
"#if TMU >= 3 \n"
"    texcoord2 = vec4(mix(texcoord1.xy, st2, stwdiff2.y), 0.0, 1.0);  \n"
"    texcoord2.w = mix(pos_q, q2, stwdiff2.x);  \n"
"#if TMU >= 4 \n"
"    texcoord3 = vec4(mix(texcoord2.xy, st3, stwdiff3.y)*wh3.xy, 0.0, 1.0);  \n"
"    texcoord3.w = mix(pos_q, q3, stwdiff3.x);  \n"
"#endif //TMU >= 4\n"
"   texcoord2.xy *= wh2.xy; \n"
"#endif //TMU >= 3\n"
"    texcoord1.xy *= wh1.xy; \n"
"#endif //TMU >= 2\n"
"#endif \n"
"} \n";

//the fragment shader is shared by glide2x & glide3x
const char fs[] =
"//#version 110 \n"
"#line 3001 \n"
"void main() { \n"
"#if TMU >= 1 \n"

"   #if TMU >= 2 \n"

"       #if TMU >= 3 \n"

"           #if TMU >= 4 \n"
"               vec4 other4 = texture2D(tex3, texcoord3.xy/texcoord3.w); \n"
                //tex combine 3
"               vec4 local3 = texture2D(tex2, texcoord2.xy/texcoord2.w); \n"
"               vec4 fc3 = local3*texcombine_factor2.x + dot(vec3(other4.a, local3.a, 1.0), texcombine_factor2.yzw); \n"
"               vec4 coeff0_3 = fc3*texcombine_coeff2.x; \n" //a + b*fc3: 0,1,f,1-f
"               vec4 coeff1_3 = fc3*texcombine_coeff2.z + texcombine_coeff2.w; \n"
"               vec4 other3 = coeff0_3*other4 + coeff1_3*local3 + texcombine_coeff2.y * local3.a; \n"
                //tex combine alpha 3
"               float fa3 = dot(vec3(local3.a, other4.a, 1.0), texcombine_factor2_a.xyz); \n"
"               float coeff0_3a = fa3*texcombine_coeff2_a.x; \n" //a + b*fa3: 0,1,f,1-f
"               float coeff1_3a = fa3*texcombine_coeff2_a.z + texcombine_coeff2_a.w; \n"
"               other3.a = coeff0_3a*other4.a + coeff1_3a*local3.a; \n"
"           #else //TMU >= 4 \n"
"               vec4 other3 = texture2D(tex2, texcoord2.xy/texcoord2.w); \n"
"           #endif //TMU >= 4 \n"
"           other3.rgb = mix(other3.rgb, 1.0-other3.rgb, cinvert[2]); \n"
"           other3.a = mix(other3.a, 1.0-other3.a, ainvert[2]); \n"

            //tex combine 2
"           vec4 local2 = texture2D(tex1, texcoord1.xy/texcoord1.w); \n"
"           vec4 fc2 = local2*texcombine_factor1.x + dot(vec3(other3.a, local2.a, 1.0), texcombine_factor1.yzw); \n"
"           vec4 coeff0_2 = fc2*texcombine_coeff1.x; \n"
"           vec4 coeff1_2 = fc2*texcombine_coeff1.z + texcombine_coeff1.w + texcombine_coeff1.y * local2.a; \n"
"           vec4 other2 = coeff0_2*other3 + coeff1_2*local2; \n"
            //tex combine alpha 2
"           float fa2 = dot(vec3(local2.a, other3.a, 1.0), texcombine_factor1_a.xyz); \n"
"           float coeff0_2a = fa2*texcombine_coeff1_a.x; \n"
"           float coeff1_2a = fa2*texcombine_coeff1_a.z + texcombine_coeff1_a.w; \n"
"           other2.a = coeff0_2a*other3.a + coeff1_2a*local2.a; \n" 
"       #else //TMU >= 3 \n"
"           vec4 other2 = texture2D(tex1, texcoord1.xy/texcoord1.w); \n"
"       #endif //TMU >= 3 \n"
"           other2.rgb = mix(other2.rgb, 1.0-other2.rgb, cinvert[1]); \n"
"           other2.a = mix(other2.a, 1.0-other2.a, ainvert[1]); \n"

            //tex combine 1
"           vec4 local1 = texture2D(tex0, texcoord0.xy/texcoord0.w); \n"
"           vec4 fc1 = local1*texcombine_factor0.x + dot(vec3(other2.a, local1.a, 1.0), texcombine_factor0.yzw); \n"
"           vec4 coeff0_1 = fc1*texcombine_coeff0.x; \n"
"           vec4 coeff1_1 = fc1*texcombine_coeff0.z + texcombine_coeff0.w; \n"
"           vec4 texcolor = coeff0_1*other2 + coeff1_1*local1 + texcombine_coeff0.y * local1.a; \n"
            //tex combine alpha 1
"           float fa1 = dot(vec3(local1.a, other2.a, 1.0), texcombine_factor0_a.xyz); \n"
"           float coeff0_1a = fa1*texcombine_coeff0_a.x; \n"
"           float coeff1_1a = fa1*texcombine_coeff0_a.z + texcombine_coeff0_a.w; \n"
"           texcolor.a = coeff0_1a*other2.a + coeff1_1a*local1.a; \n" 
"   #else //TMU >= 2 \n"
"           vec4 texcolor = texture2D(tex0, texcoord0.xy/texcoord0.w); \n"
"   #endif //TMU >= 2 \n"

"#else //TMU >= 1 \n"
"       vec4 texcolor = vec4(1.0,1.0,1.0,1.0); \n"
"#endif //TMU >= 1 \n"
"       texcolor.rgb = mix(texcolor.rgb, 1.0-texcolor.rgb, cinvert[0]); \n"
"       texcolor.a = mix(texcolor.a, 1.0-texcolor.a, ainvert[0]); \n"

//TODO: chroma key. chroma keying is before color combine.
//openglide set chromakey in texture, for tabled textures. is it enough?

//color combine
"   #line 4001 \n"
"   vec4 clocal = mix(vcolor, const_color, ccombine_source.x); \n"
"   vec4 cother = mix(vcolor, const_color, ccombine_source.y); \n"
"#if TMU >= 1 \n"
"    cother = mix(cother, texcolor, ccombine_source.z); \n"
"#endif \n"

#if 0
//chroma key is compared with "other". TODO: use defines and shader variations, if+discard is unfriendly to shader performance.
"   float diff = dot(abs(cother-chromakey), vec4(1.0,1.0,1.0,1.0)); \n"
"   if( dif <= 0.001) \n"
"       discard;"
#endif

"   vec4 cfactor = clocal*ccombine_factor.x + ccombine_source.w  + dot(vec3(cother.a, clocal.a, texcolor.a), ccombine_factor.yzw); \n"

"   vec4 coeff0_c = cfactor*ccombine_coeff.x; \n"
"   vec4 coeff1_c = cfactor*ccombine_coeff.z + ccombine_coeff.w; \n"
"   vec4 oColor = coeff0_c*cother + coeff1_c*clocal + ccombine_coeff.y*clocal.a; \n"
"   oColor.rgb = mix(oColor.rgb, 1.0-oColor.rgb, cinvert[3]); \n"

//alpha combine
"   float alocal = mix(vcolor.a, const_color.a, acombine_source.x); \n"
"   float aother = mix(vcolor.a, const_color.a, acombine_source.y); \n"
"#if TMU >= 1 \n"
"   aother = mix(aother, texcolor.a, acombine_source.z); \n"
"#endif \n"
"   alocal = mix(alocal, misc.x, acombine_source.w); \n" //iterated z
"   float afactor = dot(vec4(1, aother, alocal, texcolor.a), acombine_factor); \n"

"   float coeff0_a = afactor*acombine_coeff.x; \n"
"   float coeff1_a = afactor*acombine_coeff.z + acombine_coeff.w; \n"
"   oColor.a = coeff0_a*aother + coeff1_a*alocal; \n"
"   oColor.a = mix(oColor.a, 1.0-oColor.a, ainvert[3]); \n";

//fog
const char fs_fog[] = 
"   #line 5001 \n"
"   float log2Wx4 = log2(misc.y)*4.0 - 1.0; \n" //avoid overflow
"   float lerp = fract(log2Wx4); \n"
"   float tablef = mix( fog_table[int(log2Wx4)], fog_table[int(log2Wx4)+1], lerp); \n"
"   float fogf = dot( vec4(vcolor.a, misc.x, tablef, 0), fog_option); \n"
"   oColor.rgb = mix(oColor.rgb, fog_color.rgb, fogf); \n";

const char fs_end[] = 
"   gl_FragColor = oColor; \n"
//alpha blneding should be in linear space, this is incorrect
//an extra pass for gamma correction after rendering is needed
//"   gl_FragColor.rgb = pow(oColor.rgb, 1.0/gamma.rgb); \n"
//"   gl_FragColor.a = oColor.a; \n"
//"#if TMU >= 2 \n gl_FragColor = vec4(texcoord1.xy/texcoord1.w, 0.0, 1.0); \n #else \n gl_FragColor = oColor; \n #endif \n"
"} \n";

GLProgram programs[PROGRAM_COUNT + 3]; //active TMUs + LFB programs

GLProgram* CurrentProgram;

union float4
{
    struct
    {
        float x,y,z,w;
    };
    float f4[4];

    float4() { x = 0; y = 0; z = 0; w = 0; }
    
    float4(float _x, float _y, float _z, float _w)
    {
        x = _x; y = _y; z = _z; w = _w;
    }
    inline float& operator[](int i) {return f4[i];}
    inline operator float*() {return f4;}
};

float4 STWDiff[OG_NUM_TMU];
float4 Viewport;
float4 TexCombFactor[14];
float4 TexCombCoeff[17];
float4 TexCombAFactor[14];
float4 TexCombACoeff[17];
float4 CCombSource;
float4 CCombFactor[14];
float4 CCombCoeff[17];
float4 ACombSource;
float4 ACombFactor[14];
float4 ACombCoeff[17];
float4 CInvert;
float4 AInvert;
float4 ChormaKey;
float4 FogOption;
float FogTable[GR_FOG_TABLE_SIZE];

//private functions
void OGLShaders_UpdateUniforms(GLProgram* program);


void OGLShaders_Init()
{
    if(!GLExt.ShaderSupported)
        return;
    OGLShaders_Close();

    char buff[8192];
    const char* pb[1] = {buff};
    for(int i = 0; i < PROGRAM_COUNT; ++i)
    {
        GLhandleARB p = p_glCreateProgramObjectARB();
        char* sp = buff;
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#version 110 \n");
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define TMU %d \n", i);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", attributes);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", uniforms);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", varyings);
#ifdef GLIDE3
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", vs3x);
#else
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", vs2x);
#endif
        //LOGD(INIT, "%s\n", buff);
        GLhandleARB vs = p_glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);
        int vslen = strlen(buff);
        p_glShaderSourceARB(vs, 1, pb, &vslen);
        p_glCompileshaderARB(vs);
        p_glAttachObjectARB(p, vs);

        sp = buff;
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#version 110 \n");
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define TMU %d \n", i);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", uniforms);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", varyings);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", fs);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", fs_fog);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", fs_end);
        //LOGD(INIT, "%s\n", buff);
        GLhandleARB fs = p_glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);
        int fslen = strlen(buff);
        p_glShaderSourceARB(fs, 1, pb, &fslen);
        p_glCompileshaderARB(fs);
        p_glAttachObjectARB(p, fs);

#ifdef GLIDE3
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_XY, "position");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_Z, "pos_z");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_W, "pos_w");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_Q, "pos_q");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_PARGB, "pcolor");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_RGB, "color");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_A, "color_a");
        //p_glBindAttribLocationARB(p, SHADER3_ATTRIB_FOGEXT, "fog_ext");
#else
        p_glBindAttribLocationARB(p, SHADER2_ATTRIB_XYZ, "position");
        p_glBindAttribLocationARB(p, SHADER2_ATTRIB_RGB, "color");
        p_glBindAttribLocationARB(p, SHADER2_ATTRIB_OOZ_A_OOW, "ooz_a_oow");
#endif

        for(int a = 0; a < i; ++a)
        {
#ifdef GLIDE3
            snprintf(buff, sizeof(buff)-1, "st%d", a);
            p_glBindAttribLocationARB(p, SHADER3_ATTRIB_ST0+a, buff);
            snprintf(buff, sizeof(buff)-1, "q%d", a);
            p_glBindAttribLocationARB(p, SHADER3_ATTRIB_Q0+a, buff);
#else
            snprintf(buff, sizeof(buff)-1, "st%d", a);
            p_glBindAttribLocationARB(p, SHADER2_ATTRIB_ST0+a, buff);
            snprintf(buff, sizeof(buff)-1, "q%d", a);
            p_glBindAttribLocationARB(p, SHADER2_ATTRIB_Q0+a, buff);
#endif            
        }

        p_glLinkProgramARB(p); //TODO: store program binary, or lazy compile (compile on use)?
        GLsizei len = 0;
        p_glGetInfoLogARB(p, sizeof(buff), &len, buff);
        LOGD(INIT, "shader program %d: %s\n", i, len ? buff : "success");;

        p_glDetachObjectARB(p, vs);
        p_glDetachObjectARB(p, fs);
        p_glDeleteObjectARB(vs);
        p_glDeleteObjectARB(fs);

        programs[i].Handle = p;
        programs[i].ActiveTMU = i;
        programs[i].UniformMask = 0xFFFFFFFF&(~(1L<<SU_GAMMA));

        p_glUseProgramObjectARB(p);
        programs[i].STWDiffLoc[0] = p_glGetUniformLocationARB(p, "stwdiff0"); //i=0
        for(int j = 0; j < i; ++j)
        {
            snprintf(buff, sizeof(buff)-1, "stwdiff%d", j);
            programs[i].STWDiffLoc[j] = p_glGetUniformLocationARB(p, buff);
            LOGD(SHADER, "shader %d stwdiff %d loc: %x\n", i, j, programs[i].STWDiffLoc[j]);
            snprintf(buff, sizeof(buff)-1, "texcombine_factor%d", j);
            programs[i].TexCombFactor[j] = p_glGetUniformLocationARB(p, buff);
            snprintf(buff, sizeof(buff)-1, "texcombine_coeff%d", j);
            programs[i].TexCombCoeff[j] = p_glGetUniformLocationARB(p, buff);
            snprintf(buff, sizeof(buff)-1, "texcombine_factor%d_a", j);
            programs[i].TexCombAFactor[j] = p_glGetUniformLocationARB(p, buff);
            snprintf(buff, sizeof(buff)-1, "texcombine_coeff%d_a", j);
            programs[i].TexCombACoeff[j] = p_glGetUniformLocationARB(p, buff);
            snprintf(buff, sizeof(buff)-1, "wh%d", j);
            programs[i].WH[j] = p_glGetUniformLocationARB(p, buff);
#if GLIDE3
            p_glUniform4fARB(programs[i].WH[j], 1, 1, 0, 0);
#endif

            snprintf(buff, sizeof(buff)-1, "tex%d", j);
            GLint texloc = p_glGetUniformLocationARB(p, buff);
            LOGD(SHADER, "shader %d tex%d loc: %d\n", i, j, texloc);
            p_glUniform1iARB(texloc, j);     
        }
        for(int k = i; k < OG_NUM_TMU; ++k)
        {
            if(k != 0)
                programs[i].STWDiffLoc[k] = -1;
            programs[i].TexCombFactor[k] = -1;
            programs[i].TexCombCoeff[k] = -1;
            programs[i].TexCombAFactor[k] = -1;
            programs[i].TexCombACoeff[k] = -1;
            programs[i].WH[k] = -1;
        }

        programs[i].Viewport = p_glGetUniformLocationARB(p, "viewport");
        programs[i].CCombSource = p_glGetUniformLocationARB(p, "ccombine_source");
        programs[i].CCombFactor = p_glGetUniformLocationARB(p, "ccombine_factor");
        programs[i].CCombCoeff = p_glGetUniformLocationARB(p, "ccombine_coeff");
        programs[i].ACombSource = p_glGetUniformLocationARB(p, "acombine_source");
        programs[i].ACombFactor = p_glGetUniformLocationARB(p, "acombine_factor");
        programs[i].ACombCoeff = p_glGetUniformLocationARB(p, "acombine_coeff");
        programs[i].CInvert = p_glGetUniformLocationARB(p, "cinvert");
        programs[i].AInvert = p_glGetUniformLocationARB(p, "ainvert");
        programs[i].ChromaKey = p_glGetUniformLocationARB(p, "chromakey");
        programs[i].ConstColor = p_glGetUniformLocationARB(p, "const_color");
        programs[i].FogColor = p_glGetUniformLocationARB(p, "fog_color");
        programs[i].FogTable = p_glGetUniformLocationARB(p, "fog_table");
        programs[i].FogOption = p_glGetUniformLocationARB(p, "fog_option");
    }
    p_glUseProgramObjectARB(0);

    //texcombine 
    //factor: local, aother, alocal, 1
    TexCombFactor[GR_COMBINE_FACTOR_ZERO] = float4(0, 0, 0, 0);
    TexCombFactor[GR_COMBINE_FACTOR_LOCAL] = float4(1, 0, 0, 0);
    TexCombFactor[GR_COMBINE_FACTOR_OTHER_ALPHA] = float4(0, 1, 0, 0);
    TexCombFactor[GR_COMBINE_FACTOR_LOCAL_ALPHA] = float4(0, 0, 1, 0);
    //GR_COMBINE_FACTOR_TEXTURE_ALPHA 
    //GR_COMBINE_FACTOR_TEXTURE_RGB / GR_COMBINE_FACTOR_LOD_FRACTION
    TexCombFactor[GR_COMBINE_FACTOR_ONE] = float4(0, 0, 0, 1);
    TexCombFactor[GR_COMBINE_FACTOR_ONE_MINUS_LOCAL] = float4(-1, 0, 0, 1);
    TexCombFactor[GR_COMBINE_FACTOR_ONE_MINUS_OTHER_ALPHA] = float4(0, -1, 0, 1);
    TexCombFactor[GR_COMBINE_FACTOR_ONE_MINUS_LOCAL_ALPHA] = float4(0, 0, -1, 1);
    //GR_COMBINE_FACTOR_ONE_MINUS_TEXTURE_ALPHA / GR_COMBINE_FACTOR_ONE_MINUS_DETAIL_FACTOR
    //GR_COMBINE_FACTOR_ONE_MINUS_LOD_FRACTION
    //funtion: otherf, locala, localf, local1
    TexCombCoeff[GR_COMBINE_FUNCTION_ZERO] = float4(0, 0, 0, 0);
    TexCombCoeff[GR_COMBINE_FUNCTION_LOCAL] = float4(0, 0, 0, 1);
    TexCombCoeff[GR_COMBINE_FUNCTION_LOCAL_ALPHA] = float4(0, 1, 0, 0);
    TexCombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER] = float4(1, 0, 0, 0);
    TexCombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL] = float4(1, 0, 0, 1);
    TexCombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA] = float4(1, 1, 0, 0);
    TexCombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL] = float4(1, 0, -1, 0);
    TexCombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL] = float4(1, 0, -1, 1);
    TexCombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA] = float4(1, 1, -1, 0);
    TexCombCoeff[GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL] = float4(0, 0, -1, 1);
    TexCombCoeff[GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA] = float4(0, 1, -1, 0);


    //texcombine alpha
    //fator: alocal, aother, 1, UNUSED
    TexCombAFactor[GR_COMBINE_FACTOR_ZERO] = float4(0, 0, 0, 0);
    TexCombAFactor[GR_COMBINE_FACTOR_LOCAL] = float4(1, 0, 0, 0);
    TexCombAFactor[GR_COMBINE_FACTOR_OTHER_ALPHA] = float4(0, 1, 0, 0);
    TexCombAFactor[GR_COMBINE_FACTOR_LOCAL_ALPHA] = float4(1, 0, 0, 0);
    //GR_COMBINE_FACTOR_TEXTURE_ALPHA 
    //GR_COMBINE_FACTOR_TEXTURE_RGB / GR_COMBINE_FACTOR_LOD_FRACTION
    TexCombAFactor[GR_COMBINE_FACTOR_ONE] = float4(0, 0, 1, 0);
    TexCombAFactor[GR_COMBINE_FACTOR_ONE_MINUS_LOCAL] = float4(-1, 0, 1, 0);
    TexCombAFactor[GR_COMBINE_FACTOR_ONE_MINUS_OTHER_ALPHA] = float4(0, -1, 1, 0);
    TexCombAFactor[GR_COMBINE_FACTOR_ONE_MINUS_LOCAL_ALPHA] = float4(-1, 0, 1, 0);
    //GR_COMBINE_FACTOR_ONE_MINUS_TEXTURE_ALPHA / GR_COMBINE_FACTOR_ONE_MINUS_DETAIL_FACTOR
    //GR_COMBINE_FACTOR_ONE_MINUS_LOD_FRACTION
    //function: otherf, locala, localf, local1
    TexCombACoeff[GR_COMBINE_FUNCTION_ZERO] = float4(0, 0, 0, 0);
    TexCombACoeff[GR_COMBINE_FUNCTION_LOCAL] = float4(0, 0, 0, 1);
    TexCombACoeff[GR_COMBINE_FUNCTION_LOCAL_ALPHA] = float4(0, 1, 0, 0);
    TexCombACoeff[GR_COMBINE_FUNCTION_SCALE_OTHER] = float4(1, 0, 0, 0);
    TexCombACoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL] = float4(1, 0, 0, 1);
    TexCombACoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA] = float4(1, 1, 0, 0);
    TexCombACoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL] = float4(1, 0, -1, 0);
    TexCombACoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL] = float4(1, 0, -1, 1);
    TexCombACoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA] = float4(1, 1, -1, 0);
    TexCombACoeff[GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL] = float4(0, 0, -1, 1);
    TexCombACoeff[GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA] = float4(0, 1, -1, 0);

    //color combine
    //factor: clocal, aother, alocal, atexture
    CCombFactor[GR_COMBINE_FACTOR_ZERO] = float4(0, 0, 0, 0);
    CCombFactor[GR_COMBINE_FACTOR_LOCAL] = float4(1, 0, 0, 0);
    CCombFactor[GR_COMBINE_FACTOR_OTHER_ALPHA] = float4(0, 1, 0, 0);
    CCombFactor[GR_COMBINE_FACTOR_LOCAL_ALPHA] = float4(0, 0, 1, 0);
    CCombFactor[GR_COMBINE_FACTOR_TEXTURE_ALPHA] = float4(0, 0, 0, 1);
    CCombFactor[GR_COMBINE_FACTOR_ONE] = float4(0, 0, 0, 0); //1 set in CCombineSource.w
    CCombFactor[GR_COMBINE_FACTOR_ONE_MINUS_LOCAL] = float4(-1, 0, 0, 0);
    CCombFactor[GR_COMBINE_FACTOR_ONE_MINUS_OTHER_ALPHA] = float4(0, -1, 0, 0);
    CCombFactor[GR_COMBINE_FACTOR_ONE_MINUS_LOCAL_ALPHA] = float4(0, 0, -1, 0);
    CCombFactor[GR_COMBINE_FACTOR_ONE_MINUS_TEXTURE_ALPHA] = float4(0, 0, 0, -1);
    //function: otherf, alocal, localf, local1, 
    CCombCoeff[GR_COMBINE_FUNCTION_ZERO] = float4(0, 0, 0, 0);
    CCombCoeff[GR_COMBINE_FUNCTION_LOCAL] = float4(0, 0, 0, 1); //clocal
    CCombCoeff[GR_COMBINE_FUNCTION_LOCAL_ALPHA] = float4(0, 1, 0, 0); //alocal
    CCombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER] = float4(1, 0, 0, 0); //f*cother
    CCombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL] = float4(1, 0, 0, 1); //f*cother + clocal
    CCombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA] = float4(1, 1, 0, 0); //f*cother + alocal
    CCombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL] = float4(1, 0, -1, 0); //f*(cother-clocal)
    CCombCoeff[GR_COMBINE_FUNCTION_BLEND] = float4(1, 0, -1, 1); //f*cother + (1-f)*clocal
    CCombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA] = float4(1, 1, -1, 0); //f*(cother-clocal) + alocal
    CCombCoeff[GR_COMBINE_FUNCTION_BLEND_LOCAL] = float4(0, 0, -1, 1); //(1-f)*clocal
    CCombCoeff[GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA] = float4(0, 1, -1, 0); //f*(-clocal) + alocal

    //alpha combine
    //factor: 1, aother, alocal, atexture
    ACombFactor[GR_COMBINE_FACTOR_ZERO] = float4(0, 0, 0, 0);
    ACombFactor[GR_COMBINE_FACTOR_LOCAL] = float4(0, 0, 1, 0);
    ACombFactor[GR_COMBINE_FACTOR_OTHER_ALPHA] = float4(0, 1, 0, 0);
    ACombFactor[GR_COMBINE_FACTOR_LOCAL_ALPHA] = float4(0, 0, 1, 0);
    ACombFactor[GR_COMBINE_FACTOR_TEXTURE_ALPHA] = float4(0, 0, 0, 1);
    ACombFactor[GR_COMBINE_FACTOR_ONE] = float4(1, 0, 0, 0);
    ACombFactor[GR_COMBINE_FACTOR_ONE_MINUS_LOCAL] = float4(1, 0, -1, 0);
    ACombFactor[GR_COMBINE_FACTOR_ONE_MINUS_OTHER_ALPHA] = float4(1, -1, 0, 0);
    ACombFactor[GR_COMBINE_FACTOR_ONE_MINUS_LOCAL_ALPHA] = float4(1, 0, -1, 0);
    ACombFactor[GR_COMBINE_FACTOR_ONE_MINUS_TEXTURE_ALPHA] = float4(1, 0, 0, -1);
    //function: otherf, UNUSED, localf, local1, 
    ACombCoeff[GR_COMBINE_FUNCTION_ZERO] = float4(0, 0, 0, 0);
    ACombCoeff[GR_COMBINE_FUNCTION_LOCAL] = float4(0, 0, 0, 1); //alocal
    ACombCoeff[GR_COMBINE_FUNCTION_LOCAL_ALPHA] = float4(0, 0, 0, 1); //alocal
    ACombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER] = float4(1, 0, 0, 0); //f*aother
    ACombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL] = float4(1, 0, 0, 1); //f*aother + alocal
    ACombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_ADD_LOCAL_ALPHA] = float4(1, 0, 0, 1); //f*aother + alocal
    ACombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL] = float4(1, 0, -1, 0); //f*(aother-alocal)
    ACombCoeff[GR_COMBINE_FUNCTION_BLEND] = float4(1, 0, -1, 1); //f*aother + (1-f)*alocal
    ACombCoeff[GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA] = float4(1, 0, -1, 1); //f*(aother-alocal) + alocal
    ACombCoeff[GR_COMBINE_FUNCTION_BLEND_LOCAL] = float4(0, 0, -1, 1); //(1-f)*alocal
    ACombCoeff[GR_COMBINE_FUNCTION_SCALE_MINUS_LOCAL_ADD_LOCAL_ALPHA] = float4(0, 0, -1, 1); //f*(-alocal) + alocal

    //Gr* states will be set later.
#if 0
    memset(STWDiff, 0, sizeof(STWDiff));
    memset(Viewport, 0, sizeof(Viewport));
    memset(CCombSource, 0, sizeof(CCombSource));
    memset(ACombSource, 0, sizeof(ACombSource));
    memset(FogOption, 0, sizeof(FogOption));
    memset(FogTable, 0, sizeof(FogTable));

    for(int u = 0; u < SU_COUNT; ++u)
        OGLShaders_UpdateUniform((SHADER_UNIFORMS)u);
    for(int t = 1; t < OpenGL.MultiTextureTMUs; ++t)
        OGLShaders_UpdateUniform(SU_TEXCOMBINE, t);
#endif
    LOGD(INIT, "Shader init done.\n");
}

void OGLShaders_UpdateUniform(SHADER_UNIFORMS su, int index)
{
    if(!GLExt.ShaderSupported)
        return;

    switch(su)
    {
        case SU_ST_W_DIFF: //glide2x only
        {
            for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
            {
                //GR_STWHINT_W_DIFF_TMU0+i
                STWDiff[i][0] =  !!(Glide.State.STWHint & (FXBIT(i*2+1))); //diff w
                //GR_STWHINT_ST_DIFF_TMU0+i
                if(i > 0)
                    STWDiff[i][1] =  !!(Glide.State.STWHint & (FXBIT(i*2+2))); //diff st
            }
        }
        break;
        case SU_ZBUFFER_MODE:
            STWDiff[0][1] = OpenGL.DepthBufferType <= 1;
        break;
        case SU_VIEWPORT:
            #ifdef GLIDE3
            if(Glide.State.v3.CS == GR_CLIP_COORDS)
            {
                Viewport[1] = Viewport[0] = 1;
                Viewport[3] = Viewport[2] = 0;
            }
            else
            #endif
            {
                //the viewport is a simplified (2d) orhto matrix
                float w = 1.0f / (float)(Glide.State.ClipMaxX - Glide.State.ClipMinX);
                float h = 1.0f / (float)(Glide.State.ClipMaxY - Glide.State.ClipMinY);
                if(Glide.State.OriginInformation == GR_ORIGIN_UPPER_LEFT)
                    h *= -1.0f;
                Viewport[0] = 2.0f * w;
                Viewport[1] = 2.0f * h;
                Viewport[2] = -(float)(Glide.State.ClipMaxX + Glide.State.ClipMinX) * w;
                Viewport[3] = -(float)(Glide.State.ClipMaxY + Glide.State.ClipMinY) * h;
            }
        break;
        case SU_FOG:
            FogOption[0] = (Glide.State.FogMode == GR_FOG_WITH_ITERATED_ALPHA);
            FogOption[1] = (Glide.State.FogMode == GR_FOG_WITH_ITERATED_Z);
            FogOption[2] = (Glide.State.FogMode == GR_FOG_WITH_TABLE);
            FogOption[3] = 0;
        break;
        case SU_FOGTABLE:
        {
            for( int i = 0; i < GR_FOG_TABLE_SIZE; ++i)
                FogTable[i] = Glide.FogTable[i]*D1OVER255;
        }
        break;
        case SU_TEXCOMBINE:
            if(index < 3)
            {
                CInvert[index] = !!Glide.State.TextureCombineRGBInvert[index];
                AInvert[index] =  !!Glide.State.TextureCombineAInvert[index];
            }
        break;
        case SU_COLORCOMBINE:
            CCombSource[0] = (Glide.State.ColorCombineLocal == GR_COMBINE_LOCAL_CONSTANT);
            CCombSource[1] = (Glide.State.ColorCombineOther == GR_COMBINE_OTHER_CONSTANT);
            CCombSource[2] = (Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE);
            CCombSource[3] = (Glide.State.ColorCombineFactor >= GR_COMBINE_FACTOR_ONE 
                && Glide.State.ColorCombineFactor <= GR_COMBINE_FACTOR_ONE_MINUS_TEXTURE_ALPHA);
            CInvert[3] = !!Glide.State.ColorCombineInvert;
        break;
        case SU_ALPHACOMBINE:
            ACombSource[0] = (Glide.State.AlphaLocal == GR_COMBINE_LOCAL_CONSTANT);
            ACombSource[1] = (Glide.State.AlphaOther == GR_COMBINE_OTHER_CONSTANT);
            ACombSource[2] = (Glide.State.AlphaOther == GR_COMBINE_OTHER_TEXTURE);
            ACombSource[3] = (Glide.State.AlphaLocal == GR_COMBINE_LOCAL_DEPTH);
            AInvert[3] = !!Glide.State.AlphaInvert;
        break;
        case SU_CHROMAKEY:
        break;
        case SU_GAMMA:
        break;
#ifdef GLIDE3
        case SU_VERTEX_LAYOUT:
        case SU_COORD_SPACE:
        {
            STWDiff[0][2] = OGLRender.VLInfo.VColorPacked;
            STWDiff[0][3] = Glide.State.v3.CS == GR_CLIP_COORDS;
            for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
            {
                STWDiff[i][0] = !!OGLRender.VLInfo.Qn[i].enabled; //diff w(q)
                if(i > 0)
                    STWDiff[i][1] = !!OGLRender.VLInfo.STn[i].enabled; //diff st                
            }
        }
        break;
#endif
    }

    //use ARRAYSIZE(programs) instead of PROGRAM_COUNT for all programs including LFB programs
    int mask = (1L<<su) | (su == SU_TEXCOMBINE ? (0x10000L<<index) : 0);
    for(int i = 0; i < ARRAYSIZE(programs); ++i)
    {
        programs[i].UniformDirtyMask |= mask;
        programs[i].UniformDirtyMask &= programs[i].UniformMask;
    }

    if(CurrentProgram && CurrentProgram->UniformDirtyMask)
        OGLShaders_UpdateUniforms(CurrentProgram);
}

void OGLShaders_Close()
{
    if(!GLExt.ShaderSupported)
        return;
    OGLShaders_Disable();
    for(int i = 0; i < ARRAYSIZE(programs); ++i)
    {
        if(programs[i].Handle)
            p_glDeleteObjectARB(programs[i].Handle);
    }
    memset(programs, 0, sizeof(programs));
    LOGD(INIT, "shader close done.\n");
}

void OGLShaders_Apply()
{
    if(!GLExt.ShaderSupported)
        return;

    if(!CurrentProgram || CurrentProgram->ActiveTMU != OpenGL.ActiveTMUs)
    {
        LOGD(SHADER, "shader program switch: [%d]-tmu%d => [%d]-tmu%d\n", CurrentProgram ? CurrentProgram-programs : -1, CurrentProgram ? CurrentProgram->ActiveTMU : -1,
             OpenGL.ActiveTMUs, programs[ OpenGL.ActiveTMUs ].ActiveTMU);

        CurrentProgram = &programs[ OpenGL.ActiveTMUs ];
        p_glUseProgramObjectARB(CurrentProgram->Handle);
        if(CurrentProgram->UniformDirtyMask &= CurrentProgram->UniformMask)
            OGLShaders_UpdateUniforms(CurrentProgram);
    }

#ifdef GLIDE3
    if(Glide.State.v3.CS != GR_CLIP_COORDS)
#endif
    {
        for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
        {
            float w, h;
            Textures[i]->GetAspect(&h, &w); //H,W
            p_glUniform4fARB(CurrentProgram->WH[i], w, h, 0, 0);
            //LOGD(SHADER, "shader tex wh %d: %x - %f %f\n", i, CurrentProgram->WH[i], w, h);
        }
    }
}

void OGLShaders_Disable()
{
    if(!GLExt.ShaderSupported)
        return;
    CurrentProgram = NULL;
    p_glUseProgramObjectARB(0);
}

const char lfb_fs[] =
"#line 1001 \n"
"void main() { \n"
"   vec4 oColor = texture2D(tex0, texcoord0.xy); \n"
"   vec4 c1 = texture2D(tex1, texcoord1.xy); \n"
"   float diff = dot(abs(oColor.rgb-c1.rgb), vec3(1.0,1.0,1.0)); \n"
"   if(diff <= 0.0001) discard; \n"
"   oColor.a = vcolor.a; \n";

const char lfb_fs_chromakey[] =
"#if 0 \n"
"   diff = dot(abs(oColor.rgb-chromakey.rgb), vec3(1.0,1.0,1.0)); \n"
"   if(diff <= 0.001) discard; \n"
"#endif \n";

const char lfb_fs_tex1[] = 
"#line 8001 \n"
"void main() { \n"
"   vec4 oColor = texture2D(tex0, texcoord0.xy); \n";

const char lfb_fs_end_gamma[] =
"   oColor.rgb = pow(oColor.rgb, 1.0/gamma.rgb); \n"
"   gl_FragColor = oColor; \n"
"}\n";

void OGLShader_GenLFBProgram(GLProgram*& prog, GLProgram*& pipeline, GLProgram*& gammablit, int texCount)
{
    prog = NULL;
    pipeline = NULL;
    if(texCount > GLExt.MultiTexCount) //use GL texcount, ignore config
        return;
#if !OG_LFB_SHADER
    return;
#endif
    
    char buff[4096];
    const char* pb[1] = {buff};

    for(int i = PROGRAM_COUNT; i < PROGRAM_COUNT+3; ++i)
    {
        GLhandleARB p = p_glCreateProgramObjectARB();
        int texture_count = (i == PROGRAM_COUNT+2 ? 1 : texCount);

        char* sp = buff;
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#version 110 \n");
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define TMU %d \n", texture_count);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", attributes);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", uniforms);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", varyings);
    #ifdef GLIDE3
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", vs3x);
    #else
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", vs2x);
    #endif
        //LOGD(INIT, "%s\n", buff);
        GLhandleARB vs = p_glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);
        int vslen = strlen(buff);
        p_glShaderSourceARB(vs, 1, pb, &vslen);
        p_glCompileshaderARB(vs);
        p_glAttachObjectARB(p, vs);

        sp = buff;
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#version 110 \n");
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define TMU %d \n", texture_count);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", uniforms);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", varyings);
        if(texture_count == 1)
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", lfb_fs_tex1);
        else
        {
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", lfb_fs);
        if(i == PROGRAM_COUNT+1)
        {
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", lfb_fs_chromakey);
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", fs_fog);
        }
        }
#if OG_SHADER_GAMMA_CORRECTION
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", lfb_fs_end_gamma);
#else
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", fs_end);
#endif
        //LOGD(INIT, "%s\n", buff);
        GLhandleARB fs = p_glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);
        int fslen = strlen(buff);
        p_glShaderSourceARB(fs, 1, pb, &fslen);
        p_glCompileshaderARB(fs);
        p_glAttachObjectARB(p, fs);

#ifdef GLIDE3
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_XY, "position");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_Z, "pos_z");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_W, "pos_w");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_Q, "pos_q");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_PARGB, "pcolor");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_RGB, "color");
        p_glBindAttribLocationARB(p, SHADER3_ATTRIB_A, "color_a");
        //p_glBindAttribLocationARB(p, SHADER3_ATTRIB_FOGEXT, "fog_ext");
#else
        p_glBindAttribLocationARB(p, SHADER2_ATTRIB_XYZ, "position");
        p_glBindAttribLocationARB(p, SHADER2_ATTRIB_RGB, "color");
        p_glBindAttribLocationARB(p, SHADER2_ATTRIB_OOZ_A_OOW, "ooz_a_oow");
#endif

        for(int a = 0; a < texture_count; ++a)
        {
#ifdef GLIDE3
            snprintf(buff, sizeof(buff)-1, "st%d", a);
            p_glBindAttribLocationARB(p, SHADER3_ATTRIB_ST0+a, buff);
            snprintf(buff, sizeof(buff)-1, "q%d", a);
            p_glBindAttribLocationARB(p, SHADER3_ATTRIB_Q0+a, buff);
#else
            snprintf(buff, sizeof(buff)-1, "st%d", a);
            p_glBindAttribLocationARB(p, SHADER2_ATTRIB_ST0+a, buff);
            snprintf(buff, sizeof(buff)-1, "q%d", a);
            p_glBindAttribLocationARB(p, SHADER2_ATTRIB_Q0+a, buff);
#endif
        }

        p_glLinkProgramARB(p);
        GLsizei len = 0;
        p_glGetInfoLogARB(p, sizeof(buff), &len, buff);
        LOGD(INIT, "shader lfb program %d: %s\n", i, len ? buff : "success");

        p_glDetachObjectARB(p, vs);
        p_glDetachObjectARB(p, fs);
        p_glDeleteObjectARB(vs);
        p_glDeleteObjectARB(fs);

        p_glUseProgramObjectARB(p);
        for(int j = 0; j < texture_count; ++j)
        {
            snprintf(buff, sizeof(buff)-1, "tex%d", j);
            GLint texloc = p_glGetUniformLocationARB(p, buff);
            LOGD(SHADER, "lfb shader %d texloc %d: %x\n", i, j, texloc);
            p_glUniform1iARB(texloc, j);

            snprintf(buff, sizeof(buff)-1, "stwdiff%d", j);
            programs[i].STWDiffLoc[j] = p_glGetUniformLocationARB(p, buff);
            LOGD(SHADER, "lfb shader %d stwdiff loc %d: %x\n", i, j, programs[i].STWDiffLoc[j]);
            p_glUniform4fARB(programs[i].STWDiffLoc[j], 0, 0, 0, 0); //igonre zbuffer mode

            snprintf(buff, sizeof(buff)-1, "wh%d", j);
            programs[i].WH[j] = p_glGetUniformLocationARB(p, buff);
        }
        for(int k = texture_count; k < OG_NUM_TMU; ++k)
        {
            programs[i].STWDiffLoc[k] = -1;
            programs[i].TexCombFactor[k] = -1;
            programs[i].TexCombCoeff[k] = -1;
            programs[i].TexCombAFactor[k] = -1;
            programs[i].TexCombACoeff[k] = -1;
            programs[i].WH[k] = -1;
        }

        programs[i].Viewport = p_glGetUniformLocationARB(p, "viewport");
        programs[i].FogOption = p_glGetUniformLocationARB(p, "fog_option");
        programs[i].FogColor = p_glGetUniformLocationARB(p, "fog_color");
        programs[i].FogTable = p_glGetUniformLocationARB(p, "fog_table");
        programs[i].ActiveTMU = texture_count;
        programs[i].Gamma = p_glGetUniformLocationARB(p, "gamma");
        p_glUniform4fARB(programs[i].Gamma, 1, 1, 1, 1);

        programs[i].Handle = p;
    }
    p_glUseProgramObjectARB(0);

    prog = &programs[PROGRAM_COUNT];
    pipeline = &programs[PROGRAM_COUNT+1];
    gammablit = &programs[PROGRAM_COUNT+2];

    prog->UniformMask = (1L<<SU_VIEWPORT) | (1L<<SU_GAMMA);
    //TODO: chroma key
    pipeline->UniformMask = (1L<<SU_FOG) | (1L<<SU_FOGTABLE) | (1L<<SU_VIEWPORT) | (1L<<SU_GAMMA);
    gammablit->UniformMask = (1L<<SU_GAMMA) | (1L<<SU_VIEWPORT);
}

void OGLShader_ApplyLFB(GLProgram* prog)
{
    CurrentProgram = prog;
    p_glUseProgramObjectARB(prog->Handle);

        if(prog->UniformDirtyMask &= prog->UniformMask)
            OGLShaders_UpdateUniforms(prog);
}

void OGLShaders_UpdateUniforms(GLProgram* program)
{
    LOGD(SHADER, "shader %d uniform dirty mask: %x\n", (program - programs), program->UniformDirtyMask);

    if(program->UniformDirtyMask&(1<<SU_CONST_COLOR))
    {
        p_glUniform4fvARB(program->ConstColor, 1, OpenGL.ConstantColor);
        LOGD(SHADER, "shader %d const color: %x - %f %f %f %f\n", (program - programs), program->ConstColor, OpenGL.ConstantColor[0], OpenGL.ConstantColor[1], OpenGL.ConstantColor[2], OpenGL.ConstantColor[3]);
    }

    if(program->UniformDirtyMask&(1<<SU_ST_W_DIFF))
    {
        for(int i = 0; i < program->ActiveTMU; ++i)
        {
            p_glUniform4fvARB(program->STWDiffLoc[i], 1, STWDiff[i]);
            LOGD(SHADER, "shader %d [w st] %d diff: %x - [%f %f]\n", (program - programs), i, program->STWDiffLoc[i], STWDiff[i][0], STWDiff[i][1]);
        }
    }

    if(program->UniformDirtyMask&(1<<SU_ZBUFFER_MODE))
    {
        p_glUniform4fvARB(program->STWDiffLoc[0], 1, STWDiff[0]);
        LOGD(SHADER, "shader %d zbuffer mode: %x - (%f) %f \n", (program - programs), program->STWDiffLoc[0], STWDiff[0][0], STWDiff[0][1]);
    }

    if(program->UniformDirtyMask&(1<<SU_VIEWPORT))
    {
        p_glUniform4fvARB(program->Viewport, 1, Viewport);
        LOGD(SHADER, "shader %d viewport: %x - %f %f %f %f\n", (program - programs), program->Viewport, Viewport[0], Viewport[1], Viewport[2], Viewport[3]);
    }

    if(program->UniformDirtyMask&(1<<SU_FOG))
    {
        p_glUniform4fvARB(program->FogOption, 1, FogOption);
        p_glUniform4fvARB(program->FogColor, 1, OpenGL.FogColor);
        LOGD(SHADER, "shader %d fog: color=%x [%f %f %f %f], option=%x [%f %f %f %f]\n", (program - programs), 
            program->FogColor, OpenGL.FogColor[0], OpenGL.FogColor[1], OpenGL.FogColor[2], OpenGL.FogColor[3],
            program->FogOption, FogOption[0], FogOption[1], FogOption[2], FogOption[3]);
    }

    if(program->UniformDirtyMask&(1<<SU_FOGTABLE))
    {
        p_glUniform1fvARB(program->FogTable, GR_FOG_TABLE_SIZE, FogTable);
        LOGD(SHADER, "shader %d fogtable: %x\n", (program - programs), program->FogTable);
    }

    if(program->UniformDirtyMask&(1<<SU_TEXCOMBINE))
    {
        for(int i = 0; i < program->ActiveTMU-1; ++i)
        {
            if(!(program->UniformDirtyMask&(0x10000L<<i))) continue;

            p_glUniform4fvARB(program->TexCombFactor[i], 1, TexCombFactor[Glide.State.TextureCombineCFactor[i]]);
            p_glUniform4fvARB(program->TexCombCoeff[i], 1, TexCombCoeff[Glide.State.TextureCombineCFunction[i]]);
            p_glUniform4fvARB(program->TexCombAFactor[i], 1, TexCombAFactor[Glide.State.TextureCombineAFactor[i]]);
            p_glUniform4fvARB(program->TexCombACoeff[i], 1, TexCombACoeff[Glide.State.TextureCombineAFunction[i]]);

            LOGD(SHADER, "shader %d tex %d combine factor: %x - %f %f %f %f\n", (program - programs), i, program->TexCombFactor[i], 
                TexCombFactor[Glide.State.TextureCombineCFactor[i]][0], TexCombFactor[Glide.State.TextureCombineCFactor[i]][1], 
                TexCombFactor[Glide.State.TextureCombineCFactor[i]][2], TexCombFactor[Glide.State.TextureCombineCFactor[i]][3]);
            LOGD(SHADER, "shader %d tex %d combine coeff: %x - %f %f %f %f\n", (program - programs), i, program->TexCombCoeff[i], 
                TexCombCoeff[Glide.State.TextureCombineCFunction[i]][0], TexCombCoeff[Glide.State.TextureCombineCFunction[i]][1], 
                TexCombCoeff[Glide.State.TextureCombineCFunction[i]][2], TexCombCoeff[Glide.State.TextureCombineCFunction[i]][3]);

            LOGD(SHADER, "shader %d tex %d combine alpha factor: %x - %f %f %f %f\n", (program - programs), i, program->TexCombAFactor[i], 
                TexCombAFactor[Glide.State.TextureCombineAFactor[i]][0], TexCombAFactor[Glide.State.TextureCombineAFactor[i]][1], 
                TexCombAFactor[Glide.State.TextureCombineAFactor[i]][2], TexCombAFactor[Glide.State.TextureCombineAFactor[i]][3]);
            LOGD(SHADER, "shader %d tex %d combine alpha coeff: %x - %f %f %f %f\n", (program - programs), i, program->TexCombACoeff[i], 
                TexCombACoeff[Glide.State.TextureCombineAFunction[i]][0], TexCombACoeff[Glide.State.TextureCombineAFunction[i]][1], 
                TexCombACoeff[Glide.State.TextureCombineAFunction[i]][2], TexCombACoeff[Glide.State.TextureCombineAFunction[i]][3]);
        }
        p_glUniform4fvARB(program->CInvert, 1, CInvert);
        p_glUniform4fvARB(program->CInvert, 1, AInvert);
    }

    if(program->UniformDirtyMask&(1<<SU_COLORCOMBINE))
    {
        p_glUniform4fvARB(program->CCombSource, 1, CCombSource);
        p_glUniform4fvARB(program->CCombFactor, 1, CCombFactor[Glide.State.ColorCombineFactor]);
        p_glUniform4fvARB(program->CCombCoeff, 1, CCombCoeff[Glide.State.ColorCombineFunction]);
        p_glUniform4fvARB(program->CInvert, 1, CInvert);

        LOGD(SHADER, "shader %d color combine source: %x - %f %f %f %f\n", (program - programs), program->CCombSource, CCombSource[0], CCombSource[1], CCombSource[2], CCombSource[3]);
        LOGD(SHADER, "shader %d color combine factor: %x - %f %f %f %f\n", (program - programs), program->CCombFactor, 
            CCombFactor[Glide.State.ColorCombineFactor][0], CCombFactor[Glide.State.ColorCombineFactor][1], CCombFactor[Glide.State.ColorCombineFactor][2], CCombFactor[Glide.State.ColorCombineFactor][3]);
        LOGD(SHADER, "shader %d color combine coeff: %x - %f %f %f %f\n", (program - programs), program->CCombCoeff, 
            CCombCoeff[Glide.State.ColorCombineFunction][0], CCombCoeff[Glide.State.ColorCombineFunction][1], CCombCoeff[Glide.State.ColorCombineFunction][2], CCombCoeff[Glide.State.ColorCombineFunction][3]);
    }

    if(program->UniformDirtyMask&(1<<SU_ALPHACOMBINE))
    {
        p_glUniform4fvARB(program->ACombSource, 1, ACombSource);
        p_glUniform4fvARB(program->ACombFactor, 1, ACombFactor[Glide.State.AlphaFactor]);
        p_glUniform4fvARB(program->ACombCoeff, 1, ACombCoeff[Glide.State.AlphaFunction]);
        p_glUniform4fvARB(program->CInvert, 1, AInvert);

        LOGD(SHADER, "shader %d alpha combine source: %x - %f %f %f %f\n", (program - programs), program->ACombSource, ACombSource[0], ACombSource[1], ACombSource[2], ACombSource[3]);
        LOGD(SHADER, "shader %d alpha combine factor: %x - %f %f %f %f\n", (program - programs), program->ACombFactor, 
            ACombFactor[Glide.State.AlphaFactor][0], ACombFactor[Glide.State.AlphaFactor][1], ACombFactor[Glide.State.AlphaFactor][2], ACombFactor[Glide.State.AlphaFactor][3]);
        LOGD(SHADER, "shader %d alpha combine coeff: %x - %f %f %f %f\n", (program - programs), program->ACombCoeff, 
            ACombCoeff[Glide.State.AlphaFunction][0], ACombCoeff[Glide.State.AlphaFunction][1], ACombCoeff[Glide.State.AlphaFunction][2], ACombCoeff[Glide.State.AlphaFunction][3]);
    }

    if(program->UniformDirtyMask&(1<<SU_GAMMA))
    {
        p_glUniform4fvARB(program->Gamma, 1, OpenGL.Gamma);
        LOGD(SHADER, "shader %d gamma: %x - %f %f %f\n", (program - programs), program->Gamma, OpenGL.Gamma[0], OpenGL.Gamma[1], OpenGL.Gamma[2]);
    }

#ifdef GLIDE3
    if( (program->UniformDirtyMask&(1<<SU_VERTEX_LAYOUT)) || (program->UniformDirtyMask&(1<<SU_COORD_SPACE)) )
    {
        p_glUniform4fvARB(program->STWDiffLoc[0], 1, STWDiff[0]); //packed color & clip space for non-TMU shader (ActiveTMU=0)
        for(int i = 0; i < program->ActiveTMU; ++i)
        {
            p_glUniform4fvARB(program->STWDiffLoc[i], 1, STWDiff[i]);
            LOGD(SHADER, "shader3x %d stwdiff %d: %f %f %f %f\n", (program - programs), i, STWDiff[i][0], STWDiff[i][1], STWDiff[i][2], STWDiff[i][3]);

            if((program->UniformDirtyMask&(1<<SU_COORD_SPACE)) && Glide.State.v3.CS == GR_CLIP_COORDS)
                p_glUniform4fARB(program->WH[i], 1, 1, 0, 0);
        }
    }
#endif

    program->UniformDirtyMask = 0;
}