#include <stdio.h>
#include "OpenGlide.h"
#include "GLRender.h"
#include "GLExtensions.h"
#include "PGTexture.h"
#include "OGLTables.h"
#include "OGLShaders.h"
#include "platform/error.h"

static int log_init_mask = INIT;

static bool InterpretScreenResolution(GrScreenResolution_t eResolution, FxU32 &width, FxU32 &height)
{
    if ( eResolution > GR_RESOLUTION_400x300 || eResolution < GR_RESOLUTION_MIN)
        return false;

    static const FxU32 windowDimensions[16][3] =
    {
        {  320,  200 }, // GR_RESOLUTION_320x200
        {  320,  240 }, // GR_RESOLUTION_320x240
        {  400,  256 }, // GR_RESOLUTION_400x256
        {  512,  384 }, // GR_RESOLUTION_512x384
        {  640,  200 }, // GR_RESOLUTION_640x200
        {  640,  350 }, // GR_RESOLUTION_640x350
        {  640,  400 }, // GR_RESOLUTION_640x400
        {  640,  480 }, // GR_RESOLUTION_640x480
        {  800,  600 }, // GR_RESOLUTION_800x600
        {  960,  720 }, // GR_RESOLUTION_960x720
        {  856,  480 }, // GR_RESOLUTION_856x480:
        {  512,  256 }, // GR_RESOLUTION_512x256:
        { 1024,  768 }, // GR_RESOLUTION_1024x768:
        { 1280, 1024 }, // GR_RESOLUTION_1280x1024:
        { 1600, 1200 }, // GR_RESOLUTION_1600x1200:
        {  400,  300 }  // GR_RESOLUTION_400x300:
    };
    width  = windowDimensions[eResolution][0];
    height = windowDimensions[eResolution][1];
    return true;
}

static bool InterpretScreenRefresh(GrScreenRefresh_t eRefresh, GLuint &refresh)
{
    if ( eRefresh > GR_REFRESH_120Hz )
        return false;

    static const GLuint windowRefresh[9] =
    {
         60, // GR_REFRESH_60Hz
         70, // GR_REFRESH_70Hz
         72, // GR_REFRESH_72Hz
         75, // GR_REFRESH_75Hz
         80, // GR_REFRESH_80Hz
         90, // GR_REFRESH_90Hz
        100, // GR_REFRESH_100Hz
         85, // GR_REFRESH_85Hz
        120  // GR_REFRESH_120Hz
    };
    
    refresh = windowRefresh[eRefresh];
    return true;
}

//*************************************************
//* Returns the current Glide Version
//*************************************************
FX_ENTRY void FX_CALL
grGlideGetVersion( char version[80] )
{
    LOGD(DONE, "grGlideGetVersion( --- )\n" );
#ifdef GLIDE3
    sprintf( version, "Glide 3.10 - %s %s", OG_LIBNAME, OG_LIBVERSION );
#else
    sprintf( version, "Glide 2.45 - %s %s", OG_LIBNAME, OG_LIBVERSION );
#endif
}

//*************************************************
//* Initializes what is needed
//*************************************************
FX_ENTRY void FX_CALL
grGlideInit( void )
{
    LOGD(INIT, "grGlideInit( )\n" );

    if ( OpenGL.GlideInit )
    {
        grGlideShutdown( );
    }

    ZeroMemory( &Glide, sizeof( GlideStruct ) );
    ZeroMemory( &OpenGL, sizeof( OpenGLStruct ) ); //do not reset MultiTextureTMUs (OpenGLStructEx)
    OpenGL.Gamma[2] = OpenGL.Gamma[1] = OpenGL.Gamma[0] = 1.0f;

    Glide.ActiveVoodoo      = 0;
    Glide.State.VRetrace    = FXTRUE;

    ExternErrorFunction = NULL;

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        RDTSC( FinalTick );
        RDTSC( InitialTick );
        Fps = FpsAux = Frame = 0;
    }

    OpenGL.GlideInit = true;

#ifdef GLIDE3
    Glide.State.v3.depth_range[0] = 0.0f;
    Glide.State.v3.depth_range[1] = 1.0f;
#endif

    static bool FristTimeTest = true; //only call once
    //init window (testing mode) to fully init glext related values, i.e. OpenGL.MultiTextureTMUs
    //this is because glGetString() only works when a window&context is present.
    //this also added the related config entry to config file
    if(FristTimeTest)
    {
        LOGD(INIT, "firs time testing mode for GL extensions.\n");
        int mask = LOG_EnableChannel(INIT, false); //silent
        OpenGL.WindowWidth = OpenGL.WindowHeight = 1;
        InitWindow(CREATE_WINDOW_TESTINGMODE);
        FinaliseOpenGLWindow();
        LOG_EnableChannel(INIT, !!(mask&INIT));
        LOGD(INIT, "firs time testing mode done.\n");
        FristTimeTest = false;
    }

    OGLTables_InitCombine();
    OGLTables_InitTexture();
    RenderInitialize( );

    Glide.TexMemBytes = CFG_GetInt("glide.tmumemMB") * OpenGL.MultiTextureTMUs * 1024 * 1024;
    Glide.FBMemBytes = CFG_GetInt("glide.fbmemMB") * 1024 * 1024;

    TexDB_Instance = new TexDB(Glide.TexMemBytes);
    if ( TexDB_Instance == NULL || TexDB_Instance->GetMem() == NULL)
    {
        LOGE(INIT, "%s\n", "Cannot allocate enough memory for Texture Buffer." );
        ReportError("Cannot allocate enough memory for Texture Buffer.");
        exit(1);
    }
    
    for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
        Textures[i] = new PGTexture( i, TexDB_Instance );

    for(int a = 0; a < sizeof(Glide.FogTableData)-64; ++a)
    {
        if( (((FxU)(&Glide.FogTableData[a]))&0x3F) == 0)
        {
            Glide.FogTable = &Glide.FogTableData[a];
            break;
        }
    }

    LOGD(INIT, "grGlideInit done\n" );
}

