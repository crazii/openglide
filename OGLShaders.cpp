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
#include "OpenGlide.h"
#include "OGLShaders.h"
#include "GLExtensions.h"
#include "PGTexture.h"
#include "FXAA.h"
#undef min
#undef max
#include <vector>

#include <stdio.h>
#if (__cplusplus < 201103L)
#include <map>
#else
#include <unordered_map>
#endif

#ifdef GLIDE3
#include "GLRender.h"
#else
#endif

//variation on texcombine, colorcombine and alphacombine,
//will optmize shader code using constants, but may cause shader variations explode
#define OGLSHADER_FULL_VARIATION 0

#ifdef _MSC_VER //MSVC6 has no hashmap, std::map may have collision
#undef OGLSHADER_FULL_VARIATION
#define OGLSHADER_FULL_VARIATION 0
#endif

//some tiny 1 texels (black/colored texture borders) are not visible in original resolution,
//but them may be visible after scaled to fullscreen resolution
//(seen in fonts & mouse cursor textures in some clients, possibly bilinear bleeding inside texture atlas
//if it was a atlas, this fix won't work, because it detects the texcoord 0 and 1),
//this will fix the texcoords by applying half texel offsets to keep them invisible.
#define TEXCOORD_FIX 1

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
#if !OGLSHADER_FULL_VARIATION
"uniform vec4 texcombine_factor0; \n"
"uniform vec4 texcombine_coeff0; \n"
"uniform vec4 texcombine_factor0_a; \n"
"uniform vec4 texcombine_coeff0_a; \n"
#endif
"#if TMU >= 3 \n"
"uniform vec4 stwdiff2; \n"
"uniform sampler2D tex2; \n"
"uniform vec4 wh2; \n"
#if !OGLSHADER_FULL_VARIATION
"uniform vec4 texcombine_factor1; \n"
"uniform vec4 texcombine_coeff1; \n"
"uniform vec4 texcombine_factor1_a; \n"
"uniform vec4 texcombine_coeff1_a; \n"
#endif
"#if TMU >= 4 \n"
"uniform vec4 stwdiff3; \n"
"uniform sampler2D tex3; \n"
"uniform vec4 wh3; \n"
#if !OGLSHADER_FULL_VARIATION
"uniform vec4 texcombine_factor2; \n"
"uniform vec4 texcombine_coeff2; \n"
"uniform vec4 texcombine_factor2_a; \n"
"uniform vec4 texcombine_coeff2_a; \n"
#endif
"#endif //TMU >= 4 \n"
"#endif //TMU >= 3 \n"
"#endif //TMU >= 2 \n"
"#endif //TMU >= 1 \n"
#if !OGLSHADER_FULL_VARIATION
"uniform vec4 ccombine_source; \n"
"uniform vec4 ccombine_factor; \n"
"uniform vec4 ccombine_coeff; \n"
"uniform vec4 acombine_source; \n"
"uniform vec4 acombine_factor; \n"
"uniform vec4 acombine_coeff; \n"
"uniform vec4 cinvert; \n"
"uniform vec4 ainvert; \n"
#endif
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
"    texcoord0 = vec4(clamp(st0.xy,-99999.0,99999.0), 0.0, 1.0);  \n"
//note: it can be pre-divided by w in vs, but for glide3x clip space compatibility, the divide will be performed in fs.
"    texcoord0.w = mix(oow, clamp(q0,0.0,1.0), stwdiff0.x);  \n" //GR_STWHINT_W_DIFF_TMU0
"#if TMU >= 2 \n"
"    texcoord1 = vec4(mix(texcoord0.xy, st1.xy, stwdiff1.y)*wh1.xy, 0.0, 1.0);  \n" //GR_STWHINT_ST_DIFF_TMU1
"    texcoord1.w = mix(oow, q1, stwdiff1.x);  \n" //GR_STWHINT_W_DIFF_TMU1
"#endif //TMU >= 2\n"
"    texcoord0.xy *= wh0.xy; \n"
"#endif //TMU >= 1\n";

//stwdiff0.w for clip coords. in clip coords, xyz ranges [-w, w], color ranges [0,1], texcoords (STn,Qn) ranges [0,1] (if non-repeat),
//xy are handled by viewport on CPU side, texcoords are handled on CPU side (wh* set to 1).
const char vs3x[] =
"#line 2001 \n"
"void main() { \n"
"    misc.x = mix(pos_z * 0.0000152587890625 * 2.0 - 1.0, pos_z, stwdiff0.w); \n" //iterated z
"    misc.y = clamp(1.0 / pos_q, 2.0, 65535.0); \n" //W
"    vcolor = mix(vec4(color.rgb, color_a) * mix(0.00392157, 1.0, stwdiff0.w), pcolor.bgra, stwdiff0.z); \n"
"    gl_Position.xy = position.xy * viewport.xy + viewport.zw; \n"
"    float w = mix(1.0, pos_w, stwdiff0.w); \n"
"    gl_Position.z = mix((-2.0*pos_q+1.0)*w, misc.x, stwdiff0.y); \n" /// z/w selection for depth: utilize stwdiff0
"    gl_Position.w = w; \n"
"#if TMU >= 1 \n"
    //OpenGL ICD prefers TMU1 when clients uses 1 tmus, and the texcoords of TMU0
    //may have invalid values (NaNs and extremely large floats), still
    //needs to clamp it. perhaps a clamp on ST1,ST2,ST3 is also needed.
    //like the clamp used for vs2x, here the values of ST0/Q0 is not used but it will corrupt ST1/Q1 during mix,
    //even if the mix factor contributes 0 to ST0/Q0.
"    texcoord0 = vec4(clamp(st0.xy,-9999.0,9999.0), 0.0, 1.0);  \n"
"    texcoord0.w = mix(pos_q, clamp(q0, 0.0, 1.0), stwdiff0.x);  \n" //GR_STWHINT_W_DIFF_TMU0
"#if TMU >= 2 \n"
"    texcoord1 = vec4(mix(texcoord0.xy, st1, stwdiff1.y), 0.0, 1.0);  \n" //GR_STWHINT_ST_DIFF_TMU1
"    texcoord1.w = mix(texcoord0.w, q1, stwdiff1.x);  \n" //GR_STWHINT_W_DIFF_TMU1
"#if TMU >= 3 \n"
"    texcoord2 = vec4(mix(texcoord1.xy, st2, stwdiff2.y), 0.0, 1.0);  \n"
"    texcoord2.w = mix(texcoord1.w, q2, stwdiff2.x);  \n"
"#if TMU >= 4 \n"
"    texcoord3 = vec4(mix(texcoord2.xy, st3, stwdiff3.y)*wh3.xy, 0.0, 1.0);  \n"
"    texcoord3.w = mix(texcoord2.w, q3, stwdiff3.x);  \n"
"#endif //TMU >= 4\n"
"   texcoord2.xy *= wh2.xy; \n"
"#endif //TMU >= 3\n"
"    texcoord1.xy *= wh1.xy; \n"
"#endif //TMU >= 2\n"
"    texcoord0.xy *= wh0.xy; \n"
"#endif \n";

const char vs_end[] =
"} \n";

//some clients use GL_REPEAT filtering for screen tile maps, cause bleeding seams for MSAA. shrink texcoords a little bit. (half texel)
const char vs_msaa_fix[] =
"#line 10001 \n"
"#if TMU >= 1 \n"
"   float screen_space0 = step(0.999, texcoord0.w) * step(texcoord0.w, 1.001); \n" //w==1
"   texcoord0.xy += 0.5*wh0.zw * screen_space0* step(texcoord0.xy, vec2(0.0)); \n" //shrink for 0
"   texcoord0.xy -= 0.5*wh0.zw * screen_space0 * step(vec2(1.0), texcoord0.xy); \n" //shrink  for 1

