//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*                         Main File
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************

#include <stdio.h>

#include "OpenGlide.h"
#include "GLExtensions.h"
#include "PGTexture.h"
#include "PGUTexture.h"
#include "OGLShaders.h"
#include "OGLFBO.h"

#include "wrapper_config.h"
#include "platform/clock.h"
#include "platform/error.h"

///////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////

int OGLState::state_count;
OGLState* OGLState::states[256];

// Main Structs
GlideStruct     Glide;
OpenGLStructEx  OpenGL;

// Classes
TexDB*          TexDB_Instance;
const TexDB::Record* TexDB_TMU[OG_NUM_TMU];
PGTexture       *Textures[OG_NUM_TMU];
#ifndef GLIDE3
PGUTexture       UTextures;
#endif

// Profiling variables
FxI64           InitialTick;
FxI64           FinalTick;
FxU32           Frame;
double          Fps;
double          FpsAux;

double          ClockFreq;

// Error Function variable
GLIDEERRORFUNCTION ExternErrorFunction;

// Number of Errors
unsigned long NumberOfErrors;

void InitLib( void )
{
    char buff[1024];
    snprintf(buff, sizeof(buff)-1,
        ";Configuration File for %s Version %s\n"
        "[Options]", 
        OG_LIBNAME, OG_LIBVERSION);

    CFG_Init(OG_CFGFILE, buff);

    //skip log (or set an alternative path) for configurator utility, as the utility may be 
    //in a location where logs should not be written, i.e. '/usr/bin' or 'C:\Windows\System32'.
    bool SkipLog = false;
    if(GetGlideEnv() == ENV_CONFIGURATOR)
    {
        SkipLog = true;
        #ifdef WIN32
        GetTempPath(sizeof(buff)-1, buff);
        int len = strlen(buff);
        snprintf(buff+len, sizeof(buff)-1-len, "\\%s", OG_LOGFILE);
        #else
        snprintf(buff, sizeof(buff)-1, "/var/log/%s", OG_LOGFILE);
        #endif
        //printf("logpath=%s", buff);
    }

    if(SkipLog)
    {
        //LOG_Init(buff);
        LOG_EnableChannel(0xFFFFFFFF, false); //disable all
    }
    else
    {
        if(!LOG_Init(OG_LOGFILE)) //log location in client directory
            exit(1);
    }

    #ifdef GLIDE3
    const char* glide_verison = "glide3x";
    #else
    const char* glide_verison = "glide2x";
    #endif
    LOGM(INIT, "***** %s %s - %s *****\n", OG_LIBNAME, OG_LIBVERSION, glide_verison);
    LOGM(INIT,"Configuration file is %s\n", CFG_GetFullPath());
    ClockFreq = ClockFrequency( );
    LOGM(INIT, "Clock Frequency: %-4.2f Mhz\n", ClockFreq / 1000000.0f );
    LOGM(INIT, LOG_SEPARATE );

    OpenGL.WinOpen = 0;
    OpenGL.GlideInit = false;
    NumberOfErrors = 0;

    //NOTE: the cfg use std::set to sort the config entry alphabetically,
    //we need either: save a copy of names in cfg in adding order, or add a prefix to group them together.
    CFG_AddInt("mode.FullScreen", "0: windowed, 1: app controlled, 2: force desktop.", MODE_DESKTOP);
    BEGIN_CFG_METADATA("mode.FullScreen", "Display Mode")
        0, "Windowed",
        1, "Application controlled",
        2, "Fullscreen (desktop)",
    END_CFG_METADATA();

	CFG_AddInt("mode.Scale",  "scale method when mode.FullScreen is not 1.\n"
        "0: use original resolution of app.\n"
        "1: don't keep aspect, just use desktop resolution, will be stretched for wide screen.\n"
        "2: fit either desktop width or height, but not pixel perfect for wide screen, maybe 1 pixel bias.\n"
        "3: integer scale, no precision loss", SCALE_FITASPECT);
    BEGIN_CFG_METADATA("mode.Scale", "Resolution Scale")
        0, "None (original)",
        1, "Streched to fullscreen",
        2, "Keep Aspect ratio",
        3, "Integer scale",
    END_CFG_METADATA();

    CFG_AddInt("render.PrecisionFix", "Fix depth precision for 16 bit depth buffer.\n"
        "Only needed if your desktop color is 16 bit.", 1);

    CFG_AddInt("texture.GenMipMaps", "Generate mipmaps if games don't provide them (legacy support).\n"
        "Disabling it may not work properly for legacy HW (2000 era) which doesn't support texture lod.\n"
        "Not always needed, i.e. 2D textures (2D games or game HUDs).", 0);
    CFG_METADATA_BOOL("texture.GenMipMaps", "Generate Full Mipmaps");

    //CFG_AddInt("texture.IgnorePaletteChange", "", 0);
    CFG_AddInt("texture.Wrap565to5551", "Use 5551 texture format if your HW doesn't support RGB565 (legacy support).", 1);

    snprintf(buff, sizeof(buff)-1, "Texture memory size (MB) for ALL TMUs, range [%d-%d], recommended: %d.",OG_MIN_TMU_BUFFER, OG_MAX_TMU_BUFFER, OG_DEF_TMU_BUFFER);
    CFG_AddInt("glide.tmumemMB", buff, OG_DEF_TMU_BUFFER);
    BEGIN_CFG_METADATA("glide.tmumemMB", "Texture Memory")
        2, "2 MB",
        4, "4 MB",
        8, "8 MB",
        16, "16 MB",
        32, "32 MB",
        64, "64 MB",
    END_CFG_METADATA();

    snprintf(buff, sizeof(buff)-1, "Framebuffer memory size (MB), range [%d-%d], recommended: %d.", OG_MIN_FRAME_BUFFER, OG_MAX_FRAME_BUFFER, OG_DEF_FRAME_BUFFER);
    CFG_AddInt("glide.fbmemMB", buff, OG_DEF_FRAME_BUFFER);
    BEGIN_CFG_METADATA("glide.fbmemMB", "Framebuffer Memory")
        2, "2 MB",
        4, "4 MB",
        8, "8 MB",
        16, "16 MB",
    END_CFG_METADATA();

    CFG_AddInt("glide.SkipSplash", "Skip 3DFX logo on startup", 0);
    CFG_METADATA_BOOL("glide.SkipSplash", "Skip Splash Logo");

    snprintf(buff, sizeof(buff)-1, "Number of TMUs, [1-%d], recommended: %d. (4 may not be recognized by games).", OG_NUM_TMU, OG_DEF_TMU);
    CFG_AddInt("glide.TMUs", buff, OG_DEF_TMU);
    BEGIN_CFG_METADATA("glide.TMUs", "TMU Count")
        1, "1",
        2, "2 (recommended)",
        3, "3",
        4, "4 (not working for games)",
    END_CFG_METADATA();

    CFG_AddInt("glide.UMA", "Enable UMA configuration, framebuffer/TMUs memory are in a unified space (glide3x only) .", 1);

    CFG_AddInt("debug.debugOpenGL", "Debug OpenGL by adding debug message callbacks.", 0);

    CFG_AddInt("render.VSync", "Enable VSync.", 1);
    CFG_METADATA_BOOL("render.VSync", "Enable VSync");

    CFG_AddInt("render.AA", "Enable Anti-Aliasing. 0: disable, 1: FXAA 2: 2xMSAA 4: 4xMSAA.\n"
        "MSAA may not work well for alpha blending or 2D games.", 1);
    BEGIN_CFG_METADATA("render.AA", "Anti-Aliasing")
        0, "Disabled",
        1, "FXAA",
        2, "2x MSAA",
        4, "4x MSAA",
    END_CFG_METADATA();

    //verify existed config
    int texmem = CFG_GetInt("glide.tmumemMB", OG_DEF_TMU_BUFFER);
    int fbmem = CFG_GetInt("glide.fbmemMB", OG_DEF_FRAME_BUFFER);
    int tmus = CFG_GetInt("glide.TMUs", OG_DEF_TMU);
    
    if ( ( texmem < OG_MIN_TMU_BUFFER ) || 
         ( texmem > OG_MAX_TMU_BUFFER ) )
    {
        CFG_SetInt("glide.tmumemMB", OG_DEF_TMU_BUFFER);
    }

    if ( ( fbmem < OG_MIN_FRAME_BUFFER ) || ( fbmem > OG_MAX_FRAME_BUFFER ) )
    {
        CFG_SetInt("glide.fbmemMB", OG_DEF_FRAME_BUFFER);
    }

    if(tmus <= 0 || tmus > OG_NUM_TMU)
        CFG_SetInt("glide.TMUs", OG_DEF_TMU);

    int aa = CFG_GetInt("render.AA");
    if(aa != 0 && aa != 1 && aa != 2 && aa != 4)
    {
        aa = aa <= 0 ? 0 : 1;
        CFG_SetInt("render.AA", aa);
    }
}