//*************************************************
//* Finishes everything
//*************************************************
FX_ENTRY void FX_CALL
grGlideShutdown( void )
{
    if ( !OpenGL.GlideInit )
    {
        return;
    }

    OpenGL.GlideInit = false;

    LOGD(INIT, LOG_SEPARATE);
    LOGD(INIT|DONE, "grGlideShutdown()\n" );

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
    {
        RDTSC( FinalTick );
        Fps = (float) Frame * ClockFreq / FpsAux;
        LOGD(GLIDE_DEBUG, "FPS = %f\n", Fps);
    }

    RenderFree( );
    
    #ifdef GLIDE3
    GrContext_t context = (GrContext_t)GetContext();
    if(context)
        grSstWinClose(context);
    #else
    grSstWinClose( );
    #endif
    DeleteAllContexts();

    for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
    {
        delete Textures[i];
        Textures[i] = NULL;
    }
    delete TexDB_Instance;
    TexDB_Instance = NULL;

    LOGD(INIT|DONE, "grGlideShutdown done\n" );
#if GLIDE3
    //dirty hack for NFS3 exit (probably WINE 10.7 only). exit will dect static C/C++ objects so CFG_Close() may not save configs properly
    if(context)
    {
        LOGD(INIT, "calling exit()\n");
        exit(0);
    }
#endif
}

//*************************************************
//* Sets all Glide State Variables
//*************************************************
FX_ENTRY void FX_CALL
grGlideSetState( const GrState *state )
{
    LOGD(PARTDONE, "grGlideSetState( --- )\n" );

    const GlideState& StateTemp = *(const GlideState*)state;

    Glide.State.ColorFormat = StateTemp.ColorFormat;

    grRenderBuffer( StateTemp.RenderBuffer );
    grDepthBufferMode( StateTemp.DepthBufferMode );
    grDepthBufferFunction( StateTemp.DepthFunction );
    grDepthMask( StateTemp.DepthBufferWritting );
    grDepthBiasLevel( StateTemp.DepthBiasLevel );
    grDitherMode( StateTemp.DitherMode );
    grChromakeyValue( StateTemp.ChromakeyValue );
    grChromakeyMode( StateTemp.ChromaKeyMode );
    grAlphaTestReferenceValue( StateTemp.AlphaReferenceValue );
    grAlphaTestFunction( StateTemp.AlphaTestFunction );
    grColorMask( StateTemp.ColorMask, StateTemp.AlphaMask );
    grConstantColorValue( StateTemp.ConstantColorValue );
    grFogColorValue( StateTemp.FogColorValue );
    grFogMode( StateTemp.FogMode );
    grCullMode( StateTemp.CullMode );
    grColorCombine( StateTemp.ColorCombineFunction, StateTemp.ColorCombineFactor, 
                    StateTemp.ColorCombineLocal, StateTemp.ColorCombineOther, StateTemp.ColorCombineInvert );
    grAlphaCombine( StateTemp.AlphaFunction, StateTemp.AlphaFactor, StateTemp.AlphaLocal, StateTemp.AlphaOther, StateTemp.AlphaInvert );

    #ifdef GLIDE3
    for(int i = 0; i < OG_NUM_TMU; ++i)
    #else
    for(int i = 0; i < GLIDE_NUM_TMU; ++i)
    #endif
    {
        grTexClampMode( GR_TMU0+i, StateTemp.SClampMode[i], StateTemp.TClampMode[i] );
        grTexFilterMode( GR_TMU0+i, StateTemp.MinFilterMode[i], StateTemp.MagFilterMode[i] );
        grTexMipMapMode( GR_TMU0+i, StateTemp.MipMapMode[i], StateTemp.LodBlend[i] );
        grTexCombine( GR_TMU0+i, StateTemp.TextureCombineCFunction[i], StateTemp.TextureCombineCFactor[i],
                    StateTemp.TextureCombineAFunction[i], StateTemp.TextureCombineAFactor[i],
                    StateTemp.TextureCombineRGBInvert[i], StateTemp.TextureCombineAInvert[i] );
    }
    grAlphaBlendFunction( StateTemp.AlphaBlendRgbSf, StateTemp.AlphaBlendRgbDf, StateTemp.AlphaBlendAlphaSf, StateTemp.AlphaBlendAlphaDf );
    grClipWindow( StateTemp.ClipMinX, StateTemp.ClipMinY, StateTemp.ClipMaxX, StateTemp.ClipMaxY );
//  grSstOrigin( StateTemp.OriginInformation );
}