"#if TMU >= 2 \n"
"   float screen_space1 = step(1.0, texcoord1.w) * step(texcoord1.w, 1.0); \n"
"   texcoord1.xy += 0.5*wh1.zw * screen_space1 * step(texcoord1.xy, vec2(0.0)); \n"
"   texcoord1.xy -= 0.5*wh1.zw * screen_space1 * step(vec2(1.0), texcoord1.xy); \n"

"#if TMU >= 3 \n"
"   float screen_space2 = step(1.0, texcoord2.w) * step(texcoord2.w, 1.0); \n"
"   texcoord2.xy += 0.5*wh2.zw * screen_space2 * step(texcoord2.xy, vec2(0.0)); \n"
"   texcoord2.xy -= 0.5*wh2.zw * screen_space2 * step(vec2(1.0), texcoord2.xy); \n"

"#if TMU >= 4 \n"
"   float screen_space3 = step(1.0, texcoord3.w) * step(texcoord3.w, 1.0); \n"
"   texcoord3.xy += 0.5*wh3.zw * screen_space3 * step(texcoord3.xy, vec2(0.0)); \n"
"   texcoord3.xy -= 0.5*wh3.zw * screen_space3 * step(vec2(1.0), texcoord3.xy); \n"
"#endif \n"

"#endif \n"
"#endif \n"
"#endif \n";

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

//color combine
"   #line 4001 \n"
"   vec4 cother = mix(vcolor, const_color, ccombine_source.y); \n"
"#if TMU >= 1 \n"
"    cother = mix(cother, texcolor, ccombine_source.z); \n"
"#endif \n"

//chroma key is compared with "other". 24bit (rgb) color
"float chroma_alpha = 1.0; \n"
"#if CHROMAKEY > 0 \n"
"   float chroma_diff = dot(abs(cother.rgb-chromakey.rgb), vec3(1.0,1.0,1.0)); \n"
"#if MSAA_FIX > 0 \n"
"   chroma_alpha = step(0.0001, chroma_diff); \n"
"#else \n"
"   if( chroma_diff <= 0.0001) \n"
"   { \n"
"       discard; \n"
//"      gl_FragColor = vec4(1.0,0.0,1.0,1.0); return; \n" //debug
"   } \n"
"#endif //MSAA_FIX \n"
"#endif \n"

"   vec4 clocal = mix(vcolor, const_color, ccombine_source.x); \n"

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
"   oColor.a = mix(oColor.a, 1.0-oColor.a, ainvert[3]); \n"
"#if MSAA_FIX > 0 \n"
"   oColor.a = mix(oColor.a, chroma_alpha, fog_option.w); \n"
"#endif \n";

//fog
const char fs_fog[] = 
"#line 5001 \n"
"#if FOG > 0 \n"
"   float log2Wx4 = log2(misc.y)*4.0 - 1.0; \n" //avoid overflow
"   float lerp = fract(log2Wx4); \n"
"   float tablef = mix( fog_table[int(log2Wx4)], fog_table[int(log2Wx4)+1], lerp); \n"
"   float fogf = dot( vec4(vcolor.a, misc.x, tablef, 0), fog_option); \n"
"   oColor.rgb = mix(oColor.rgb, fog_color.rgb, fogf); \n"
"#endif \n";

const char fs_end[] = 
"   gl_FragColor = oColor; \n"
//"   gl_FragColor.a = 0.5; \n"
//alpha blneding should be in linear space, this is incorrect
//an extra pass for gamma correction after rendering is needed
//"   gl_FragColor.rgb = pow(oColor.rgb, 1.0/gamma.rgb); \n"
//"   gl_FragColor.a = oColor.a; \n"
//"#if TMU >= 2 \n gl_FragColor = vec4(texcoord1.xy/texcoord1.w, 0.0, 1.0); \n #else \n gl_FragColor = oColor; \n #endif \n"
//"#if TMU >= 1 \n gl_FragColor = vec4(texcoord0.xy/texcoord0.w, 0.0, 1.0); \n #else \n gl_FragColor = oColor; \n #endif \n"
//"#if TMU == 0 \n gl_FragColor = vec4(1.0, 0.0, 0.0, 1.0); \n #else \n gl_FragColor = oColor; \n #endif \n"
"} \n";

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
    inline const float& operator[](int i) const {return f4[i];}
    inline operator float*() {return f4;}
    inline operator const float*() const {return f4;}
};

static float4 STWDiff[OG_NUM_TMU];
static float4 Viewport;
static float4 ViewportWindow;
static float4 TexCombFactor[14];
static float4 TexCombCoeff[17];
static float4 TexCombAFactor[14];
static float4 TexCombACoeff[17];
static float4 CCombSource;
static float4 CCombFactor[14];
static float4 CCombCoeff[17];
static float4 ACombSource;
static float4 ACombFactor[14];
static float4 ACombCoeff[17];
static float4 CInvert;
static float4 AInvert;
static float4 ChromaKey;
static float4 FogOption;
static float FogTable[GR_FOG_TABLE_SIZE];
static int MSAA_Fix;

struct UniformState
{
#ifdef GLIDE3
    struct VLayout
    {
        FxBool Valid;
        FxBool ClipCoords;
        FxBool PackedARGB;
        VertexLayout STn[OG_NUM_TMU];
        VertexLayout Qn[OG_NUM_TMU];
    }Layout;
#endif

}UniformStat;

class ProgramDB
{
    struct Keywords
    {
#if OGLSHADER_FULL_VARIATION
        unsigned char   TexCombCFn[OG_NUM_TMU];
        unsigned char   TexCombCFa[OG_NUM_TMU];
        unsigned char   TexCombAFn[OG_NUM_TMU];
        unsigned char   TexCombAFa[OG_NUM_TMU];
        unsigned char   TexCombCInvert[OG_NUM_TMU];
        unsigned char   TexCombAInvert[OG_NUM_TMU];

        unsigned char   CCombFn;
        unsigned char   CCombFa;
        unsigned char   CCombLocal;
        unsigned char   CCombOther;
        unsigned char   CCombInvert;
        unsigned char   ACombFn;
        unsigned char   ACombFa;
        unsigned char   ACombLocal;
        unsigned char   ACombOther;
        unsigned char   ACombInvert;
#endif

        unsigned char   Fog;
        unsigned char   ChromaKey;   
        unsigned char   TMUs;
        unsigned char   Reserved;

        Keywords() {memset(this, 0, sizeof(*this));}
        bool operator==(const Keywords& kw) const
        {
            return memcmp(this, &kw, sizeof(*this)) == 0;
        }
		bool operator<(const Keywords& kw) const
		{
			return memcmp(this, &kw, sizeof(*this)) < 0;
		}

        void LoadCurrentState()
        {
#if OGLSHADER_FULL_VARIATION
            #ifdef GLIDE3
            for(int i = 0; i < OG_NUM_TMU; ++i)
            #else
            for(int i = 0; i < GLIDE_NUM_TMU; ++i)
            #endif
            {
                TexCombCFn[i] = Glide.State.TextureCombineCFunction[i];
                TexCombCFa[i] = Glide.State.TextureCombineCFactor[i];
                TexCombAFn[i] = Glide.State.TextureCombineAFunction[i];
                TexCombAFa[i] = Glide.State.TextureCombineAFactor[i];
                TexCombCInvert[i] = Glide.State.TextureCombineRGBInvert[i];
                TexCombAInvert[i] = Glide.State.TextureCombineAInvert[i];
            }

            CCombFn = Glide.State.ColorCombineFunction;
            CCombFa = Glide.State.ColorCombineFactor;
            CCombLocal = Glide.State.ColorCombineLocal;
            CCombOther = Glide.State.ColorCombineOther;
            CCombInvert = Glide.State.ColorCombineInvert;
            ACombFn = Glide.State.AlphaFunction;
            ACombFa = Glide.State.AlphaFactor;
            ACombLocal = Glide.State.AlphaLocal;
            ACombOther = Glide.State.AlphaOther;
            ACombInvert = Glide.State.AlphaInvert;
#endif
            Fog = (Glide.State.FogMode != GR_FOG_DISABLE);
            ChromaKey = (Glide.State.ChromaKeyMode == GR_CHROMAKEY_ENABLE);
            TMUs = OpenGL.ActiveTMUs;
        }
    }; //Keywords

