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
//*              this file was added by crazii, modifed from https://github.com/mattdesl/glsl-fxaa/blob/master/fxaa.glsl
//**************************************************************

/**
Basic FXAA implementation based on the code on geeks3d.com with the
modification that the texture2DLod stuff was removed since it's
unsupported by WebGL.

--

From:
https://github.com/mitsuhiko/webgl-meincraft

Copyright (c) 2011 by Armin Ronacher.

Some rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:

    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.

    * Redistributions in binary form must reproduce the above
      copyright notice, this list of conditions and the following
      disclaimer in the documentation and/or other materials provided
      with the distribution.

    * The names of the contributors may not be used to endorse or
      promote products derived from this software without specific
      prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

//08/2025 changed to string literals and adapted to GLSL110 to work with OpenGlide shaders - by crazii
//the original FXAA 3.11 shader can be found here: https://gist.github.com/kosua20/0c506b81b3812ac900048059d2383126

#ifndef __FXAA_H__
#define __FXAA_H__

const char fxaa_varings[] =
"varying vec2 v_rgbNW; \n"
"varying vec2 v_rgbNE; \n"
"varying vec2 v_rgbSW; \n"
"varying vec2 v_rgbSE; \n"
"varying vec2 v_rgbM; \n";

const char fxaa_texcoord_function_vs[] =
"void texcoords(vec2 fragCoord, vec2 texelsize, \n"
"			out vec2 v_rgbNW, out vec2 v_rgbNE, \n"
"			out vec2 v_rgbSW, out vec2 v_rgbSE, \n"
"			out vec2 v_rgbM) { \n"
"	v_rgbNW = (fragCoord + vec2(-1.0, -1.0)) * texelsize; \n"
"	v_rgbNE = (fragCoord + vec2(1.0, -1.0)) * texelsize; \n"
"	v_rgbSW = (fragCoord + vec2(-1.0, 1.0)) * texelsize; \n"
"	v_rgbSE = (fragCoord + vec2(1.0, 1.0)) * texelsize; \n"
"	v_rgbM = vec2(fragCoord * texelsize); \n"
"} \n";

const char fxaa_fuction_fs[] =
"#line 12001 \n"
"#ifndef FXAA_REDUCE_MIN \n"
"    #define FXAA_REDUCE_MIN   (1.0/ 128.0) \n"
"#endif \n"
"#ifndef FXAA_REDUCE_MUL \n"
"    #define FXAA_REDUCE_MUL   (1.0 / 8.0) \n"
"#endif \n"
"#ifndef FXAA_SPAN_MAX \n"
"    #define FXAA_SPAN_MAX     8.0 \n"
"#endif \n"

//optimized version for mobile, where dependent 
//texture reads can be a bottleneck
"vec4 fxaa(sampler2D tex, vec2 texCoord, vec2 texelsize, \n"
"            vec2 v_rgbNW, vec2 v_rgbNE,  \n"
"            vec2 v_rgbSW, vec2 v_rgbSE,  \n"
"            vec2 v_rgbM) { \n"
"    vec4 color; \n"
"    vec3 rgbNW = texture2D(tex, v_rgbNW).xyz; \n"
"    vec3 rgbNE = texture2D(tex, v_rgbNE).xyz; \n"
"    vec3 rgbSW = texture2D(tex, v_rgbSW).xyz; \n"
"    vec3 rgbSE = texture2D(tex, v_rgbSE).xyz; \n"
"    vec4 texColor = texture2D(tex, v_rgbM); \n"
"    vec3 rgbM  = texColor.xyz; \n"
"    vec3 luma = vec3(0.299, 0.587, 0.114); \n"
"    float lumaNW = dot(rgbNW, luma); \n"
"    float lumaNE = dot(rgbNE, luma); \n"
"    float lumaSW = dot(rgbSW, luma); \n"
"    float lumaSE = dot(rgbSE, luma); \n"
"    float lumaM  = dot(rgbM,  luma); \n"
"    float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE))); \n"
"    float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE))); \n"
"     \n"
"     vec2 dir; \n"
"    dir.x = -((lumaNW + lumaNE) - (lumaSW + lumaSE)); \n"
"    dir.y =  ((lumaNW + lumaSW) - (lumaNE + lumaSE)); \n"
"     \n"
"    float dirReduce = max((lumaNW + lumaNE + lumaSW + lumaSE) * \n"
"                          (0.25 * FXAA_REDUCE_MUL), FXAA_REDUCE_MIN); \n"
"     \n"
"    float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce); \n"
"    dir = clamp(dir * rcpDirMin, vec2(-FXAA_SPAN_MAX, -FXAA_SPAN_MAX), \n"
"              vec2(FXAA_SPAN_MAX, FXAA_SPAN_MAX)) * texelsize; \n"
"     \n"
"    vec3 rgbA = 0.5 * ( \n"
"        texture2D(tex, texCoord + dir * (1.0 / 3.0 - 0.5)).xyz + \n"
"        texture2D(tex, texCoord + dir * (2.0 / 3.0 - 0.5)).xyz); \n"
"    vec3 rgbB = rgbA * 0.5 + 0.25 * ( \n"
"        texture2D(tex, texCoord + dir * -0.5).xyz + \n"
"        texture2D(tex, texCoord + dir * 0.5).xyz); \n"
" \n"
"    float lumaB = dot(rgbB, luma); \n"
"    if ((lumaB < lumaMin) || (lumaB > lumaMax)) \n"
"        color = vec4(rgbA, texColor.a); \n"
"    else \n"
"        color = vec4(rgbB, texColor.a); \n"
"    return color; \n"
"} \n";


#endif