//*************************************************
//* Gets all Glide State Variables
//*************************************************
FX_ENTRY void FX_CALL
grGlideGetState( GrState *state )
{
    LOGD(PARTDONE, "grGlideGetState( --- )\n" );

    CopyMemory( state, &Glide.State, sizeof( GlideState ) );
}

//*************************************************
FX_ENTRY void FX_CALL
grGlideShamelessPlug( const FxBool on )
{

    LOGD(DONE, "grGlideShamelessPlug( %d )\n", on );

}

//*************************************************
//* Returns the number of Voodoo Boards Instaled
//*************************************************
#ifndef GLIDE3
FX_ENTRY FxBool FX_CALL
grSstQueryBoards( GrHwConfiguration *hwConfig )
{
    LOGD(DONE, "grSstQueryBoards( --- )\n" );

    ZeroMemory( hwConfig, sizeof(GrHwConfiguration) );
    hwConfig->num_sst = 1;

    return FXTRUE;
}
#endif

//*************************************************
#ifdef GLIDE3
FX_ENTRY GrContext_t FX_CALL
#else
FX_ENTRY FxBool FX_CALL
#endif
grSstWinOpen(   FxU hwnd,
                GrScreenResolution_t res,
                GrScreenRefresh_t ref,
                GrColorFormat_t cformat,
                GrOriginLocation_t org_loc,
                int num_buffers,
                int num_aux_buffers )
{
    LOGD(DONE|INIT, "grSstWinOpen( %x, %x, %d, %d, %d, %d, %d )\n",
        hwnd, res, ref, cformat, org_loc, num_buffers, num_aux_buffers );

    #ifdef GLIDE3
    ++OpenGL.WinOpen;
    #else
    if ( OpenGL.WinOpen )
        grSstWinClose( );
    OpenGL.WinOpen = 1;
    #endif

    bool useCustomRes = (res&0x1000) && Glide.WindowWidth != 0 && Glide.WindowHeight != 0;
    if (!(useCustomRes || InterpretScreenResolution(res, Glide.WindowWidth, Glide.WindowHeight)))
    {
        LOGE(GLIDE_DEBUG|DEFAULT, "grSstWinOpen: res = GR_RESOLUTION_NONE\n" );
        return FXFALSE;
    }

    if (!InterpretScreenRefresh(ref, OpenGL.Refresh))
    {
        LOGD(GLIDE_DEBUG, "grSstWinOpen: Refresh Incorrect\n" );
        return FXFALSE;
    }

    int cfg_fullscreen = CFG_GetInt("mode.FullScreen");
    int resolution = CFG_GetInt("mode.Resolution");

    // Initing OpenGL Window
    OpenGL.WindowWidth = Glide.WindowWidth;
    OpenGL.WindowHeight = Glide.WindowHeight;
    ChangeDesktopResolution(OpenGL.DesktopWidth, OpenGL.DesktopHeight, cfg_fullscreen);
    //double check sizes for safety, if desktop settings changed by clients already
    if(OpenGL.DesktopWidth < Glide.WindowWidth)
        OpenGL.DesktopWidth = Glide.WindowWidth;
    if(OpenGL.DesktopHeight < Glide.WindowHeight)
        OpenGL.DesktopHeight = Glide.WindowHeight;

	OpenGL.ScaleX = OpenGL.ScaleY = 1;
	OpenGL.ViewOffsetX = OpenGL.ViewOffsetY = 0;
    //TODO: numbers are not readable in code, change to string?
    if((cfg_fullscreen == 2 || cfg_fullscreen == 0) && resolution != 0) //also scale for windowed mode
    {
        int scalemode = CFG_GetInt("mode.Scale");
        //LOGD(INIT, "scalemode=%d\n", scalemode);

        if(scalemode == 0) //don't keep aspect ratio, fit whole screen
        {
            OpenGL.WindowWidth = OpenGL.DesktopWidth;   //taskbar and window borders
            OpenGL.WindowHeight = OpenGL.DesktopHeight; //will be adjusted in GetDesktopResolution.
        }
        else if(scalemode == 1) //fit w or h
        {
            FxU32 h = (float)OpenGL.DesktopWidth * (float)Glide.WindowHeight / (float)Glide.WindowWidth;
            FxU32 w = (float)OpenGL.DesktopHeight * (float)Glide.WindowWidth / (float)Glide.WindowHeight;
            if(w > OpenGL.DesktopWidth)
            {
                OpenGL.WindowWidth = OpenGL.DesktopWidth;
                OpenGL.WindowHeight = h;
            }
            else
            {
                OpenGL.WindowWidth = w;
                OpenGL.WindowHeight = OpenGL.DesktopHeight;
            }
        }
        else //if(scalemode == 2) //integer scale
        {
            FxU32 scale = 2;
            while(Glide.WindowWidth*scale <= OpenGL.DesktopWidth && Glide.WindowHeight*scale <= OpenGL.DesktopHeight) ++scale;
            OpenGL.ScaleX = OpenGL.ScaleY = --scale;
            OpenGL.WindowWidth = Glide.WindowWidth*scale;
            OpenGL.WindowHeight = Glide.WindowHeight*scale;
        }

        OpenGL.ScaleX = OpenGL.WindowWidth / (float)Glide.WindowWidth;
        OpenGL.ScaleY = OpenGL.WindowHeight / (float)Glide.WindowHeight;
    }
    OpenGL.ViewWidth = OpenGL.WindowWidth;
    OpenGL.ViewHeight = OpenGL.WindowHeight;
    if(cfg_fullscreen == 2)
    {
        OpenGL.ViewOffsetX = (OpenGL.DesktopWidth-OpenGL.WindowWidth)/2;
        OpenGL.ViewOffsetY = (OpenGL.DesktopHeight-OpenGL.WindowHeight)/2;
        OpenGL.WindowWidth = OpenGL.DesktopWidth;
        OpenGL.WindowHeight = OpenGL.DesktopHeight;
    }

    LOGD(INIT, "res: dw=%d dh=%d, ow=%d, oh=%d, vw=%d, vh=%d, gw=%d, gh=%d x=%d, y=%d sx=%f, sy=%f\n", OpenGL.DesktopWidth, OpenGL.DesktopHeight, 
        OpenGL.WindowWidth, OpenGL.WindowHeight, OpenGL.ViewWidth, OpenGL.ViewHeight, Glide.WindowWidth, Glide.WindowHeight, OpenGL.ViewOffsetX, OpenGL.ViewOffsetY,
        OpenGL.ScaleX, OpenGL.ScaleY);
    
    if ( !InitWindow( hwnd ) )
    {
        return FXFALSE;
    }

    OpenGL.WaitSignal = (int)( 1000 / OpenGL.Refresh );

    OpenGL.ClipMinX = 0;
    OpenGL.ClipMinY = 0;
    OpenGL.ClipMaxX = OpenGL.WindowWidth;
    OpenGL.ClipMaxY = OpenGL.WindowHeight;

    const char* cfmt_str[] = {"ARGB", "ABGR", "RGBA", "BGRA"};
    LOGM(INIT, "color format=%s\n", cfmt_str[cformat]);

    if(org_loc == GR_ORIGIN_ANY) org_loc = GR_ORIGIN_LOWER_LEFT;//probably not needed
    org_loc = CLAMP(org_loc, 0, 1);
    const char* origin_str[] = {"UPPER_LEFT", "LOWER_LEFT",};
    LOGM(INIT, "origin=%s\n", origin_str[org_loc]);

    Glide.State.ColorFormat = cformat;
    Glide.NumBuffers        = num_buffers;
    Glide.AuxBuffers        = num_aux_buffers;
    //initial clip window. it will take effect in InitOpenGL()
    Glide.State.ClipMinX = Glide.State.ClipMinY = 0;
    Glide.State.ClipMaxX = Glide.WindowWidth;
    Glide.State.ClipMaxY = Glide.WindowHeight;
    Glide.AlphaBuffering = false;
    Glide.AlphaBuffered = false;
    Glide.DepthBuffered = false;

    //initial black window
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    SwapBuffers(0);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    SwapBuffers(0);

    // Initializing Glide and OpenGL
    InitOpenGL( );

    LOGD(DONE, "----Start of grSstWinOpen()\n" );

    for(int k = 0; k < OpenGL.MultiTextureTMUs; ++k)
    {
        Textures[k]->Reset();
        Textures[k]->InitSampler();
        //OpenGL_EnableTMU(k, false);
    }
    RenderReset(); //cleanup OGLRender states.

    // All should be disabled
    //depth buffering, fog, chroma-key, alpha blending, alpha testing

    //grSstOrigin( org_loc );
    Glide.State.OriginInformation = org_loc;
    grChromakeyMode( GR_CHROMAKEY_DISABLE );
    grFogMode( GR_FOG_DISABLE );
    grCullMode( GR_CULL_DISABLE );
    grRenderBuffer( GR_BUFFER_BACKBUFFER );
    grAlphaTestFunction( GR_CMP_ALWAYS );
    grDitherMode( GR_DITHER_4x4 );
    grColorCombine( GR_COMBINE_FUNCTION_SCALE_OTHER,
                    GR_COMBINE_FACTOR_ONE,
                    GR_COMBINE_LOCAL_ITERATED,
                    GR_COMBINE_OTHER_ITERATED,
                    FXFALSE );
    grAlphaCombine( GR_COMBINE_FUNCTION_SCALE_OTHER,
                    GR_COMBINE_FACTOR_ONE,
                    GR_COMBINE_LOCAL_NONE,
                    GR_COMBINE_OTHER_CONSTANT,
                    FXFALSE );
    for(int j = 0; j < OG_NUM_TMU; ++j)
    {
        grTexClampMode( GR_TMU0+j, GR_TEXTURECLAMP_WRAP, GR_TEXTURECLAMP_WRAP );
        grTexMipMapMode( GR_TMU0+j, GR_MIPMAP_DISABLE, FXFALSE );
        grTexFilterMode( GR_TMU0+j, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR );
        grTexCombine( GR_TMU0+j,GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE,
                GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_NONE, FXFALSE, FXFALSE );
    }
    grAlphaControlsITRGBLighting( FXFALSE );
    grAlphaBlendFunction( GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO );
    grColorMask( FXTRUE, FXFALSE );
    grDepthMask( FXFALSE );
    grDepthBufferMode( GR_DEPTHBUFFER_DISABLE );
    grDepthBufferFunction( GR_CMP_LESS );

    //(chroma-key value, alpha test reference, constant depth value,
    //constant alpha value, etc.) and pixel rendering statistic counters 
    //are initialized to 0x00.
    grChromakeyValue( 0x00 );
    grAlphaTestReferenceValue( 0x00 );
    grDepthBiasLevel( 0x00 );
    grFogColorValue( 0x00 );
    grConstantColorValue( 0xFFFFFFFF );
    grClipWindow( 0, 0, Glide.WindowWidth, Glide.WindowHeight );
#ifndef GLIDE3
    grHints( GR_HINT_STWHINT, 0 );
    grGammaCorrectionValue( 1.0f );
#else
    Glide.State.v3.CS = GR_WINDOW_COORDS;
    //grReset(GR_VERTEX_PARAMETER); //- some client don't set vertex layout on repeated grSstWinOpen, keep as it is.
    Glide.v3.VLayoutDirty = TRUE;   //just mark vertex layout dirty to update attrib bindings in new context.
    grDepthRange(0.0f, 1.0f);
    guGammaCorrectionRGB(1.0f, 1.0f, 1.0f);
#endif

    OGLShaders_Init(); //MUST be inited before LFB_Open
    LFB_Open();

    LOGD(DONE, "----End of grSstWinOpen()\n" );

    glFinish( ); //in case context switched early without execute, LFB tex upload is not working.

    // Show the splash screen? (code copied from the linux driver src)
    const char* env;
    static int SkipSplash = CFG_GetInt("glide.SkipSplash", 0) || ((env=getenv("FX_GLIDE_NO_SPLASH")) != NULL && atoi(env));
    if (!SkipSplash)
    {
        LOGD(INIT, "grSplash\n" );
        grSplash(0.0f, 0.0f, 
            static_cast<float>(Glide.WindowWidth),
            static_cast<float>(Glide.WindowHeight),
            0);
        // The splash screen is displayed once, and because the
        // internal config is reinitialised each time grWinOpen()
        // is called, the value must be reset in the user config
        SkipSplash = 1;
        LOGD(INIT, "grSplash done\n" );
        TexDB_Instance->Clear(); //clear (splash) texture records.
    }

    LOGD(INIT, "grSstWinOpen done context=%x\n", GetContext() );

    LOGM(INIT, LOG_SEPARATE );
    LOGM(INIT, "** Glide Calls **\n" );
    LOGM(INIT, LOG_SEPARATE );

    return (GrContext_t)GetContext();
}