   struct KeywordHash
    {
        size_t operator()(const Keywords& kw) const
#if (__cplusplus >= 201103L)
			noexcept
#endif
        {
            size_t hash = 0;
#if OGLSHADER_FULL_VARIATION
            std::hash<unsigned char> h;
            #ifdef GLIDE3
            for(int i = 0; i < OG_NUM_TMU; ++i)
            #else
            for(int i = 0; i < GLIDE_NUM_TMU; ++i)
            #endif
            {
                hash ^= h(kw.TexCombCFn[i]) + (hash<<6);
                hash ^= h(kw.TexCombCFa[i]) + (hash<<6);
                hash ^= h(kw.TexCombAFn[i]) + (hash<<6);
                hash ^= h(kw.TexCombAFa[i]) + (hash<<6);
                hash ^= h(kw.TexCombCInvert[i]) + (hash<<1);
                hash ^= h(kw.TexCombAInvert[i]) + (hash<<1);
            }
            hash ^= h(kw.CCombFn) + (hash<<6);
            hash ^= h(kw.CCombFa) + (hash<<6);
            hash ^= h(kw.CCombLocal) + (hash<<4);
            hash ^= h(kw.CCombOther) + (hash<<4);
            hash ^= h(kw.CCombInvert) + (hash<<1);

            hash ^= h(kw.ACombFn) + (hash<<6);
            hash ^= h(kw.ACombFa) + (hash<<6);
            hash ^= h(kw.ACombLocal) + (hash<<4);
            hash ^= h(kw.ACombOther) + (hash<<4);
            hash ^= h(kw.ACombInvert) + (hash<<1);

            hash ^= h(kw.Fog) + (hash<<1);
            hash ^= h(kw.ChromaKey) + (hash<<1);
            hash ^= h(kw.TMUs) + (hash<<4);
            hash ^= h(kw.ACombOther) + (hash<<1);
            hash ^= h(kw.ACombInvert) + (hash<<3);
#else
            hash = ((unsigned long)kw.TMUs<<24UL) | ((unsigned long)kw.Reserved<<16UL) | ((unsigned long)kw.Fog<<8UL) | ((unsigned long)kw.ChromaKey);
#endif
            return hash;
        }
    };//KeywordHash

    #if (__cplusplus < 201103L)
    typedef std::map<Keywords, GLProgram> hashed_programs;
	#else
    typedef std::unordered_map<Keywords, GLProgram, KeywordHash> hashed_programs;
    #endif
    
    typedef hashed_programs::iterator iterator;
    hashed_programs m_programs;

public:

    void Load()
    {
        // program binary
    }

    void Save()
    {
        // program binary
    }

    ProgramDB()
    {
        Load();
    }

    ~ProgramDB()
    {

    }

    void Clear()
    {
        for(iterator i = m_programs.begin(); i != m_programs.end(); ++i)
        {
            p_glDeleteObjectARB(i->second.Handle);
        }
        m_programs.clear();
    }

    void MarkUniforms(int mask)
    {
        for(iterator i = m_programs.begin(); i != m_programs.end(); ++i)
        {
            i->second.UniformDirtyMask |= mask & i->second.UniformMask;
        }
    }

    GLProgram* Get()
    {
        Keywords kw;
        kw.LoadCurrentState();
        GLProgram& program =  m_programs[kw];
        if(program.Handle != 0)
            return &program;

        GLProgram* prog = &program;

        char buff[8192];
        const char* pb[1] = {buff};

        GLhandleARB p = p_glCreateProgramObjectARB();
        char* sp = buff;
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#version 110 \n");
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define TMU %d \n", kw.TMUs);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", attributes);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", uniforms);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", varyings);
#ifdef GLIDE3
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", vs3x);
#else
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", vs2x);
#endif
        if(MSAA_Fix || TEXCOORD_FIX)
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", vs_msaa_fix);

        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", vs_end);

        //LOGD(INIT, "%s\n", buff);
        GLhandleARB vs = p_glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);
        int vslen = strlen(buff);
        p_glShaderSourceARB(vs, 1, pb, &vslen);
        p_glCompileshaderARB(vs);
        p_glAttachObjectARB(p, vs);

        sp = buff;
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#version 110 \n");
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define TMU %d \n", kw.TMUs);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define FOG %d \n", kw.Fog);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define CHROMAKEY %d \n", kw.ChromaKey);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define MSAA_FIX %d \n", MSAA_Fix);

#if OGLSHADER_FULL_VARIATION
        for(int i = 0; i < kw.TMUs; ++i)
        {
            const float4& texcombfa = TexCombFactor[kw.TexCombCFa[i]];
            const float4& texcombcoeff = TexCombCoeff[kw.TexCombCFn[i]];
            const float4& texcombafa = TexCombAFactor[kw.TexCombAFa[i]];
            const float4& texcombafn = TexCombACoeff[kw.TexCombAFn[i]];
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define texcombine_factor%d vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", i, 
                texcombfa.x, texcombfa.y, texcombfa.z, texcombfa.w);
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define texcombine_coeff%d vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", i,
                texcombcoeff.x, texcombcoeff.y, texcombcoeff.z, texcombcoeff.w);
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define texcombine_factor%d_a vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", i,
                texcombafa.x, texcombafa.y, texcombafa.z, texcombafa.w);
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define texcombine_coeff%d_a vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", i, 
                texcombafn.x, texcombafn.y, texcombafn.z, texcombafn.w);
        }

        const float4& ccombfa = CCombFactor[kw.CCombFa];
        const float4& ccombcoeff = CCombCoeff[kw.CCombFn];
        const float4& acombfa = ACombFactor[kw.ACombFa];
        const float4& acombcoeff = ACombCoeff[kw.ACombFn];
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define ccombine_source vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", CCombSource.x, CCombSource.y, CCombSource.z, CCombSource.w);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define ccombine_factor vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", ccombfa.x, ccombfa.y, ccombfa.z, ccombfa.w);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define ccombine_coeff vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", ccombcoeff.x, ccombcoeff.y, ccombcoeff.z, ccombcoeff.w);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define acombine_source vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", ACombSource.x, ACombSource.y, ACombSource.z, ACombSource.w);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define acombine_factor vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", acombfa.x, acombfa.y, acombfa.z, acombfa.w);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define acombine_coeff vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", acombcoeff.x, acombcoeff.y, acombcoeff.z, acombcoeff.w);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define cinvert vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", CInvert.x, CInvert.y, CInvert.z, CInvert.w);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define ainvert vec4(%1.1f, %1.1f, %1.1f, %1.1f) \n", AInvert.x, AInvert.y, AInvert.z, AInvert.w);
#endif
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

        for(int a = 0; a < kw.TMUs; ++a)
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

        KeywordHash h;
        prog->id = h(kw);

        p_glLinkProgramARB(p);
        GLsizei len = 0;
        p_glGetInfoLogARB(p, sizeof(buff), &len, buff);
        LOGD(INIT|SHADER, "shader program %x id=%x: %s\n", prog, prog->id, len ? buff : "success");

        p_glDetachObjectARB(p, vs);
        p_glDetachObjectARB(p, fs);
        p_glDeleteObjectARB(vs);
        p_glDeleteObjectARB(fs);

        prog->Handle = p;
        prog->ActiveTMU = kw.TMUs;
        prog->FogEnabled = kw.Fog;
        prog->ChromaKeyEnabled = kw.ChromaKey;
        prog->External = FXFALSE;
        prog->WindowCoords = FXFALSE;