bool InitWindow( FxU hWnd )
{
    if ( !InitialiseOpenGLWindow( hWnd, 0, 0,  OpenGL.WindowWidth, OpenGL.WindowHeight ) ) {
        LOGE(INIT, "Failed to Initialise OpenGL Window!\n" );
        return false;
    }

    if ( !strcmp( (char*)glGetString( GL_RENDERER ), "GDI Generic" ) )
        ReportWarning("You are running in a Non-Accelerated OpenGL!!!\nThings can become really slow");

    GLEXT_Init();

    int tmus = CFG_GetInt("glide.TMUs");

    #ifdef GLIDE3
    if(GetGlideEnv() == ENV_DIABLO_II)
    {
        tmus = 1;
        LOGW(INIT, "Diablo II detected, force TMU=1\n");
    }
    OpenGL.MultiTextureTMUs = min(GLExt.MultiTexCount, tmus);
    Glide.VoodooType = ((OpenGL.MultiTextureTMUs>=3 && GLExt._GL_EXT_texture_compression_s3tc && GLExt._GL_EXT_texture_env_combine) ? 4 : 3);
    #else
    OpenGL.MultiTextureTMUs = min(GLExt.MultiTexCount, min(GLIDE_NUM_TMU, tmus));
    Glide.VoodooType = (GetGlideEnv() == ENV_3DFXGL ? 1 : 2); //quake2 (vanilla)'s 3dfxgl doesn't recognize voodoo2
    #endif

    LOGM(INIT, "Enabled TMU count: %d\n", OpenGL.MultiTextureTMUs);

    ////////////////////////////////////////////////////////////////////////////////////
    //pure logs
    LOGM(INIT, LOG_SEPARATE );
    LOGM(INIT, " Setting in Use: \n" );
    LOGM(INIT, LOG_SEPARATE );
    int i = 0, n = CFG_GetCount();
    for(; i < n; ++i)
    {
        const char *name, *val;
        if(CFG_GetEntry(i, &name, &val))
            LOGM(INIT,"%s=%s\n", name, val);
    }
    LOGM(INIT, "MMX is %s\n", GLExt.MMXEnable ? "present" : "not present" );
    LOGM(INIT, LOG_SEPARATE );

    if(GLExt.OGLVersion < OGL_VER_1_1)
    {
        ReportError("Minimal OpenGL version 1.1 is required.");
        exit(1);
    }
    return true;
}