//*************************************************
//* Close the graphics display device
//*************************************************
#ifdef GLIDE3
FX_ENTRY FxBool FX_CALL
grSstWinClose( GrContext_t context )
#else
FX_ENTRY void FX_CALL
grSstWinClose( void )
#endif
{
    #ifdef GLIDE3
    LOGD(INIT, "grSstWinClose( %x ) %d\n", context, OpenGL.WinOpen );
    if ( OpenGL.WinOpen > 1 )
    {
        if(OpenGL.WinOpen)
            --OpenGL.WinOpen;
        bool ret = DeleteContext(context);
        LOGD(INIT, "grSstWinClose done: %s.\n", ret ? "TRUE" : "FALSE");
        if(ret)
            return ret;
    }
    if((--OpenGL.WinOpen) < 0)
        return FXTRUE;
    #else
    LOGD(INIT, "grSstWinClose() - %d\n", OpenGL.WinOpen);
    if(!OpenGL.WinOpen)
        return;
    OpenGL.WinOpen = 0;
    #endif

    LOG_EnableChannel(INIT, !!(log_init_mask&INIT));

    LOGD(GLIDE_DEBUG, LOG_SEPARATE );
    LOGD(GLIDE_DEBUG, "** Debug Information **\n" );
    LOGD(GLIDE_DEBUG, LOG_SEPARATE );
    LOGD(GLIDE_DEBUG, "MaxTriangles in Frame = %d\n", OGLRender.MaxTriangles );
    LOGD(GLIDE_DEBUG, "MaxTriangles in Sequence = %d\n", OGLRender.MaxSequencedTriangles );
    LOGD(GLIDE_DEBUG, "MaxZ = %f\nMinZ = %f\n", OGLRender.MaxZ, OGLRender.MinZ );
    LOGD(GLIDE_DEBUG, "MaxX = %f\nMinX = %f\nMaxY = %f\nMinY = %f\n", 
              OGLRender.MaxX, OGLRender.MinX, OGLRender.MaxY, OGLRender.MinY );
    LOGD(GLIDE_DEBUG, "MaxS = %f\nMinS = %f\nMaxT = %f\nMinT = %f\n", 
              OGLRender.MaxS, OGLRender.MinS, OGLRender.MaxT, OGLRender.MinT );
    LOGD(GLIDE_DEBUG, "MaxF = %f\nMinF = %f\n", OGLRender.MaxF, OGLRender.MinF );
    LOGD(GLIDE_DEBUG, "MaxR = %f\nMinR = %f\n", OGLRender.MaxR, OGLRender.MinR );
    LOGD(GLIDE_DEBUG, "MaxG = %f\nMinG = %f\n", OGLRender.MaxG, OGLRender.MinG );
    LOGD(GLIDE_DEBUG, "MaxB = %f\nMinB = %f\n", OGLRender.MaxB, OGLRender.MinR );
    LOGD(GLIDE_DEBUG, "MaxA = %f\nMinA = %f\n", OGLRender.MaxA, OGLRender.MinA );
    LOGD(GLIDE_DEBUG, LOG_SEPARATE );
    LOGD(GLIDE_DEBUG, "Texture Information:\n" );
    for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
    {
        LOGD(GLIDE_DEBUG, "TMU[%d]   565 = %d\n", i, Textures[i]->Num_565_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d]  1555 = %d\n", i, Textures[i]->Num_1555_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d]  4444 = %d\n", i, Textures[i]->Num_4444_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d]   332 = %d\n", i, Textures[i]->Num_332_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d]  8332 = %d\n", i, Textures[i]->Num_8332_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d] Alpha = %d\n", i, Textures[i]->Num_Alpha_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d]  AI88 = %d\n", i, Textures[i]->Num_AlphaIntensity88_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d]  AI44 = %d\n", i, Textures[i]->Num_AlphaIntensity44_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d]  AP88 = %d\n", i, Textures[i]->Num_AlphaPalette_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d]    P8 = %d\n", i, Textures[i]->Num_Palette_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d] Inten = %d\n", i, Textures[i]->Num_Intensity_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d]   YIQ = %d\n", i, Textures[i]->Num_YIQ_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d]  AYIQ = %d\n", i, Textures[i]->Num_AYIQ_Tex );
        LOGD(GLIDE_DEBUG, "TMU[%d] Other = %d\n", i, Textures[i]->Num_Other_Tex );

    }
    LOGD(GLIDE_DEBUG, LOG_SEPARATE );
    LOGD(GLIDE_DEBUG, LOG_SEPARATE );

    //ENSURE_GLCONTEXT(); //any context is OK. need more test (especially diferent WINE version).
    glBindTexture(GL_TEXTURE_2D, 0);
    TexDB_Instance->Clear( );
    LFB_Close();
    OGLShaders_Close();

    for(int k = 0; k < OpenGL.MultiTextureTMUs; ++k)
        Textures[k]->DeinitSampler();

    FinaliseOpenGLWindow( ); //should be the last one being called

    Glide.WindowWidth = Glide.WindowHeight = 0;

    LOGD(INIT, "grSstWinClose done.\n");
    