#if !OGLSHADER_FULL_VARIATION
        prog->UniformMask = 0xFFFFFFFF&(~(1L<<SU_GAMMA));
#else
        prog->UniformMask = 0xFFFFFFFF&(~(1L<<SU_GAMMA))&(~(1L<<SU_TEXCOMBINE))&(~(1L<<SU_COLORCOMBINE))&(~(1L<<SU_ALPHACOMBINE));
#endif
        if(!kw.Fog)
            prog->UniformMask &= (~(1L<<SU_FOG))&(~(1L<<SU_FOGTABLE))&(~(1L<<SU_FOGCOLOR));
        // else if(Glide.State.FogMode != GR_FOG_WITH_TABLE)
        //     prog->UniformMask &= (~(1L<<SU_FOGTABLE));
        if(!kw.ChromaKey)
            prog->UniformMask &= (~(1L<<SU_CHROMAKEY)) & (~(1L<<SU_CHROMAKEYVALUE));

        #ifdef GLIDE3
        prog->UniformMask &= ~(1L<<SU_ST_W_DIFF);
        #endif

        prog->UniformDirtyMask = prog->UniformMask;

        p_glUseProgramObjectARB(p);
        prog->STWDiffLoc[0] = p_glGetUniformLocationARB(p, "stwdiff0"); //i=0
        for(int j = 0; j < kw.TMUs; ++j)
        {
            snprintf(buff, sizeof(buff)-1, "stwdiff%d", j);
            prog->STWDiffLoc[j] = p_glGetUniformLocationARB(p, buff);
            LOGD(SHADER, "shader %x stwdiff %d loc: %x\n", prog->id, j, prog->STWDiffLoc[j]);
#if !OGLSHADER_FULL_VARIATION
            snprintf(buff, sizeof(buff)-1, "texcombine_factor%d", j);
            prog->TexCombFactor[j] = p_glGetUniformLocationARB(p, buff);
            snprintf(buff, sizeof(buff)-1, "texcombine_coeff%d", j);
            prog->TexCombCoeff[j] = p_glGetUniformLocationARB(p, buff);
            snprintf(buff, sizeof(buff)-1, "texcombine_factor%d_a", j);
            prog->TexCombAFactor[j] = p_glGetUniformLocationARB(p, buff);
            snprintf(buff, sizeof(buff)-1, "texcombine_coeff%d_a", j);
            prog->TexCombACoeff[j] = p_glGetUniformLocationARB(p, buff);
#endif
            snprintf(buff, sizeof(buff)-1, "wh%d", j);
            prog->WH[j] = p_glGetUniformLocationARB(p, buff);
            LOGD(SHADER, "shader %x wh%d loc: %d\n", prog->id, j, prog->WH[j]);
#if GLIDE3
            p_glUniform4fARB(prog->WH[j], 1, 1, 0, 0);
#endif

            snprintf(buff, sizeof(buff)-1, "tex%d", j);
            GLint texloc = p_glGetUniformLocationARB(p, buff);
            LOGD(SHADER, "shader %x tex%d loc: %d\n", prog->id, j, texloc);
            p_glUniform1iARB(texloc, j);
        }
        for(int k = kw.TMUs; k < OG_NUM_TMU; ++k)
        {
            if(k != 0)
                prog->STWDiffLoc[k] = -1;
            prog->TexCombFactor[k] = -1;
            prog->TexCombCoeff[k] = -1;
            prog->TexCombAFactor[k] = -1;
            prog->TexCombACoeff[k] = -1;
            prog->WH[k] = -1;
        }

        prog->Viewport = p_glGetUniformLocationARB(p, "viewport");
        prog->ChromaKey = p_glGetUniformLocationARB(p, "chromakey");
#if !OGLSHADER_FULL_VARIATION
        prog->CCombSource = p_glGetUniformLocationARB(p, "ccombine_source");
        prog->CCombFactor = p_glGetUniformLocationARB(p, "ccombine_factor");
        prog->CCombCoeff = p_glGetUniformLocationARB(p, "ccombine_coeff");
        prog->ACombSource = p_glGetUniformLocationARB(p, "acombine_source");
        prog->ACombFactor = p_glGetUniformLocationARB(p, "acombine_factor");
        prog->ACombCoeff = p_glGetUniformLocationARB(p, "acombine_coeff");
        prog->CInvert = p_glGetUniformLocationARB(p, "cinvert");
        prog->AInvert = p_glGetUniformLocationARB(p, "ainvert");
#endif
        prog->ConstColor = p_glGetUniformLocationARB(p, "const_color");
        prog->FogColor = p_glGetUniformLocationARB(p, "fog_color");
        prog->FogTable = p_glGetUniformLocationARB(p, "fog_table");
        prog->FogOption = p_glGetUniformLocationARB(p, "fog_option");
        p_glUseProgramObjectARB(0);
        return prog;
    }
}; //ProgramDB


typedef std::vector<GLProgram> ExtProgram;

ExtProgram ExternPrograms;
ProgramDB Programs;
GLProgram* CurrentProgram;

//private functions
void OGLShaders_UpdateUniforms(GLProgram* program);


void OGLShaders_Init()
{
    if(!GLExt.ShaderEnabled)
        return;
    OGLShaders_Close();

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

    memset(&UniformStat, 0, sizeof(UniformStat));

    MSAA_Fix = 0;
    //Note: at this point the FBO may not have inited, read config directly
    if(GLExt.MSAA_Available)
        MSAA_Fix = CFG_GetInt("render.AA");
    MSAA_Fix = MSAA_Fix > 1 ? MSAA_Fix : 0; 
    LOGD(SHADER, "Shader MSAA fix: %d\n", MSAA_Fix);

    //pre-compile shaders
    for(int i = 0; i <= OpenGL.MultiTextureTMUs; ++i)
    {
        OpenGL.ActiveTMUs = i;

        Glide.State.FogMode = GR_FOG_WITH_TABLE;
        Glide.State.ChromaKeyMode = GR_CHROMAKEY_ENABLE;
        Programs.Get();

        Glide.State.FogMode = GR_FOG_DISABLE;
        Glide.State.ChromaKeyMode = GR_CHROMAKEY_ENABLE;
        Programs.Get();

        Glide.State.FogMode = GR_FOG_WITH_TABLE;
        Glide.State.ChromaKeyMode = GR_CHROMAKEY_DISABLE;
        Programs.Get();


        Glide.State.FogMode = GR_FOG_DISABLE;
        Glide.State.ChromaKeyMode = GR_CHROMAKEY_DISABLE;
        Programs.Get();
    }
    OpenGL.ActiveTMUs = 0;

    ExternPrograms.reserve(32);

    //some states may not be dispatched if the value not changed, initial update is needed
    for(int u = 0; u < SU_COUNT; ++u)
    {
        #ifdef GLIDE3
        if(u == SU_ST_W_DIFF) continue;
        #endif
        OGLShaders_UpdateUniform((SHADER_UNIFORMS)u);
    }
    for(int t = 1; t < OpenGL.MultiTextureTMUs; ++t)
        OGLShaders_UpdateUniform(SU_TEXCOMBINE, t);
    LOGD(INIT, "Shader init done.\n");
}