GLvoid APIENTRY OpenGlide_GLDebug(GLenum source, GLenum type, 
   GLuint id, GLenum severity, GLsizei length, 
   const char* message, const GLvoid* userParam)
{
    LOGE(OPENGL_DEBUG, "[OpenGL]: %s\n", message);
}

//*************************************************
//* Initializes OpenGL
//*************************************************
void InitOpenGL( void )
{
    //sync glide states to GL
    LOGD(INIT, "start syncing glide states to GL\n");

    static bool debugGL = GLExt._GL_ARB_debug_output && CFG_GetInt("debug.debugOpenGL");
    if(debugGL)
    {
        LOGD(INIT, "set OpenGL debug message callback.\n");
        glEnable(DEBUG_OUTPUT_SYNCHRONOUS_ARB);
        p_glDebugMessageCallbackARB(OpenGlide_GLDebug, NULL/*userparam*/);
        //by default SEVERITY LOW is not enabled, enable them
        p_glDebugMessageControlARB(GL_DONT_CARE/*DEBUG_SOURCE_API_ARB*/, GL_DONT_CARE/*DEBUG_TYPE_ERROR_ARB*/, DEBUG_SEVERITY_LOW_ARB, 0, NULL, GL_TRUE);
        LOG_EnableChannel(OPENGL_DEBUG, true);
    }
    glShadeModel( GL_SMOOTH );

    glMatrixMode( GL_PROJECTION );
    glLoadIdentity( );

    glMatrixMode( GL_MODELVIEW );
    glLoadIdentity( );

    glPixelStorei( GL_PACK_ALIGNMENT, 2);
    glPixelStorei( GL_UNPACK_ALIGNMENT, 2);
    //always enable scissor tests, client may change clip region using grClipWindow
    glEnable(GL_SCISSOR_TEST);
   
    if(GLExt.ShaderEnabled)
    {
#ifdef GLIDE3
        p_glEnableVertexAttribArrayARB(SHADER3_ATTRIB_XY);
#else
        p_glEnableVertexAttribArrayARB(SHADER2_ATTRIB_XYZ);
        p_glEnableVertexAttribArrayARB(SHADER2_ATTRIB_RGB);
        p_glEnableVertexAttribArrayARB(SHADER2_ATTRIB_OOZ_A_OOW);
#endif
    }
    else
    {
        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_COLOR_ARRAY);

        //moved form GLExtension.cpp to here, because these states need be set for multiple contexts
        //InitOpenGL will be called in CreateContext.
        if (GLExt._GL_EXT_secondary_color)
        {
            glEnable(GL_COLOR_SUM_EXT);
            glEnableClientState(GL_SECONDARY_COLOR_ARRAY_EXT);
        }
            
        if (GLExt._GL_EXT_fog_coord)
        {
            //this will make GL calc fog factor as: fog_factor=(1-z)*color + z*fog_color
            //which is the same as Glide does
            //z (fog_coord) should be normalized to [0,1] to make it work
            glFogi(GL_FOG_COORDINATE_SOURCE_EXT, GL_FOG_COORDINATE_EXT);
            glFogf(GL_FOG_MODE, GL_LINEAR);
            glFogf(GL_FOG_START, 0.0f);
            glFogf(GL_FOG_END, 1.0f);
        }
    }

    //clear textures: after context switch, texture names are reset, and there will be conflicts, i.e.
    //removing existing tex record later will erase newly created client textures!
    //TexDB_Instance->Clear(); //now shared context is used.

    int aux = -1;
    glGetIntegerv(GL_AUX_BUFFERS, &aux);
    LOGD(INIT, "GL_AUX_BUFFERS=%d\n",aux);

    //set states use gl functions
    OpenGL.AlphaReferenceValue = Glide.State.AlphaReferenceValue * D1OVER255;
    OpenGL.AlphaTestFunction = GL_NEVER + Glide.State.AlphaTestFunction;
    OpenGL.DepthBufferWritting = Glide.State.DepthBufferWritting;
    OpenGL.DepthFunction = GL_NEVER + Glide.State.DepthFunction;
    OpenGL.DepthBiasLevel = Glide.State.DepthBiasLevel;
    OpenGL.RenderBuffer = GL_FRONT + Glide.State.RenderBuffer;
    OGLState::apply_all();

    glAlphaFunc( OpenGL.AlphaTestFunction, OpenGL.AlphaReferenceValue );
    glDepthMask(OpenGL.DepthBufferWritting);
    glDepthFunc( OpenGL.DepthFunction );
    glPolygonOffset(OG_SLOPE_BIAS, OpenGL.DepthBiasLevel*OG_BIAS_SCALE );
    OGLFbo.DrawBuffer(OpenGL.RenderBuffer, true); //rebind FBO
    #ifdef GLIDE3
    glDepthRange(Glide.State.v3.depth_range[0] , Glide.State.v3.depth_range[1]);
    #endif

    if(!GLExt.ShaderEnabled)
    {
        ConvertColorF( Glide.State.FogColorValue, 
                OpenGL.FogColor[ 0 ], 
                OpenGL.FogColor[ 1 ], 
                OpenGL.FogColor[ 2 ], 
                OpenGL.FogColor[ 3 ] );
        glFogfv( GL_FOG_COLOR, &OpenGL.FogColor[0] );
    }

    //set complicataed states using glide functions
    OpenGL.Blend = false;
    OpenGL.SrcBlend = 0xFFFFFFFF;
    OpenGL.DstBlend = 0xFFFFFFFF;
    if(p_glBlendFuncSeparateEXT)
    {
        OpenGL.SrcAlphaBlend = 0xFFFFFFFF;
        OpenGL.DstAlphaBlend = 0xFFFFFFFF;
    }
    OpenGL.DepthBufferType = -1;
    OpenGL.Fog = GR_FOG_DISABLE;
    OGLState::apply_all();

    grAlphaBlendFunction( Glide.State.AlphaBlendRgbSf, Glide.State.AlphaBlendRgbDf, 
        Glide.State.AlphaBlendAlphaSf, Glide.State.AlphaBlendAlphaDf );
    grDepthBufferMode(Glide.State.DepthBufferMode);
    grFogMode(Glide.State.FogMode);

    FxU32 clipwindow[4] = {Glide.State.ClipMinX, Glide.State.ClipMinY, Glide.State.ClipMaxX, Glide.State.ClipMaxY};
    Glide.State.ClipMinX = Glide.State.ClipMinY = Glide.State.ClipMaxX = Glide.State.ClipMaxY = 0;
    grClipWindow(clipwindow[0], clipwindow[1], clipwindow[2], clipwindow[3]);

    GrCullMode_t cull = Glide.State.CullMode;
    Glide.State.CullMode = 0xFFFFFFFF;
    grCullMode(cull);

    grColorCombine( Glide.State.ColorCombineFunction, Glide.State.ColorCombineFactor, 
                    Glide.State.ColorCombineLocal, Glide.State.ColorCombineOther, Glide.State.ColorCombineInvert );
    grAlphaCombine( Glide.State.AlphaFunction, Glide.State.AlphaFactor, Glide.State.AlphaLocal, Glide.State.AlphaOther, Glide.State.AlphaInvert );

    //re-bind textures, only needed on context switch
    for(int t = 0; t < OpenGL.MultiTextureTMUs; ++t)
    {
        TexDB_TMU[t] = NULL;
        Textures[t]->InitSampler(); //re-bind sampler object to tu
        if(t < OpenGL.ActiveTMUs)
            Textures[t]->MakeReady();
    }

    #ifdef GLIDE3
    for(int i = 0; i < OG_NUM_TMU; ++i)
    #else
    for(int i = 0; i < GLIDE_NUM_TMU; ++i)
    #endif
    {
        //grTexClampMode & grTexFilterMode updated at the same time, avoid un-inited states
        OpenGL.MinFilterMode[i] = GL_NEAREST; //default: GR_TEXTUREFILTER_POINT_SAMPLED: 0
        OpenGL.MagFilterMode[i] = GL_NEAREST;
        OpenGL.SClampMode[i] = GL_REPEAT; //default GR_TEXTURECLAMP_WRAP:0
        OpenGL.TClampMode[i] = GL_REPEAT;

        GrTextureFilterMode_t minfileter = Glide.State.MinFilterMode[i];
        GrTextureFilterMode_t magfileter = Glide.State.MagFilterMode[i];
        GrTextureClampMode_t sclamp = Glide.State.SClampMode[i];
        GrTextureClampMode_t tclamp = Glide.State.TClampMode[i];
        GrMipMapMode_t mipmapmode = Glide.State.MipMapMode[i];
        FxBool lodblend = Glide.State.LodBlend[i];

        Glide.State.SClampMode[i] = GR_TEXTURECLAMP_WRAP;
        Glide.State.TClampMode[i] = GR_TEXTURECLAMP_WRAP;
        Glide.State.MinFilterMode[i] = GR_TEXTUREFILTER_POINT_SAMPLED;
        Glide.State.MagFilterMode[i] = GR_TEXTUREFILTER_POINT_SAMPLED;
        Glide.State.MipMapMode[i] = -1;
        Glide.State.LodBlend[i] = -1;

        grTexClampMode( GR_TMU0+i, sclamp, tclamp );
        grTexFilterMode( GR_TMU0+i, minfileter, magfileter );
        grTexMipMapMode( GR_TMU0+i, mipmapmode, lodblend );
        grTexCombine( GR_TMU0+i, Glide.State.TextureCombineCFunction[i], Glide.State.TextureCombineCFactor[i],
                    Glide.State.TextureCombineAFunction[i], Glide.State.TextureCombineAFactor[i],
                    Glide.State.TextureCombineRGBInvert[i], Glide.State.TextureCombineAInvert[i] );
    }

    //force update grBufferClear's internal static
    OpenGL.ColorMask = GL_TRUE;
    grBufferClear(0xFFFFFF, 0xFF, 0);
    grBufferClear(0, 0, 0xFFFF);
    glFlush(); //sync front buffer

    OpenGL.ColorMask = Glide.State.ColorMask;
    glColorMask(Glide.State.ColorMask,  Glide.State.ColorMask,  Glide.State.ColorMask, Glide.State.AlphaMask);

    LOGD(INIT, "end syncing glide states to GL\n");
}