#if OG_INIT_LOGONCE && !defined(GLIDE3)
    log_init_mask = LOG_EnableChannel(INIT, false);
#endif

#ifdef GLIDE3
    return FXTRUE;
#endif
}

#ifdef GLIDE3
FX_ENTRY FxBool FX_CALL 
grSelectContext( GrContext_t context )
{
    LOGD(GLIDE_DEBUG|GLIDE3X, "grSelectContext(%x)\n", context);
    ENSURE_GLCONTEXT();
    return GetContext() != NULL;
}

FX_ENTRY FxI32 FX_CALL 
grQueryResolutions( const GrResolution *resTemplate, GrResolution *output )
{
    LOGD(INIT, "grQueryResolutions (%x,%d,%d) output=%x: [ ", resTemplate->resolution,
        resTemplate->numColorBuffers, resTemplate->numAuxBuffers, output);

    const int color_buffers = 2; //double buffering
    //const int color_buffers = 3; //fake tripple buffering
    const int aux_buffers = 1; //depth or alpha buffer

    //TODO: the reslosution list here should based on the current desktop resolution,
    //filtering out unspported resolutions (or resolusions that are not fit for windowed mode
    //i.e. max resolutions supports 1600x1200 but in windoweded mode, with borders and captions, it should be less).
    //for now the 1600x1200 is disabled for commonly 1920x1080 resolutions
    //Note: whatever the game resolution is, it is scaled anyways, this (TODO) fix should
    //only affect the view/window sizes if they are too large.

    static const GrResolution resolution_list[] = 
    {
        {GR_RESOLUTION_320x240, GR_REFRESH_60Hz, color_buffers, 0,},
        {GR_RESOLUTION_512x384, GR_REFRESH_60Hz, color_buffers, 0,},
        {GR_RESOLUTION_640x400, GR_REFRESH_60Hz, color_buffers, 0,},
        {GR_RESOLUTION_640x480, GR_REFRESH_60Hz, color_buffers, 0,},
        {GR_RESOLUTION_800x600, GR_REFRESH_60Hz, color_buffers, 0,},
        {GR_RESOLUTION_960x720, GR_REFRESH_60Hz, color_buffers, 0,},
        {GR_RESOLUTION_856x480, GR_REFRESH_60Hz, color_buffers, 0,},
        {GR_RESOLUTION_1024x768, GR_REFRESH_60Hz, color_buffers, 0,},
        {GR_RESOLUTION_1280x1024, GR_REFRESH_60Hz, color_buffers, 0,},
        //{GR_RESOLUTION_1600x1200, GR_REFRESH_60Hz, color_buffers, 0,},
        {GR_RESOLUTION_400x300, GR_REFRESH_60Hz, color_buffers, 0,},
        
        {GR_RESOLUTION_320x240, GR_REFRESH_60Hz, color_buffers, aux_buffers,},
        {GR_RESOLUTION_512x384, GR_REFRESH_60Hz, color_buffers, aux_buffers,},
        {GR_RESOLUTION_640x400, GR_REFRESH_60Hz, color_buffers, aux_buffers,},
        {GR_RESOLUTION_640x480, GR_REFRESH_60Hz, color_buffers, aux_buffers,},
        {GR_RESOLUTION_800x600, GR_REFRESH_60Hz, color_buffers, aux_buffers,},
        {GR_RESOLUTION_960x720, GR_REFRESH_60Hz, color_buffers, aux_buffers,},
        {GR_RESOLUTION_856x480, GR_REFRESH_60Hz, color_buffers, aux_buffers,},
        {GR_RESOLUTION_1024x768, GR_REFRESH_60Hz, color_buffers, aux_buffers,},
        {GR_RESOLUTION_1280x1024, GR_REFRESH_60Hz, color_buffers, aux_buffers,},
        //{GR_RESOLUTION_1600x1200, GR_REFRESH_60Hz, color_buffers, aux_buffers,},
        {GR_RESOLUTION_400x300, GR_REFRESH_60Hz, color_buffers, aux_buffers,},
    };

    FxI32 bytes = 0;
    for(int i = 0; i < ARRAYSIZE(resolution_list); ++i)
    {
        if( (resTemplate->resolution == GR_QUERY_ANY || resTemplate->resolution == resolution_list[i].resolution)
            && (resTemplate->numColorBuffers == GR_QUERY_ANY || resTemplate->numColorBuffers == resolution_list[i].numColorBuffers)
            && (resTemplate->numAuxBuffers == GR_QUERY_ANY || resTemplate->numAuxBuffers == resolution_list[i].numAuxBuffers)
        )
        {
            if(output)
                memcpy(output++, &resolution_list[i], sizeof(GrResolution));
            LOGD(INIT, "(%x,%d,%d)", resolution_list[i].resolution, resolution_list[i].numColorBuffers, resolution_list[i].numAuxBuffers);
            bytes += sizeof(GrResolution);
        }
    }
    LOGD(INIT, " ]\n");
    return bytes;
}
#endif