void OGLShaders_UpdateUniform(SHADER_UNIFORMS su, int index)
{
    if(!GLExt.ShaderEnabled)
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
            //LOGD(SHADER, "SU_VIEWPORT %d %d %d %d\n", Glide.State.ClipMinX, Glide.State.ClipMaxX, \
            //        Glide.State.ClipMinY, Glide.State.ClipMaxY);
            if(Glide.State.ClipMaxX != Glide.State.ClipMinX && Glide.State.ClipMaxY != Glide.State.ClipMinY)
            {
                //the viewport is a simplified (2d) orhto matrix
                float w = 1.0f / (float)(FxI32)(Glide.State.ClipMaxX - Glide.State.ClipMinX);
                float h = 1.0f / (float)(FxI32)(Glide.State.ClipMaxY - Glide.State.ClipMinY);
                if(Glide.State.OriginInformation == GR_ORIGIN_UPPER_LEFT)
                    h *= -1.0f;
                ViewportWindow[0] = 2.0f * w;
                ViewportWindow[1] = 2.0f * h;
                ViewportWindow[2] = -(float)(Glide.State.ClipMaxX + Glide.State.ClipMinX) * w;
                ViewportWindow[3] = -(float)(Glide.State.ClipMaxY + Glide.State.ClipMinY) * h;
            }
            #ifdef GLIDE3
            if(Glide.State.v3.CS == GR_CLIP_COORDS)
            {
                Viewport[1] = Viewport[0] = 1;
                Viewport[3] = Viewport[2] = 0;
                if(Glide.State.OriginInformation == GR_ORIGIN_UPPER_LEFT)
                    Viewport[1] *= -1.0f;
            }
            else
            #endif
            {
                Viewport = ViewportWindow;
            }
        break;
        case SU_FOG:
            FogOption[0] = (Glide.State.FogMode == GR_FOG_WITH_ITERATED_ALPHA);
            FogOption[1] = (Glide.State.FogMode == GR_FOG_WITH_ITERATED_Z);
            FogOption[2] = (Glide.State.FogMode == GR_FOG_WITH_TABLE);
            FogOption[3] = 0;
            if(CurrentProgram && CurrentProgram->FogEnabled != (Glide.State.FogMode != GR_FOG_DISABLE))
                CurrentProgram = NULL; //reselect variation
        break;
        case SU_FOGCOLOR:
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
#if OGLSHADER_FULL_VARIATION
            CurrentProgram = NULL;
#endif
        break;
        case SU_COLORCOMBINE:
            CCombSource[0] = (Glide.State.ColorCombineLocal == GR_COMBINE_LOCAL_CONSTANT);
            CCombSource[1] = (Glide.State.ColorCombineOther == GR_COMBINE_OTHER_CONSTANT);
            CCombSource[2] = (Glide.State.ColorCombineOther == GR_COMBINE_OTHER_TEXTURE);
            CCombSource[3] = (Glide.State.ColorCombineFactor >= GR_COMBINE_FACTOR_ONE 
                && Glide.State.ColorCombineFactor <= GR_COMBINE_FACTOR_ONE_MINUS_TEXTURE_ALPHA);
            CInvert[3] = !!Glide.State.ColorCombineInvert;
#if OGLSHADER_FULL_VARIATION
            CurrentProgram = NULL;
#endif
        break;
        case SU_ALPHACOMBINE:
            ACombSource[0] = (Glide.State.AlphaLocal == GR_COMBINE_LOCAL_CONSTANT);
            ACombSource[1] = (Glide.State.AlphaOther == GR_COMBINE_OTHER_CONSTANT);
            ACombSource[2] = (Glide.State.AlphaOther == GR_COMBINE_OTHER_TEXTURE);
            ACombSource[3] = (Glide.State.AlphaLocal == GR_COMBINE_LOCAL_DEPTH);
            AInvert[3] = !!Glide.State.AlphaInvert;
#if OGLSHADER_FULL_VARIATION
            CurrentProgram = NULL;
#endif
        break;
        case SU_CHROMAKEY:
            if(CurrentProgram && (!!CurrentProgram->ChromaKeyEnabled) != OpenGL.ChromaKey )
            {
                LOGD(SHADER, "chroma key changed: %d\n", OpenGL.ChromaKey);
                CurrentProgram = NULL;
            }
        break;
        case SU_CHROMAKEYVALUE:
            ConvertColorF(Glide.State.ChromakeyValue, ChromaKey.x, ChromaKey.y, ChromaKey.z, ChromaKey.w);
            ChromaKey.w = OpenGL.ChromaKey; //use for external shaders. external shader has no variation defines, use dynamic switch.
        break;
        case SU_GAMMA:
        break;
#ifdef GLIDE3
        case SU_VERTEX_LAYOUT:
        case SU_COORD_SPACE:
        {
            if(!UniformStat.Layout.Valid
                || UniformStat.Layout.ClipCoords != (Glide.State.v3.CS == GR_CLIP_COORDS)
                || UniformStat.Layout.PackedARGB != (FxBool)(!!OGLRender.VLInfo.PARGB.enabled)
                || memcmp(UniformStat.Layout.STn, OGLRender.VLInfo.STn, sizeof(UniformStat.Layout.STn)) != 0
                || memcmp(UniformStat.Layout.Qn, OGLRender.VLInfo.Qn, sizeof(UniformStat.Layout.Qn)) != 0
            )
            {
                LOGD(SHADER, "Update vertexlayout and coords space\n");
                UniformStat.Layout.Valid = true;
                UniformStat.Layout.ClipCoords = (Glide.State.v3.CS == GR_CLIP_COORDS);
                UniformStat.Layout.PackedARGB = (FxBool)(!!OGLRender.VLInfo.PARGB.enabled);
                memcpy(UniformStat.Layout.STn, OGLRender.VLInfo.STn, sizeof(UniformStat.Layout.STn));
                memcpy(UniformStat.Layout.Qn, OGLRender.VLInfo.Qn, sizeof(UniformStat.Layout.Qn));

                STWDiff[0][2] = UniformStat.Layout.PackedARGB;
                STWDiff[0][3] = UniformStat.Layout.ClipCoords;
                for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
                {
                    STWDiff[i][0] = !!OGLRender.VLInfo.Qn[i].enabled; //diff w(q)
                    if(i > 0)
                        STWDiff[i][1] = !!OGLRender.VLInfo.STn[i].enabled; //diff st                
                }
            }
            else
                return;
        }
        break;
#endif
        //make compiler happy
        case SU_CONST_COLOR:
        break;
        case SU_COUNT:
        break;
    }

    int mask = (1L<<su) | (su == SU_TEXCOMBINE ? (0x1000000L<<index) : 0);
    for(size_t i = 0; i < ExternPrograms.size(); ++i)
    {
        ExternPrograms[i].UniformDirtyMask |= mask;
        ExternPrograms[i].UniformDirtyMask &= ExternPrograms[i].UniformMask;
    }
    Programs.MarkUniforms(mask);

    // done in apply
    if(CurrentProgram && CurrentProgram->External && CurrentProgram->UniformDirtyMask)
        OGLShaders_UpdateUniforms(CurrentProgram);
}

void OGLShaders_Close()
{
    if(!GLExt.ShaderEnabled)
        return;
    OGLShaders_Disable();
    for(size_t i = 0; i < ExternPrograms.size(); ++i)
    {
        if(ExternPrograms[i].Handle)
            p_glDeleteObjectARB(ExternPrograms[i].Handle);
    }
    ExternPrograms.clear();

    Programs.Clear(); //TODO: now that the shared context is used, keep a background hidden window & context to prevent rebuild shaders

    LOGD(INIT, "shader close done.\n");
}