//#define TEXTURE DEFAULT

void EnableGLTexture(int tmu, bool enable)
{
    OpenGL.ActiveTMUBits[tmu] = enable;

    if(enable)
    {
        bool cascaded[OG_NUM_TMU] = {false};
        {for(int i = 0; i <= tmu; ++i)
            cascaded[i] = true;}

        for(int i = max(tmu,1); i < OpenGL.MultiTextureTMUs; ++i)
        {
            GrTextureCombineFnc_t cf = Glide.State.TextureCombineCFunction[i-1];
            GrTextureCombineFnc_t af = Glide.State.TextureCombineAFunction[i-1];
            if(cascaded[i-1])
            {
                cascaded[i] = (cf >= GR_COMBINE_FUNCTION_SCALE_OTHER && cf <= GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA)
                            || (af >= GR_COMBINE_FUNCTION_SCALE_OTHER && af <= GR_COMBINE_FUNCTION_SCALE_OTHER_MINUS_LOCAL_ADD_LOCAL_ALPHA);
                cascaded[i] = cascaded[i] && (Glide.State.TextureCombineCFunction[i] != GR_COMBINE_FUNCTION_ZERO 
                    || Glide.State.TextureCombineAFunction[i] != GR_COMBINE_FUNCTION_ZERO);
            }

            if(/*Glide.ValidTMUBits[i-1] &&*/ Glide.ValidTMUBits[i] && cascaded[i-1] && cascaded[i])
            {
                if(i != tmu)
                {
                    LOGD(TEXTURE, "cascade enable texture at tmu: %d, cfn[%d]=%x cfa[%d]=%x\n", i, i-1, cf, i-1, Glide.State.TextureCombineCFactor[i-1]);
                    p_glActiveTextureARB(GL_TEXTURE0_ARB + i);
                    glEnable(GL_TEXTURE_2D);
                }
                OpenGL.ActiveTMUBits[i] = true;

                if(!GLExt.ShaderEnabled)
                {
                    //Note: the Glide combine functions are complicated and some cannot be emulated by fixed function pipline,
                    //here the easiest one (and probably mostly used one) is emulated.
                    //SCALE_OTHER and BLEND_LOCAL can also be emulated.
                    //combine functions are for the (i-1)th TMU, for GL its the current (i).
                    if(cf == GR_COMBINE_FUNCTION_BLEND && GLExt._GL_EXT_texture_env_combine)
                    {
                        glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE_EXT);
                        glTexEnvi( GL_TEXTURE_ENV, GL_COMBINE_RGB_EXT, GL_INTERPOLATE_EXT);
                        glTexEnvi( GL_TEXTURE_ENV, GL_SOURCE0_RGB_EXT, GL_TEXTURE);
                        glTexEnvi( GL_TEXTURE_ENV, GL_SOURCE1_RGB_EXT, GL_PREVIOUS_EXT);

                        switch(Glide.State.TextureCombineCFactor[i-1])
                        {
                            case GR_COMBINE_FACTOR_LOCAL:
                                glTexEnvi( GL_TEXTURE_ENV, GL_SOURCE2_RGB_EXT, GL_PREVIOUS_EXT); //gl prevoius = (i-1) texture unit, glide local for tmu[i-1]
                                glTexEnvi( GL_TEXTURE_ENV, GL_OPERAND2_RGB_EXT, GL_SRC_COLOR);
                                break;
                            case GR_COMBINE_FACTOR_OTHER_ALPHA:
                                glTexEnvi( GL_TEXTURE_ENV, GL_SOURCE2_RGB_EXT, GL_TEXTURE); //other = this texture unit (i)
                                glTexEnvi( GL_TEXTURE_ENV, GL_OPERAND2_RGB_EXT, GL_SRC_ALPHA);
                                break;
                            case GR_COMBINE_FACTOR_LOCAL_ALPHA:
                                glTexEnvi( GL_TEXTURE_ENV, GL_SOURCE2_RGB_EXT, GL_PREVIOUS_EXT);
                                glTexEnvi( GL_TEXTURE_ENV, GL_OPERAND2_RGB_EXT, GL_SRC_ALPHA);
                                break;

                            case GR_COMBINE_FACTOR_ONE_MINUS_LOCAL:
                                glTexEnvi( GL_TEXTURE_ENV, GL_SOURCE2_RGB_EXT, GL_PREVIOUS_EXT);
                                glTexEnvi( GL_TEXTURE_ENV, GL_OPERAND2_RGB_EXT, GL_ONE_MINUS_SRC_COLOR);
                                break;
                            case GR_COMBINE_FACTOR_ONE_MINUS_OTHER_ALPHA:
                                glTexEnvi( GL_TEXTURE_ENV, GL_SOURCE2_RGB_EXT, GL_TEXTURE); //other = this texture
                                glTexEnvi( GL_TEXTURE_ENV, GL_OPERAND2_RGB_EXT, GL_ONE_MINUS_SRC_ALPHA);
                                break;
                            case GR_COMBINE_FACTOR_ONE_MINUS_LOCAL_ALPHA:
                                glTexEnvi( GL_TEXTURE_ENV, GL_SOURCE2_RGB_EXT, GL_PREVIOUS_EXT);
                                glTexEnvi( GL_TEXTURE_ENV, GL_OPERAND2_RGB_EXT, GL_ONE_MINUS_SRC_ALPHA);
                                break;
                        }
                    }
                    else if(cf == GR_COMBINE_FUNCTION_SCALE_OTHER && Glide.State.TextureCombineCFactor[i-1] == GR_COMBINE_FACTOR_ONE)
                    {
                        LOGD(TEXTURE, "texenv %d replace\n", i);
                        //GL_REPLACE will ignore input fragment(vertex) color, needs combine function
                        if(GLExt._GL_EXT_texture_env_combine)
                        {
                            //color*tex[i], ignore tex[0]...tex[i-1]
                            glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE_EXT);
                            glTexEnvi( GL_TEXTURE_ENV, GL_COMBINE_RGB_EXT, GL_MODULATE);
                            glTexEnvi( GL_TEXTURE_ENV, GL_SOURCE0_RGB_EXT, GL_TEXTURE); //texture i
                            glTexEnvi( GL_TEXTURE_ENV, GL_SOURCE1_RGB_EXT, GL_PRIMARY_COLOR_EXT); //vertex color (iterated rgb)
                        }
                        else
                            glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE ); //texenv i
                    }
                    else
                    {
                        LOGD(TEXTURE, "texenv %d modulate\n", i);
                        glTexEnvi( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE ); //texenv i
                    }
                }
            }
            else if(OpenGL.ActiveTMUBits[i])
            {
                if(i != tmu)
                {
                    LOGD(TEXTURE, "cascade disable texture at tmu: %d\n", i);
                    p_glActiveTextureARB(GL_TEXTURE0_ARB + i);
                    glDisable(GL_TEXTURE_2D);
                }
                OpenGL.ActiveTMUBits[i] = false;
            }
        }

        if(OpenGL.ActiveTMUBits[tmu] && Glide.ValidTMUBits[tmu])
        {
            if(OpenGL.MultiTextureTMUs)
                p_glActiveTextureARB(GL_TEXTURE0_ARB + tmu);

            glEnable(GL_TEXTURE_2D);
            LOGD(TEXTURE, "enable texture at tmu: %d\n", tmu);
        }
        else
            OpenGL.ActiveTMUBits[tmu] = false;
    }
    else
    {

        if(tmu != GR_TMU0)
        {
            assert(GLExt._GL_ARB_multitexture && p_glActiveTextureARB); //invalid tmu should be filter out by grTex* functions
            p_glActiveTextureARB(GL_TEXTURE0_ARB + tmu);
        }

        glDisable(GL_TEXTURE_2D);
        LOGD(TEXTURE, "disable texture at tmu: %d\n", tmu);

        //cascade(combine)
        for(int i = tmu+1; i < OpenGL.MultiTextureTMUs; ++i)
        {
            if(OpenGL.ActiveTMUBits[i])
            {
                LOGD(TEXTURE, "cascade disable texture at tmu: %d\n", i);
                p_glActiveTextureARB(GL_TEXTURE0_ARB + i);
                glDisable(GL_TEXTURE_2D);
                OpenGL.ActiveTMUBits[i] = false;
            }
        }
    }

    //always restore to default slot
    if(OpenGL.MultiTextureTMUs)
        p_glActiveTextureARB(GL_TEXTURE0_ARB);

    //careful about ActiveTMUs as for loop ending couter, it may change,
    //usually it's OK
    OpenGL.ActiveTMUs = 0;
    for(int i = 0; i < OG_NUM_TMU; ++i)
    {
        if(OpenGL.ActiveTMUBits[i])
            OpenGL.ActiveTMUs = i+1; //ignore gaps
    }
    LOGD(TEXTURE, "active TMUs: %d\n", OpenGL.ActiveTMUs);
}