//*************************************************
//* Returns the Hardware Configuration
//*************************************************
#ifndef GLIDE3
FX_ENTRY FxBool FX_CALL
grSstQueryHardware( GrHwConfiguration *hwconfig )
{

    LOGD(DONE|INIT, "grSstQueryHardware( --- )\n" );

    hwconfig->num_sst = 1;

    if(GetGlideEnv() == ENV_3DFXGL)
    {
        hwconfig->SSTs[0].type = GR_SSTTYPE_VOODOO;
        hwconfig->SSTs[0].sstBoard.VoodooConfig.fbRam = CFG_GetInt("glide.fbmemMB");
        hwconfig->SSTs[0].sstBoard.VoodooConfig.fbiRev = 2;
        hwconfig->SSTs[0].sstBoard.VoodooConfig.nTexelfx = OpenGL.MultiTextureTMUs;
        hwconfig->SSTs[0].sstBoard.VoodooConfig.sliDetect = FXFALSE;
        for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
        {
            hwconfig->SSTs[0].sstBoard.VoodooConfig.tmuConfig[i].tmuRev = 1;
            hwconfig->SSTs[0].sstBoard.VoodooConfig.tmuConfig[i].tmuRam = CFG_GetInt("glide.tmumemMB");
        }
    }
    else
    {
        hwconfig->SSTs[0].type = GR_SSTTYPE_Voodoo2;
        hwconfig->SSTs[0].sstBoard.Voodoo2Config.fbRam = CFG_GetInt("glide.fbmemMB");
        hwconfig->SSTs[0].sstBoard.Voodoo2Config.fbiRev = 2;
        hwconfig->SSTs[0].sstBoard.Voodoo2Config.nTexelfx = OpenGL.MultiTextureTMUs;
        hwconfig->SSTs[0].sstBoard.Voodoo2Config.sliDetect = FXFALSE;
        for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
        {
            hwconfig->SSTs[0].sstBoard.Voodoo2Config.tmuConfig[i].tmuRev = 1;
            hwconfig->SSTs[0].sstBoard.Voodoo2Config.tmuConfig[i].tmuRam = CFG_GetInt("glide.tmumemMB");
        }
    }

    return FXTRUE;
}
#endif