void OGLShaders_Apply()
{
    if(!GLExt.ShaderEnabled)
        return;

    if(!CurrentProgram || CurrentProgram->ActiveTMU != OpenGL.ActiveTMUs)
    {
        GLProgram* newProg = Programs.Get();
        LOGD(SHADER, "shader program switch: [%x]-tmu%d => [%x]-tmu%d\n", CurrentProgram ? CurrentProgram->id : -1, CurrentProgram ? CurrentProgram->ActiveTMU : -1,
             newProg->id, newProg->ActiveTMU);

        CurrentProgram = newProg;
        p_glUseProgramObjectARB(CurrentProgram->Handle);
    }
    if(CurrentProgram->UniformDirtyMask)
        OGLShaders_UpdateUniforms(CurrentProgram);

#ifdef GLIDE3
    bool updatetexcoords = Glide.State.v3.CS != GR_CLIP_COORDS;
#else
    bool updatetexcoords = true;
#endif

    if(updatetexcoords || MSAA_Fix || TEXCOORD_FIX)
    {
        float4 aspect_texelsize = float4(0,0,0,0);
        if(!updatetexcoords)
            aspect_texelsize[1] = aspect_texelsize[0] = 1.0f;

        for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
        {
            if(updatetexcoords)
                Textures[i]->GetAspect(&aspect_texelsize[1], &aspect_texelsize[0]); //H,W
            if(MSAA_Fix || TEXCOORD_FIX)
            {
                Textures[i]->GetTexelSize(&aspect_texelsize[2], &aspect_texelsize[3]);
                
                if(MSAA_Fix)
                {
                    //FogOption.w used as msaa alpha fix switch
                    FogOption[3] = !OpenGL.Blend && !OpenGL_IsAlphaTest_Enable() || OpenGL.ChromaKey;
                    p_glUniform4fvARB(CurrentProgram->FogOption, 1, FogOption);
                    //LOGD(SHADER, "shader msaa alpha fix: %f\n", FogOption[3]);
                }
            }

            p_glUniform4fvARB(CurrentProgram->WH[i], 1, aspect_texelsize);

            //LOGD(SHADER, "shader %x id=%x tex wh%d: %d - %f %f %f %f\n", CurrentProgram, CurrentProgram->id, i,  \
            //    CurrentProgram->WH[i], aspect_texelsize[0], aspect_texelsize[1], aspect_texelsize[2], aspect_texelsize[3]);
        }
    }
}

void OGLShaders_Disable()
{
    if(!GLExt.ShaderEnabled)
        return;
    CurrentProgram = NULL;
    p_glUseProgramObjectARB(0);
}


void OGLShaders_UpdateUniforms(GLProgram* program)
{
    LOGD(SHADER, "shader %x uniform dirty mask: %x\n", program->id, program->UniformDirtyMask);

    if(program->UniformDirtyMask&(1<<SU_CONST_COLOR))
    {
        p_glUniform4fvARB(program->ConstColor, 1, OpenGL.ConstantColor);
        LOGD(SHADER, "shader %x const color: %x - %f %f %f %f\n", program->id, program->ConstColor, OpenGL.ConstantColor[0], OpenGL.ConstantColor[1], OpenGL.ConstantColor[2], OpenGL.ConstantColor[3]);
    }

    if(program->UniformDirtyMask&(1<<SU_ST_W_DIFF))
    {
        for(int i = 0; i < program->ActiveTMU; ++i)
        {
            p_glUniform4fvARB(program->STWDiffLoc[i], 1, STWDiff[i]);
            LOGD(SHADER, "shader %x [w st] %d diff: %x - [%f %f]\n", program->id, i, program->STWDiffLoc[i], STWDiff[i][0], STWDiff[i][1]);
        }
    }

    if(program->UniformDirtyMask&(1<<SU_ZBUFFER_MODE))
    {
        p_glUniform4fvARB(program->STWDiffLoc[0], 1, STWDiff[0]);
        LOGD(SHADER, "shader %x zbuffer mode: %x - (%f) %f \n", program->id, program->STWDiffLoc[0], STWDiff[0][0], STWDiff[0][1]);
    }

    if(program->UniformDirtyMask&(1<<SU_VIEWPORT))
    {
        const float4& vp = program->WindowCoords ? ViewportWindow : Viewport;
        p_glUniform4fvARB(program->Viewport, 1, vp);
        LOGD(SHADER, "shader %x viewport: %x - %f %f %f %f\n", program->id, program->Viewport, vp[0], vp[1], vp[2], vp[3]);
    }

    if(program->UniformDirtyMask&(1<<SU_FOG))
    {
        p_glUniform4fvARB(program->FogOption, 1, FogOption);
        LOGD(SHADER, "shader %x fog: option=%x [%f %f %f %f]\n", program->id,
            program->FogOption, FogOption[0], FogOption[1], FogOption[2], FogOption[3]);
    }

    if(program->UniformDirtyMask&(1<<SU_FOGCOLOR))
    {
        p_glUniform4fvARB(program->FogColor, 1, OpenGL.FogColor);
        LOGD(SHADER, "shader %x fog: color=%x [%f %f %f %f]\n", program->id, 
            program->FogColor, OpenGL.FogColor[0], OpenGL.FogColor[1], OpenGL.FogColor[2], OpenGL.FogColor[3]);
    }

    if(program->UniformDirtyMask&(1<<SU_FOGTABLE))
    {
        p_glUniform1fvARB(program->FogTable, GR_FOG_TABLE_SIZE, FogTable);
        LOGD(SHADER, "shader %x fogtable: %x\n", program->id, program->FogTable);
    }

#if !OGLSHADER_FULL_VARIATION
    if(program->UniformDirtyMask&(1<<SU_TEXCOMBINE))
    {
        for(int i = 0; i < program->ActiveTMU-1; ++i)
        {
            if(!(program->UniformDirtyMask&(0x1000000L<<i))) continue;

            p_glUniform4fvARB(program->TexCombFactor[i], 1, TexCombFactor[Glide.State.TextureCombineCFactor[i]]);
            p_glUniform4fvARB(program->TexCombCoeff[i], 1, TexCombCoeff[Glide.State.TextureCombineCFunction[i]]);
            p_glUniform4fvARB(program->TexCombAFactor[i], 1, TexCombAFactor[Glide.State.TextureCombineAFactor[i]]);
            p_glUniform4fvARB(program->TexCombACoeff[i], 1, TexCombACoeff[Glide.State.TextureCombineAFunction[i]]);

            LOGD(SHADER, "shader %x tex %d combine factor: %x - %f %f %f %f\n", program->id, i, program->TexCombFactor[i], 
                TexCombFactor[Glide.State.TextureCombineCFactor[i]][0], TexCombFactor[Glide.State.TextureCombineCFactor[i]][1], 
                TexCombFactor[Glide.State.TextureCombineCFactor[i]][2], TexCombFactor[Glide.State.TextureCombineCFactor[i]][3]);
            LOGD(SHADER, "shader %x tex %d combine coeff: %x - %f %f %f %f\n", program->id, i, program->TexCombCoeff[i], 
                TexCombCoeff[Glide.State.TextureCombineCFunction[i]][0], TexCombCoeff[Glide.State.TextureCombineCFunction[i]][1], 
                TexCombCoeff[Glide.State.TextureCombineCFunction[i]][2], TexCombCoeff[Glide.State.TextureCombineCFunction[i]][3]);

            LOGD(SHADER, "shader %x tex %d combine alpha factor: %x - %f %f %f %f\n", program->id, i, program->TexCombAFactor[i], 
                TexCombAFactor[Glide.State.TextureCombineAFactor[i]][0], TexCombAFactor[Glide.State.TextureCombineAFactor[i]][1], 
                TexCombAFactor[Glide.State.TextureCombineAFactor[i]][2], TexCombAFactor[Glide.State.TextureCombineAFactor[i]][3]);
            LOGD(SHADER, "shader %x tex %d combine alpha coeff: %x - %f %f %f %f\n", program->id, i, program->TexCombACoeff[i], 
                TexCombACoeff[Glide.State.TextureCombineAFunction[i]][0], TexCombACoeff[Glide.State.TextureCombineAFunction[i]][1], 
                TexCombACoeff[Glide.State.TextureCombineAFunction[i]][2], TexCombACoeff[Glide.State.TextureCombineAFunction[i]][3]);
        }
        p_glUniform4fvARB(program->CInvert, 1, CInvert);
        p_glUniform4fvARB(program->AInvert, 1, AInvert);
    }

    if(program->UniformDirtyMask&(1<<SU_COLORCOMBINE))
    {
        p_glUniform4fvARB(program->CCombSource, 1, CCombSource);
        p_glUniform4fvARB(program->CCombFactor, 1, CCombFactor[Glide.State.ColorCombineFactor]);
        p_glUniform4fvARB(program->CCombCoeff, 1, CCombCoeff[Glide.State.ColorCombineFunction]);
        p_glUniform4fvARB(program->CInvert, 1, CInvert);

        LOGD(SHADER, "shader %x color combine source: %x - %f %f %f %f\n", program->id, program->CCombSource, CCombSource[0], CCombSource[1], CCombSource[2], CCombSource[3]);
        LOGD(SHADER, "shader %x color combine factor: %x - %f %f %f %f\n", program->id, program->CCombFactor, 
            CCombFactor[Glide.State.ColorCombineFactor][0], CCombFactor[Glide.State.ColorCombineFactor][1], CCombFactor[Glide.State.ColorCombineFactor][2], CCombFactor[Glide.State.ColorCombineFactor][3]);
        LOGD(SHADER, "shader %x color combine coeff: %x - %f %f %f %f\n", program->id, program->CCombCoeff, 
            CCombCoeff[Glide.State.ColorCombineFunction][0], CCombCoeff[Glide.State.ColorCombineFunction][1], CCombCoeff[Glide.State.ColorCombineFunction][2], CCombCoeff[Glide.State.ColorCombineFunction][3]);
    }

    if(program->UniformDirtyMask&(1<<SU_ALPHACOMBINE))
    {
        p_glUniform4fvARB(program->ACombSource, 1, ACombSource);
        p_glUniform4fvARB(program->ACombFactor, 1, ACombFactor[Glide.State.AlphaFactor]);
        p_glUniform4fvARB(program->ACombCoeff, 1, ACombCoeff[Glide.State.AlphaFunction]);
        p_glUniform4fvARB(program->AInvert, 1, AInvert);

        LOGD(SHADER, "shader %x alpha combine source: %x - %f %f %f %f\n", program->id, program->ACombSource, ACombSource[0], ACombSource[1], ACombSource[2], ACombSource[3]);
        LOGD(SHADER, "shader %x alpha combine factor: %x - %f %f %f %f\n", program->id, program->ACombFactor, 
            ACombFactor[Glide.State.AlphaFactor][0], ACombFactor[Glide.State.AlphaFactor][1], ACombFactor[Glide.State.AlphaFactor][2], ACombFactor[Glide.State.AlphaFactor][3]);
        LOGD(SHADER, "shader %x alpha combine coeff: %x - %f %f %f %f\n", program->id, program->ACombCoeff, 
            ACombCoeff[Glide.State.AlphaFunction][0], ACombCoeff[Glide.State.AlphaFunction][1], ACombCoeff[Glide.State.AlphaFunction][2], ACombCoeff[Glide.State.AlphaFunction][3]);
    }
#endif


    if(program->UniformDirtyMask&(1<<SU_CHROMAKEYVALUE))
    {
        p_glUniform4fvARB(program->ChromaKey, 1, ChromaKey);
        LOGD(SHADER, "shader %x chromakey: %x - %f %f %f %f\n", program->id, program->ChromaKey, ChromaKey.x, ChromaKey.y, ChromaKey.z, ChromaKey.w);
    }

    if(program->UniformDirtyMask&(1<<SU_GAMMA))
    {
        p_glUniform4fvARB(program->Gamma, 1, OpenGL.Gamma);
        LOGD(SHADER, "shader %x gamma: %x - %f %f %f\n", program->id, program->Gamma, OpenGL.Gamma[0], OpenGL.Gamma[1], OpenGL.Gamma[2]);
    }

#ifdef GLIDE3
    if( (program->UniformDirtyMask&(1<<SU_VERTEX_LAYOUT)) || (program->UniformDirtyMask&(1<<SU_COORD_SPACE)) )
    {
        if(program->ActiveTMU == 0)
        {
            LOGD(SHADER, "shader3x %x stwdiff0 (force): %f %f %f %f\n", program->id, STWDiff[0][0], STWDiff[0][1], STWDiff[0][2], STWDiff[0][3]);
            p_glUniform4fvARB(program->STWDiffLoc[0], 1, STWDiff[0]); //packed color & clip space for non-TMU shader (ActiveTMU=0)
        }
        
        for(int i = 0; i < program->ActiveTMU; ++i)
        {
            p_glUniform4fvARB(program->STWDiffLoc[i], 1, STWDiff[i]);
            LOGD(SHADER, "shader3x %x stwdiff %d: %f %f %f %f\n", program->id, i, STWDiff[i][0], STWDiff[i][1], STWDiff[i][2], STWDiff[i][3]);

            if((program->UniformDirtyMask&(1<<SU_COORD_SPACE)) && UniformStat.Layout.ClipCoords)
                p_glUniform4fARB(program->WH[i], 1, 1, 0, 0);
        }
    }
#endif

    program->UniformDirtyMask = 0;
}