//#define GLIDE_DEBUG DEFAULT

void UpdateProjectionViewport(bool viewport)
{
    #ifdef GLIDE3
    bool clipspace = (Glide.State.v3.CS == GR_CLIP_COORDS);
    #else
    bool clipspace = false;
    #endif

    if ( Glide.State.OriginInformation == GR_ORIGIN_LOWER_LEFT )
    {
        if(!GLExt.ShaderEnabled)
        {
            bool projectionvalid = Glide.State.ClipMinX != Glide.State.ClipMaxX && Glide.State.ClipMinY != Glide.State.ClipMaxY;
            if(projectionvalid)
            {
                glMatrixMode( GL_PROJECTION );
                glLoadIdentity();

                if(clipspace)
                    glOrtho( -1, 1, -1, 1, 1, -1 );
                else
                    glOrtho( Glide.State.ClipMinX, Glide.State.ClipMaxX,
                        Glide.State.ClipMinY, Glide.State.ClipMaxY,
                        OpenGL.ZNear, OpenGL.ZFar );

                LOGD(GLIDE_DEBUG, "glOrtho: %d %d %d %d %f %f\n", Glide.State.ClipMinX, Glide.State.ClipMaxX,
                        Glide.State.ClipMinY, Glide.State.ClipMaxY,
                        OpenGL.ZNear, OpenGL.ZFar);
            }
        }

        LOGD(GLIDE_DEBUG, "LowerLeft: glViewport: %d %d %d %d setvp=%d\n", OpenGL.ClipMinX, OpenGL.ClipMinY,
                    OpenGL.ClipMaxX - OpenGL.ClipMinX,
                    OpenGL.ClipMaxY - OpenGL.ClipMinY, viewport);

        if(viewport)
        {
            glViewport( OpenGL.ClipMinX, OpenGL.ClipMinY,
                        OpenGL.ClipMaxX - OpenGL.ClipMinX,
                        OpenGL.ClipMaxY - OpenGL.ClipMinY );

            // Used for the buffer clearing
            glScissor( OpenGL.ClipMinX, OpenGL.ClipMinY,
                   OpenGL.ClipMaxX - OpenGL.ClipMinX,
                   OpenGL.ClipMaxY - OpenGL.ClipMinY );

        }
    }
    else
    {
        if(!GLExt.ShaderEnabled)
        {
            bool projectionvalid = Glide.State.ClipMinX != Glide.State.ClipMaxX && Glide.State.ClipMinY != Glide.State.ClipMaxY;
            if(projectionvalid)
            {
                glMatrixMode( GL_PROJECTION );
                glLoadIdentity();
                
                if(clipspace)
                    glOrtho( -1, 1, 1, -1, 1, -1 );
                else
                    glOrtho( Glide.State.ClipMinX, Glide.State.ClipMaxX,
                        Glide.State.ClipMaxY, Glide.State.ClipMinY,
                        OpenGL.ZNear, OpenGL.ZFar );

                LOGD(GLIDE_DEBUG, "glOrtho: %d %d %d %d %f %f\n", Glide.State.ClipMinX, Glide.State.ClipMaxX,
                        Glide.State.ClipMinY, Glide.State.ClipMaxY,
                        OpenGL.ZNear, OpenGL.ZFar);
            }
        }

        LOGD(GLIDE_DEBUG, "UpperLeft: glViewport: %d %d %d %d setvp=%d\n", OpenGL.ClipMinX, OpenGL.WindowHeight - OpenGL.ClipMaxY,
                    OpenGL.ClipMaxX - OpenGL.ClipMinX,
                    OpenGL.ClipMaxY - OpenGL.ClipMinY, viewport);

        if(viewport)
        {
            glViewport( OpenGL.ClipMinX, OpenGL.WindowHeight - OpenGL.ClipMaxY,
                        OpenGL.ClipMaxX - OpenGL.ClipMinX,
                        OpenGL.ClipMaxY - OpenGL.ClipMinY ); //3dfxvgl passes negative values
            // Used for the buffer clearing
            glScissor( OpenGL.ClipMinX, OpenGL.WindowHeight - OpenGL.ClipMaxY,
                   OpenGL.ClipMaxX - OpenGL.ClipMinX,
                   OpenGL.ClipMaxY - OpenGL.ClipMinY );
        }
    }

    if(viewport)
        OGLShaders_UpdateUniform(SU_VIEWPORT);
}