//*************************************************
//* Selects which Voodoo Board is Active
//*************************************************
FX_ENTRY void FX_CALL
grSstSelect( int which_sst )
{

    LOGD(DONE, "grSstSelect( %d )\n", which_sst );

    // Nothing Needed Here but...
    Glide.ActiveVoodoo = which_sst;
}

//*************************************************
//* Returns the Screen Height
//*************************************************
#ifndef GLIDE3
FX_ENTRY FxU32 FX_CALL
grSstScreenHeight( void )
{

    LOGD(DONE, "grSstScreenHeight()\n" );


    return Glide.WindowHeight;
}

//*************************************************
//* Returns the Screen Width
//*************************************************
FX_ENTRY FxU32 FX_CALL
grSstScreenWidth( void )
{

    LOGD(DONE, "grSstScreenWidth()\n" );


    return Glide.WindowWidth;
}
#endif

//*************************************************
//* Sets the Y Origin
//*************************************************
FX_ENTRY void FX_CALL
grSstOrigin( GrOriginLocation_t  origin )
{
    if(Glide.State.OriginInformation == origin)
        return;

    RenderDrawPrimitives( );

    LOGD(DONE, "grSstSetOrigin( %d )\n", origin );

    Glide.State.OriginInformation = origin;

    UpdateProjectionViewport(false);
    OGLShaders_UpdateUniform(SU_VIEWPORT);

    grCullMode( Glide.State.CullMode );

    LOGD(GLIDE_DEBUG, "grSstOrigin" );

}