//**************************************************************
// LFB Functions
//**************************************************************
const char lfb_constant_dither[] =
"mat4 bayermat = mat4( \n"
"    vec4(00.0/16.0, 12.0/16.0, 03.0/16.0, 15.0/16.0), \n"
"    vec4(08.0/16.0, 04.0/16.0, 11.0/16.0, 07.0/16.0), \n"
"    vec4(02.0/16.0, 14.0/16.0, 01.0/16.0, 13.0/16.0), \n"
"    vec4(10.0/16.0, 06.0/16.0, 09.0/16.0, 05.0/16.0)); \n";

const char lfb_vs[] =
"//#version 110 \n"
"void main() { \n"
"    misc.x = gl_Normal.x * 0.0000152590219; \n" //ooz
"    misc.y = clamp(gl_Normal.x, 2.0, 65534.9); \n" //for table fog
"    vcolor = vec4(0,0,0,gl_Normal.y*0.003921568627451); \n"
"    gl_Position.xy = gl_Vertex.xy  * viewport.xy + viewport.zw; \n"
"    gl_Position.z = (misc.x * 2.0 - 1.0); \n"
"    gl_Position.w = 1.0; \n"
"#if TMU >= 1 \n"
"    texcoord0 = vec4(gl_MultiTexCoord0.xy*wh0.xy, 0.0, 1.0);  \n"

"#if FXAA \n"
"   vec2 fragCoord = gl_MultiTexCoord0.xy; \n"
"   texcoords(fragCoord, wh0.xy, v_rgbNW, v_rgbNE, v_rgbSW, v_rgbSE, v_rgbM); \n"
"#endif \n"

"#if TMU >= 2 \n"
"    texcoord1 = vec4(gl_MultiTexCoord1.xy*wh1.xy, 0.0, 1.0);  \n"
"#endif //TMU >= 2\n"
"#endif //TMU >= 1\n"
"} \n";

const char lfb_fs[] =
"#line 1001 \n"
"void main() { \n"
"   vec4 oColor = texture2D(tex0, texcoord0.xy); \n"
"   vec4 c1 = texture2D(tex1, texcoord1.xy); \n"
"   float diff = dot(abs(oColor.rgb-c1.rgb), vec3(1.0,1.0,1.0)); \n"
"   if(diff <= 0.0001) discard; \n"
"   oColor.a *= vcolor.a; \n";

const char lfb_fs_tex1[] = 
"#line 8001 \n"
"void main() { \n"
"#if FXAA \n"
"   vec4 oColor = fxaa(tex0, texcoord0.xy, wh0.xy, v_rgbNW, v_rgbNE, v_rgbSW, v_rgbSE, v_rgbM); \n"
"#else \n"
"   vec4 oColor = texture2D(tex0, texcoord0.xy); \n"
"#endif \n";

const char lfb_fs_chromakey[] =
"   float diff2 = mix(1.0, dot(abs(oColor.rgb-chromakey.rgb), vec3(1.0,1.0,1.0)), chromakey.a); \n"
"   if(diff2 <= 0.0001) discard; \n";

