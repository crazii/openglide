#include <stdio.h>
#include "OpenGlide.h"
#include "GLRender.h"
#include "PGTexture.h"
#include "OGLTables.h"
#include "platform/error.h"

static bool InterpretScreenResolution(GrScreenResolution_t eResolution, FxU32 &width, FxU32 &height)
{
    if ( eResolution > GR_RESOLUTION_400x300 )
        return false;

    static const FxU32 windowDimensions[16][2] =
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

static FxU32 int_log2 (FxU32 val) {
    FxU32 log = 0;
    while ((val >>= 1) != 0)
        log++;
    return log;
}


//*************************************************
//* Returns the current Glide Version
//*************************************************
FX_ENTRY void FX_CALL
grGlideGetVersion( char version[80] )
{

    LOGD(DONE, "grGlideGetVersion( --- )\n" );

    sprintf( version, "Glide 2.45 - %s %s", LIBNAME, LIBVERSION );
}

//*************************************************
//* Initializes what is needed
//*************************************************
FX_ENTRY void FX_CALL
grGlideInit( void )
{
    InitLib();

    LOGD(DONE, "grGlideInit( )\n" );


    if ( OpenGL.GlideInit )
    {
        grGlideShutdown( );
    }

    ZeroMemory( &Glide, sizeof( GlideStruct ) );
    ZeroMemory( &OpenGL, sizeof( OpenGLStruct ) );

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

    RenderInitialize( );

    Glide.TextureMemory = CFG_GetInt("glide.MemTexSize") * 1024 * 1024;

    TexDB_Instance = new TexDB(Glide.TextureMemory);
    if ( TexDB_Instance == NULL || TexDB_Instance->GetMem() == NULL)
    {
        LOGE(INIT, "%s\n", "Cannot allocate enough memory for Texture Buffer." );
        ReportError("Cannot allocate enough memory for Texture Buffer.");
        exit(1);
    }

    Glide.TexMemoryMaxPosition   = (FxU32)Glide.TextureMemory;
    for(int a = 0; a < sizeof(Glide.FogTableData)-64; ++a)
    {
        if( (((FxU)(&Glide.FogTableData[a]))&0x3F) == 0)
        {
            Glide.FogTable = &Glide.FogTableData[a];
            break;
        }
    }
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

    if(LOG_ENABLED(GLIDE_DEBUG, 'D'))
        RDTSC( FinalTick );

    LOGD(INIT, LOG_SEPARATE);
    LOGD(DONE, "grGlideShutdown()\n" );
    Fps = (float) Frame * ClockFreq / FpsAux;
    LOGD(INIT, "FPS = %f\n", Fps);


    grSstWinClose( );

    RenderFree( );
    delete TexDB_Instance;
    TexDB_Instance = NULL;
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

    for(int i = 0; i < OPENGLIDE_NUM_TMU; ++i)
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
//  grTexSource( GR_TMU0, StateTemp.TexSource.StartAddress, StateTemp.TexSource.EvenOdd, &StateTemp.TexSource.Info );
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
FX_ENTRY FxBool FX_CALL
grSstQueryBoards( GrHwConfiguration *hwConfig )
{
    LOGD(DONE, "grSstQueryBoards( --- )\n" );

    ZeroMemory( hwConfig, sizeof(GrHwConfiguration) );
    hwConfig->num_sst = 1;

    return FXTRUE;
}

//*************************************************
FX_ENTRY FxBool FX_CALL
grSstWinOpen(   FxU hwnd,
                GrScreenResolution_t res,
                GrScreenRefresh_t ref,
                GrColorFormat_t cformat,
                GrOriginLocation_t org_loc,
                int num_buffers,
                int num_aux_buffers )
{
    if ( OpenGL.WinOpen )
    {
        grSstWinClose( );
    }

    LOGD(DONE|INIT, "grSstWinOpen( %d, %d, %d, %d, %d, %d, %d )\n",
        hwnd, res, ref, cformat, org_loc, num_buffers, num_aux_buffers );

    if (!InterpretScreenResolution(res, Glide.WindowWidth, Glide.WindowHeight))
    {
        LOGD(GLIDE_DEBUG, "grSstWinOpen: res = GR_RESOLUTION_NONE\n" );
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
	OpenGL.ScaleX = OpenGL.ScaleY = 1;
	OpenGL.ClipOffsetX = OpenGL.ClipOffsetY = 0;
    //TODO: numbers are not readable in code, change to string?
    if((cfg_fullscreen == 2 || cfg_fullscreen == 0) && resolution != 0) //also scale for windowed mode
    {
        int scalemode = CFG_GetInt("mode.Scale");
        LOGD(INIT, "scalemode=%d\n", scalemode);

        if(scalemode == 0) //don't keep aspect ratio, fit whole screen
        {
            OpenGL.WindowWidth = OpenGL.DesktopWidth;   //taskbar and window borders
            OpenGL.WindowHeight = OpenGL.DesktopHeight; //will be adjusted in GetDesktopResolution.
        }
        else if(scalemode == 1) //fit w or h
        {
            FxU32 h = OpenGL.DesktopWidth * (float)Glide.WindowHeight / (float)Glide.WindowWidth;
            FxU32 w = OpenGL.DesktopHeight * (float)Glide.WindowWidth / (float)Glide.WindowHeight;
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
    if(cfg_fullscreen == 2)
    {
        OpenGL.ClipOffsetX = (OpenGL.DesktopWidth-OpenGL.WindowWidth)/2;
        OpenGL.ClipOffsetY = (OpenGL.DesktopHeight-OpenGL.WindowHeight)/2;
        OpenGL.WindowWidth = OpenGL.DesktopWidth;
        OpenGL.WindowHeight = OpenGL.DesktopHeight;
    }
    LOGD(INIT, "res: dw=%d dh=%d, ow=%d, oh=%d, gw=%d, gh=%d x=%d, y=%d sx=%f, sy=%f\n", OpenGL.DesktopWidth, OpenGL.DesktopHeight, 
        OpenGL.WindowWidth, OpenGL.WindowHeight, Glide.WindowWidth, Glide.WindowHeight, OpenGL.ClipOffsetX, OpenGL.ClipOffsetY,
        OpenGL.ScaleX, OpenGL.ScaleY);
    
    if ( !InitWindow( hwnd ) )
    {
        return FXFALSE;
    }
    {
		for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i) //OpenGL.MultiTextureTMUs only available after InitWindow
			Textures[i] = new PGTexture( i, TexDB_Instance );
	}

    Glide.WindowTotalPixels = Glide.WindowWidth * Glide.WindowHeight;
    OpenGL.WaitSignal = (int)( 1000 / OpenGL.Refresh );

    OpenGL.ClipMinX = 0;
    OpenGL.ClipMinY = 0;
    OpenGL.ClipMaxX = OpenGL.WindowWidth;
    OpenGL.ClipMaxY = OpenGL.WindowHeight;
    OpenGL.WindowTotalPixels = (FxU32)( OpenGL.WindowWidth * OpenGL.WindowHeight );

    Glide.State.ColorFormat = cformat;
    Glide.NumBuffers        = num_buffers;
    Glide.AuxBuffers        = num_aux_buffers;

    // Initializing Glide and OpenGL
    InitOpenGL( );

    OpenGL.tmpBuf = new FxU32[ OpenGL.WindowTotalPixels ];
    Glide.SrcBuffer.Address = new FxU16[ Glide.WindowTotalPixels ];
    Glide.DstBuffer.Address = new FxU16[ Glide.WindowTotalPixels ];
    Glide.LFBTextureSize = 2 << int_log2(Glide.WindowWidth > Glide.WindowHeight ? (Glide.WindowWidth-1) : (Glide.WindowHeight-1));

    glGenTextures( 1, &Glide.LFBTexture );
    glBindTexture( GL_TEXTURE_2D, Glide.LFBTexture );
    if ( OpenGL.WindowTotalPixels != Glide.WindowTotalPixels ) {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
    } else {
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
        glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
    }
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT );
    glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT );
    glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, Glide.LFBTextureSize, Glide.LFBTextureSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
    glBindTexture( GL_TEXTURE_2D, 0 );

    // Just checking
    if ( ( !Glide.SrcBuffer.Address ) || ( !Glide.DstBuffer.Address ) || ( !OpenGL.tmpBuf ) )
    {
        LOGE(INIT, "Could NOT allocate sufficient memory for Buffers... Sorry\n" );
        exit( -1 );
    }

    ZeroMemory( Glide.SrcBuffer.Address, Glide.WindowTotalPixels * 2 );

#define BLUE_SCREEN     (0x07FF)
    for( FxU32 i = 0; i < Glide.WindowTotalPixels; i++ )
    {
        Glide.DstBuffer.Address[i] = BLUE_SCREEN;
    }


    LOGD(DONE, "----Start of grSstWinOpen()\n" );

    // All should be disabled
    //depth buffering, fog, chroma-key, alpha blending, alpha testing
    grSstOrigin( org_loc );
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
    for(int j = 0; j < OPENGLIDE_NUM_TMU; ++j)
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
//  grGammaCorrectionValue( 1.6f );
    grHints( GR_HINT_STWHINT, 0 );


    LOGD(DONE, "----End of grSstWinOpen()\n" );


    OpenGL.WinOpen = true;
    glFinish( );

    // Show the splash screen? (code copied from the linux driver src)
    static int SkipSplash = CFG_GetInt("glide.SkipSplash", 0);
    if (!SkipSplash)
    {
        grSplash(0.0f, 0.0f, 
            static_cast<float>(Glide.WindowWidth),
            static_cast<float>(Glide.WindowHeight),
            0);
        // The splash screen is displayed once, and because the
        // internal config is reinitialised each time grWinOpen()
        // is called, the value must be reset in the user config
        SkipSplash = 1;
    }
    LOGD(INIT, "grSstWinOpen\n" );
    return FXTRUE;
}

//*************************************************
//* Close the graphics display device
//*************************************************
FX_ENTRY void FX_CALL
grSstWinClose( void )
{
    RenderDrawTriangles( );


    LOGD(INIT, "grSstWinClose()\n" );

    if ( ! OpenGL.WinOpen )
    {
        return;
    }

    OpenGL.WinOpen = false;

    LOGD(INIT, LOG_SEPARATE );
    LOGD(INIT, "** Debug Information **\n" );
    LOGD(INIT, LOG_SEPARATE );
    LOGD(INIT, "MaxTriangles in Frame = %d\n", OGLRender.MaxTriangles );
    LOGD(INIT, "MaxTriangles in Sequence = %d\n", OGLRender.MaxSequencedTriangles );
    LOGD(INIT, "MaxZ = %f\nMinZ = %f\n", OGLRender.MaxZ, OGLRender.MinZ );
    LOGD(INIT, "MaxX = %f\nMinX = %f\nMaxY = %f\nMinY = %f\n", 
              OGLRender.MaxX, OGLRender.MinX, OGLRender.MaxY, OGLRender.MinY );
    LOGD(INIT, "MaxS = %f\nMinS = %f\nMaxT = %f\nMinT = %f\n", 
              OGLRender.MaxS, OGLRender.MinS, OGLRender.MaxT, OGLRender.MinT );
    LOGD(INIT, "MaxF = %f\nMinF = %f\n", OGLRender.MaxF, OGLRender.MinF );
    LOGD(INIT, "MaxR = %f\nMinR = %f\n", OGLRender.MaxR, OGLRender.MinR );
    LOGD(INIT, "MaxG = %f\nMinG = %f\n", OGLRender.MaxG, OGLRender.MinG );
    LOGD(INIT, "MaxB = %f\nMinB = %f\n", OGLRender.MaxB, OGLRender.MinR );
    LOGD(INIT, "MaxA = %f\nMinA = %f\n", OGLRender.MaxA, OGLRender.MinA );
    LOGD(INIT, LOG_SEPARATE );
    LOGD(INIT, "Texture Information:\n" );
    for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
    {
        LOGD(INIT, "TMU[%d]   565 = %d\n", i, Textures[i]->Num_565_Tex );
        LOGD(INIT, "TMU[%d]  1555 = %d\n", i, Textures[i]->Num_1555_Tex );
        LOGD(INIT, "TMU[%d]  4444 = %d\n", i, Textures[i]->Num_4444_Tex );
        LOGD(INIT, "TMU[%d]   332 = %d\n", i, Textures[i]->Num_332_Tex );
        LOGD(INIT, "TMU[%d]  8332 = %d\n", i, Textures[i]->Num_8332_Tex );
        LOGD(INIT, "TMU[%d] Alpha = %d\n", i, Textures[i]->Num_Alpha_Tex );
        LOGD(INIT, "TMU[%d]  AI88 = %d\n", i, Textures[i]->Num_AlphaIntensity88_Tex );
        LOGD(INIT, "TMU[%d]  AI44 = %d\n", i, Textures[i]->Num_AlphaIntensity44_Tex );
        LOGD(INIT, "TMU[%d]  AP88 = %d\n", i, Textures[i]->Num_AlphaPalette_Tex );
        LOGD(INIT, "TMU[%d]    P8 = %d\n", i, Textures[i]->Num_Palette_Tex );
        LOGD(INIT, "TMU[%d] Inten = %d\n", i, Textures[i]->Num_Intensity_Tex );
        LOGD(INIT, "TMU[%d]   YIQ = %d\n", i, Textures[i]->Num_YIQ_Tex );
        LOGD(INIT, "TMU[%d]  AYIQ = %d\n", i, Textures[i]->Num_AYIQ_Tex );
        LOGD(INIT, "TMU[%d] Other = %d\n", i, Textures[i]->Num_Other_Tex );

    }
    LOGD(INIT, LOG_SEPARATE );
    LOGD(INIT, LOG_SEPARATE );

    TexDB_Instance->Clear( );
	{
		for(int i = 0; i < OpenGL.MultiTextureTMUs; ++i)
		{
			delete Textures[i];
			Textures[i] = NULL;
		}
	}

    glDeleteTextures(1, &Glide.LFBTexture);
    delete[] Glide.SrcBuffer.Address;
    delete[] Glide.DstBuffer.Address;
    delete[] OpenGL.tmpBuf;

    FinaliseOpenGLWindow( );
}

//*************************************************
//* Returns the Hardware Configuration
//*************************************************
FX_ENTRY FxBool FX_CALL
grSstQueryHardware( GrHwConfiguration *hwconfig )
{

    LOGD(DONE|INIT, "grSstQueryHardware( --- )\n" );


    hwconfig->num_sst = 1;
    hwconfig->SSTs[0].type = GR_SSTTYPE_VOODOO;
//  hwconfig->SSTs[0].type = GR_SSTTYPE_Voodoo2;
    hwconfig->SSTs[0].sstBoard.VoodooConfig.fbRam = CFG_GetInt("glide.MemFBSize");
    hwconfig->SSTs[0].sstBoard.VoodooConfig.fbiRev = 2;
    hwconfig->SSTs[0].sstBoard.VoodooConfig.nTexelfx = 1;
//  hwconfig->SSTs[0].sstBoard.VoodooConfig.nTexelfx = 2;
    hwconfig->SSTs[0].sstBoard.VoodooConfig.sliDetect = FXFALSE;
    hwconfig->SSTs[0].sstBoard.VoodooConfig.tmuConfig[0].tmuRev = 1;
    hwconfig->SSTs[0].sstBoard.VoodooConfig.tmuConfig[0].tmuRam = CFG_GetInt("glide.MemTexSize");

    return FXTRUE;
}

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

//*************************************************
//* Sets the Y Origin
//*************************************************
FX_ENTRY void FX_CALL
grSstOrigin( GrOriginLocation_t  origin )
{

    LOGD(DONE, "grSstSetOrigin( %d )\n", origin );


    RenderDrawTriangles( );

    Glide.State.OriginInformation = origin;

    switch ( origin )
    {
    case GR_ORIGIN_LOWER_LEFT:
        glMatrixMode( GL_PROJECTION );
        glLoadIdentity( );
        glOrtho( 0, Glide.WindowWidth, 0, Glide.WindowHeight, OpenGL.ZNear, OpenGL.ZFar );
        glViewport( 0, 0, OpenGL.WindowWidth, OpenGL.WindowHeight );
        glMatrixMode( GL_MODELVIEW );
        break;

    case GR_ORIGIN_UPPER_LEFT:
        glMatrixMode( GL_PROJECTION );
        glLoadIdentity( );
        glOrtho( 0, Glide.WindowWidth, Glide.WindowHeight, 0, OpenGL.ZNear, OpenGL.ZFar );
        glViewport( 0, 0, OpenGL.WindowWidth, OpenGL.WindowHeight );
        glMatrixMode( GL_MODELVIEW );
        break;
    }
    grCullMode( Glide.State.CullMode );


    LOGD(GLIDE_DEBUG, "grSstOrigin" );

}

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
FX_ENTRY FxU32 FX_CALL 
grSstStatus( void )
{

    LOGD(PARTDONE, "grSstStatus( )\n" );


//    FxU32 Status = 0x0FFFF43F;
    FxU32 Status = 0x0FFFF03F;
    
    // Vertical Retrace
    Status      |= ( ! Glide.State.VRetrace ) << 6;

    return Status;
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

//*************************************************
//* Returns when Glides is Idle
//*************************************************
FX_ENTRY void FX_CALL
grSstIdle( void )
{

    LOGD(DONE, "grSetIdle( )\n" );


    RenderDrawTriangles( );
    glFlush( );
    glFinish( );


    LOGD(OPENGL_DEBUG, "grSstIdle" );
}