#ifndef GLIDE3
//*************************************************
FX_ENTRY void FX_CALL
grSstPerfStats( GrSstPerfStats_t * pStats )
{

    LOGD(NOTDONE, "grSstPerfStats\n" );

}

//*************************************************
FX_ENTRY void FX_CALL
grSstResetPerfStats( void )
{

    LOGD(NOTDONE, "grSstResetPerfStats( )\n" );

}

//*************************************************
FX_ENTRY FxU32 FX_CALL 
grSstVideoLine( void )
{

    LOGD(NOTDONE, "grSstVideoLine( )\n" );


    return 0;
}

//*************************************************
FX_ENTRY FxBool FX_CALL 
grSstVRetraceOn( void )
{

    LOGD(NOTDONE, "grSstVRetraceOn( )\n" );


    return Glide.State.VRetrace;
}
#endif

//*************************************************
FX_ENTRY FxBool FX_CALL 
grSstIsBusy( void )
{ 

    LOGD(NOTDONE, "grSstIsBusy( )\n" ); 


    return FXFALSE; 
}


//*************************************************
FX_ENTRY FxBool FX_CALL
grSstControl( FxU32 code )
{ 

    LOGD(NOTDONE, "grSstControl( %lu )\n", code ); 


    return GR_CONTROL_ACTIVATE; 
}

//*************************************************
FX_ENTRY FxBool FX_CALL
grSstControlMode( GrControl_t mode )
{ 

    LOGD(NOTDONE, "grSstControlMode( %d )\n", mode );


    switch ( mode )
    {
    case GR_CONTROL_ACTIVATE:
        break;
    case GR_CONTROL_DEACTIVATE:
        break;
    case GR_CONTROL_RESIZE:
    case GR_CONTROL_MOVE:
        break;
    }

    return FXTRUE; 
}

//*************************************************
//* Return the Value of the graphics status register
//*************************************************
#ifndef GLIDE3
FX_ENTRY FxU32 FX_CALL 
grSstStatus( void )
{

    LOGD(PARTDONE, "grSstStatus( )\n" );


//    FxU32 Status = 0x0FFFF43F;
    FxU32 _Status = 0x0FFFF03F;
    
    // Vertical Retrace
    _Status      |= ( ! Glide.State.VRetrace ) << 6;

    return _Status;
// Bits
// 5:0      PCI FIFO free space (0x3F = free)
// 6        Vertical Retrace ( 0 = active, 1 = inactive )
// 7        PixelFx engine busy ( 0 = engine idle )
// 8        TMU busy ( 0 = engine idle )
// 9        Voodoo Graphics busy ( 0 = idle )
// 11:10    Displayed buffer ( 0 = buffer 0, 1 = buffer 1, 2 = auxiliary buffer, 3 = reserved )
// 27:12    Memory FIFO ( 0xFFFF = FIFO empty )
// 30:28    Number of swap buffers commands pending
// 31       PCI interrupt generated ( not implemented )
}
#endif

//*************************************************
//* Returns when Glides is Idle
//*************************************************
FX_ENTRY void FX_CALL
grSstIdle( void )
{
    LOGD(DONE, "grSetIdle( )\n" );

    RenderDrawPrimitives( );
    glFlush( );
    glFinish( );

    LOGD(GLIDE_DEBUG, "grSstIdle" );
}