const char lfb_fs_gamma[] =
"   oColor.rgb = pow(oColor.rgb, 1.0/gamma.rgb); \n";

const char lfb_fs_dither[]=
"#line 10001 \n"
"    vec2 screen_pos = texcoord0.xy / wh0.xy; \n"
"    float bayer = bayermat[int(mod(screen_pos.x, 4.0))][int(mod(screen_pos.y, 4.0))]; \n"
"    oColor.rgb = oColor.rgb + 0.1875*(vec3(bayer) - 0.5); \n";

bool OGLShader_GenPrograms(GLProgram* programs[], OGLShader_ExtInfo* info, int count, int maxTexCount)
{
    if(maxTexCount > GLExt.MultiTexCount) //use GL texcount, ignore config
        return false;
    if(!GLExt.ShaderEnabled)
        return false;
    
    char buff[8192];
    const char* pb[1] = {buff};

    int base = ExternPrograms.size();

    for(int i = 0; i < count; ++i)
    {
        GLhandleARB p = p_glCreateProgramObjectARB();
        int texture_count = info[i].texCount;
        int index = base + i;

        char* sp = buff;
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#version 110 \n");
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define TMU %d \n", texture_count);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define FXAA %d \n", info[i].fxaa);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", attributes);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", uniforms);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", varyings);
        if(info[i].fxaa)
        {
            assert(texture_count == 1);
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", fxaa_varings);
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", fxaa_texcoord_function_vs);
        }
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", lfb_vs);
        //LOGD(INIT, "%s\n", buff);
        GLhandleARB vs = p_glCreateShaderObjectARB(GL_VERTEX_SHADER_ARB);
        int vslen = strlen(buff);
        p_glShaderSourceARB(vs, 1, pb, &vslen);
        p_glCompileshaderARB(vs);
        p_glAttachObjectARB(p, vs);

        sp = buff;
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#version 110 \n");
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define TMU %d \n", texture_count);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define FXAA %d \n", info[i].fxaa);
        if(Glide.ColorBits < 32 && OG_DITHER_16BIT /*&& GLExt._GL_EXT_framebuffer_object*/) //without FBO (8888 RT) the bandings can still be partially eliminiated
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", lfb_constant_dither);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", uniforms);
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", varyings);
        if(info[i].fxaa)
        {
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", fxaa_varings);
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", fxaa_fuction_fs);
        }

        if(texture_count == 1)
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", lfb_fs_tex1);
        else
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", lfb_fs);

        if(info[i].chromakey)
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", lfb_fs_chromakey);

        if(info[i].fog)
        {
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "#define FOG 1 \n");
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", fs_fog);
        }

        if(OG_SHADER_GAMMA_CORRECTION)
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", lfb_fs_gamma);

        if(Glide.ColorBits < 32 && OG_DITHER_16BIT /*&& GLExt._GL_EXT_framebuffer_object*/)
            sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", lfb_fs_dither);
        
        sp += snprintf(sp, buff+sizeof(buff)-sp-1, "%s\n", fs_end);

        //LOGD(INIT, "%s\n", buff);
        GLhandleARB fs = p_glCreateShaderObjectARB(GL_FRAGMENT_SHADER_ARB);
        int fslen = strlen(buff);
        p_glShaderSourceARB(fs, 1, pb, &fslen);
        p_glCompileshaderARB(fs);
        p_glAttachObjectARB(p, fs);

        ExternPrograms.push_back(GLProgram());
        ExternPrograms[index].id = 0x01FB0000 | index;
        ExternPrograms[index].External = FXTRUE;
        ExternPrograms[index].WindowCoords = info[i].windowcoords;

        p_glLinkProgramARB(p);
        GLsizei len = 0;
        p_glGetInfoLogARB(p, sizeof(buff), &len, buff);
        LOGD(INIT, "shader ext program %x: %d: %s\n", ExternPrograms[index].id, p, len ? buff : "success");

        p_glDetachObjectARB(p, vs);
        p_glDetachObjectARB(p, fs);
        p_glDeleteObjectARB(vs);
        p_glDeleteObjectARB(fs);

        p_glUseProgramObjectARB(p);
        for(int j = 0; j < texture_count; ++j)
        {
            snprintf(buff, sizeof(buff)-1, "tex%d", j);
            GLint texloc = p_glGetUniformLocationARB(p, buff);
            LOGD(SHADER, "ext shader %x texloc %d: %x\n", ExternPrograms[index].id, j, texloc);
            p_glUniform1iARB(texloc, j);

            snprintf(buff, sizeof(buff)-1, "wh%d", j);
            ExternPrograms[index].WH[j] = p_glGetUniformLocationARB(p, buff);
            ExternPrograms[index].STWDiffLoc[j] = -1;
        }
        for(int k = texture_count; k < OG_NUM_TMU; ++k)
        {
            ExternPrograms[index].STWDiffLoc[k] = -1;
            ExternPrograms[index].TexCombFactor[k] = -1;
            ExternPrograms[index].TexCombCoeff[k] = -1;
            ExternPrograms[index].TexCombAFactor[k] = -1;
            ExternPrograms[index].TexCombACoeff[k] = -1;
            ExternPrograms[index].WH[k] = -1;
        }

        ExternPrograms[index].Viewport = p_glGetUniformLocationARB(p, "viewport");
        ExternPrograms[index].FogOption = p_glGetUniformLocationARB(p, "fog_option");
        ExternPrograms[index].FogColor = p_glGetUniformLocationARB(p, "fog_color");
        ExternPrograms[index].FogTable = p_glGetUniformLocationARB(p, "fog_table");
        ExternPrograms[index].ChromaKey = p_glGetUniformLocationARB(p, "chromakey");
        ExternPrograms[index].ActiveTMU = texture_count;
        ExternPrograms[index].Gamma = p_glGetUniformLocationARB(p, "gamma");
        p_glUniform4fARB(ExternPrograms[index].Gamma, 1, 1, 1, 1);

        ExternPrograms[index].Handle = p;

        ExternPrograms[index].UniformMask = (1L<<SU_VIEWPORT);

        #if OG_SHADER_GAMMA_CORRECTION
        ExternPrograms[index].UniformMask |= (1L<<SU_GAMMA);
        #endif
        if(info[i].fog)
            ExternPrograms[index].UniformMask |= (1L<<SU_FOG) | (1L<<SU_FOGCOLOR) | (1L<<SU_FOGTABLE);
        if(info[i].chromakey)
            ExternPrograms[index].UniformMask |= (1L<<SU_CHROMAKEY) | (1L<<SU_CHROMAKEYVALUE);

        ExternPrograms[index].UniformDirtyMask = ExternPrograms[index].UniformMask;

        programs[i] = &ExternPrograms[index];
    }
    p_glUseProgramObjectARB(0);
    
    return true;
}

void OGLShader_Apply(GLProgram* prog)
{
    LOGD(SHADER|LFB, "shader ext program switch: [%x]-tmu%d => [%x]-tmu%d\n", CurrentProgram ? CurrentProgram->id : -1, CurrentProgram ? CurrentProgram->ActiveTMU : -1,
        prog->id, prog->ActiveTMU);

    CurrentProgram = prog;
    p_glUseProgramObjectARB(prog->Handle);

    if(CurrentProgram->UniformDirtyMask)
        OGLShaders_UpdateUniforms(CurrentProgram);

    float4 wh = float4(0,0,0,0);
    for(int i = 0; i < OpenGL.ActiveTMUs; ++i)
    {
        Textures[i]->GetAspect(&wh[1], &wh[0]); //H,W
        //wh[2] = wh[0];
        //wh[3] = wh[1];
        p_glUniform4fvARB(CurrentProgram->WH[i], 1, wh);
        LOGD(SHADER|LFB, "ext shader %x tex wh %d: %x - %f %f\n", CurrentProgram->id, i, CurrentProgram->WH[i], wh[0], wh[1]);
    }
}
