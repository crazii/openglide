//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*   Windows specific functions for handling display window
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//*               Multiple & debug contexts by crazii
//**************************************************************
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#if !defined C_USE_SDL && defined WIN32
#include <io.h>
#include <math.h>
#include <stdio.h>
#include <set>
#include <vector>

#include "OpenGlide.h"
#include <winuser.h>
#include "GLExtensions.h"
#include "platform/window.h"
#include "platform/openglext.h"
#include <memoryapi.h>


//create window for CREATE_WINDOW_TESTINGMODE
//otherwise might crash on client quaility settings switching.
#define CREATE_TESTWINDOW 1
#define HOOK_WNDPROC 1
#define PERSIST_WNDPROC 1 //keep wndproc in memory after unloading, incase wndproc is referenced by clients.
#define PERSIST_WNDPROC_SIZE 4096
#define SHARED_CONTEXT 1

//after hooking ChangeDisplaySettings, some client didn't/failed to bring its window to foreground, do it manually:
//tested on RTCW, it creates a window to init and destroy it, and call grSstWinClose.
//it creates another window before grSstWinClose (WINE behavior?), and
//the other window, as the main window, gained foreground focus again. 
//but that doesn't happen after hook ChangeDisplaySettings, IF there is other WINE app window exist.
//needs to find the cause and better solution.
#define FOREGROUND_FIXUP 0 //not working properly, WIP.

//library init
extern "C"
{
    extern BOOL IsCDSHooked();
    extern DWORD DesktopWidth;
    extern DWORD DesktopHeight;
    extern DWORD DesktopColorDepth;
}

#define WGL_CONTEXT_FLAGS_ARB 0x2094 
typedef HGLRC (WINAPI *PFNWGLCREATECONTEXTATTRIBSARB)(HDC dc, HGLRC share, const GLint *attribs);
static PFNWGLCREATECONTEXTATTRIBSARB p_wglCreateContextAttribsARB = NULL;

static struct
{
    FxU16 red[ 256 ];
    FxU16 green[ 256 ];
    FxU16 blue[ 256 ];
} old_ramp;


ThreadLocal HGLRC hTLRC;
static HGLRC hCurrentRC;
static HGLRC hSharedRC;
typedef std::set<HGLRC> ContextList;
static ContextList context_list; 
static BOOL WindowIniting;
static BOOL TransientContext;

static HDC   hDC;
static HWND  hWND;

static BOOL ramp_stored  = false;
static BOOL mode_changed = false;
static int full_screen = 0;
static int workarea_w;
static int workarea_h;

#if CREATE_TESTWINDOW
static const char testmode_classname[] = "openglide windows";
static WNDCLASS testmode_cls;
static ATOM testmode_clsreg;
static HWND oldActiveWnd;
#endif
static HWND testmode_wnd;

#if HOOK_WNDPROC
struct WNDPROCDATA
{
    HWND    hwnd;
    BOOL    AllowResize;
    WNDPROC WindProcHook;
    WNDPROC OldWndProc;
    LONG Addr;
};
WNDPROCDATA* WndProcData;
static LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
#endif

#if FOREGROUND_FIXUP
BOOL CALLBACK EnumNextWindowsProc(HWND hWnd, LPARAM lParam);
#endif

bool InitialiseOpenGLWindow(FxU wnd, int x, int y, int width, int height)
{
    PIXELFORMATDESCRIPTOR   pfd;
    int                     PixFormat;
    unsigned int            BitsPerPixel;
    HWND                    hwnd = (HWND) wnd;

    bool appfullscreen = (hwnd == NULL) || true; //TODO: banshee config.
    bool testing = wnd == CREATE_WINDOW_TESTINGMODE;
    #if CREATE_TESTWINDOW
    oldActiveWnd = GetActiveWindow();
    if(testing)
    {
        if(!testmode_clsreg)
        {
            testmode_cls.lpfnWndProc = DefWindowProc;
            testmode_cls.hInstance = GetModuleHandle(NULL);
            testmode_cls.lpszClassName = testmode_classname;
            testmode_clsreg = RegisterClass(&testmode_cls);
        }
        if(!testmode_clsreg)
            return false;

        if(!testmode_wnd)
        {
            testmode_wnd = CreateWindowEx(
                0,                              // Optional window styles
                testmode_classname,             // Window class name
                "OpenGlide",                    // Window title
                WS_OVERLAPPEDWINDOW,            // Window style
                CW_USEDEFAULT, CW_USEDEFAULT,   // X, Y position
                1, 1,                           // Width, Height
                NULL,                           // Parent window handle
                NULL,                           // Menu handle
                testmode_cls.hInstance,         // Instance handle
                NULL                            // Additional application data
            );
        }
        if(!testmode_wnd)
            return false;
        hwnd = testmode_wnd;
        //LOGD(INIT|DEFAULT, "testing window created: %x\n", hwnd);
        ShowWindow(hwnd, SW_HIDE);
    }
    #else
        hwnd = NULL;
    #endif

    if( hwnd == NULL )
    {
        hwnd = GetActiveWindow();
    }

    if ( hwnd == NULL )
    {
        MessageBox( NULL, "NULL window specified", "Error", MB_OK );
        exit( 1 );
    }

    hWND = hwnd;
    hDC = GetDC( hwnd );
    if(hDC == NULL)
    {
        MessageBox(hwnd, "GetDC failed", "error", MB_OK);
        exit (1);
    }

    mode_changed = false;
    bool curentThread = (GetWindowThreadProcessId(hwnd, NULL) == GetCurrentThreadId());

#if HOOK_WNDPROC
    if(!WndProcData)
    {
        WndProcData = (WNDPROCDATA*)VirtualAlloc(NULL, PERSIST_WNDPROC_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        DWORD dummy;
        VirtualProtect(WndProcData, PERSIST_WNDPROC_SIZE, PAGE_EXECUTE_READWRITE, &dummy);
#if PERSIST_WNDPROC
        WndProcData->WindProcHook = (WNDPROC)ALIGN(((FxU)WndProcData + sizeof(WNDPROCDATA)),64);
        unsigned char* bytes = (unsigned char*)WndProcData->WindProcHook;
        //abs indrect jmp to [WndProcData->Add]
        *(bytes++) = 0xFF;
        *(bytes++) = 0x25;
        *(LONG*)(bytes) = (LONG)&WndProcData->Addr;
#else
        WndProcData->WindProcHook = WndProc;
#endif
    }

#if PERSIST_WNDPROC
    WndProcData->Addr = (LONG)WndProc;
#endif

    LOGD(INIT, "Set wndproc: %x\n", WndProcData->WindProcHook);
    WNDPROC OldWndProc = WndProcData->OldWndProc;
    WNDPROC RestoreProc = NULL;
    if(hwnd != testmode_wnd 
        //&& full_screen != 1
        //&& resolution != 0
        && GetWindowLong(hwnd, GWL_WNDPROC) != (LONG)WndProcData->WindProcHook
        )
    {
        RestoreProc = (WNDPROC)SetWindowLong(hwnd, GWL_WNDPROC, (LONG)WndProcData->WindProcHook);
        LOGD(INIT, "old wndproc: %x\n", RestoreProc);
        if(WndProcData->hwnd != hwnd)
        {
            WndProcData->OldWndProc = OldWndProc = RestoreProc;
            WndProcData->hwnd = hwnd;
            RestoreProc = NULL;
        }
        else
            assert(WndProcData->OldWndProc);
    }

    WndProcData->AllowResize = TRUE;
    WndProcData->OldWndProc = DefWindowProc; //some client use SHOW event to initiate sstWinOpen, set flag to skip recursion
#endif //HOOK_WNDPROC

    full_screen = CFG_GetInt("mode.FullScreen");
    int resolution = CFG_GetInt("mode.Resolution");
    if ((full_screen == 2 || full_screen == 1 && appfullscreen) && !testing)
    {
        if(full_screen == 2) //desktop
        {
            SetWindowLong(hwnd, 
                       GWL_STYLE, 
                       WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS );
            LOGD(INIT, "init full screen size: 0 0 %d %d\n", OpenGL.DesktopWidth, OpenGL.DesktopHeight);
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, OpenGL.DesktopWidth, OpenGL.DesktopHeight, 
                (curentThread ? 0 : SWP_ASYNCWINDOWPOS)|SWP_FRAMECHANGED|SWP_NOSENDCHANGING|SWP_NOCOPYBITS|SWP_NOREDRAW);
        }
        else //app controlled
        {
            mode_changed = SetScreenMode( width, height );
            SetWindowLong( hwnd, 
                       GWL_STYLE, 
                       WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS );
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, width, height, 
                (curentThread ? 0 : SWP_ASYNCWINDOWPOS)|SWP_FRAMECHANGED|SWP_NOSENDCHANGING|SWP_NOCOPYBITS|SWP_NOREDRAW);
        }
    }
    else
    {
        //ResetScreenMode();
        RECT workarea = {0};
        #if defined(_MSC_VER)
        //SystemParametersInfo(SPI_GETWORKAREA, 0, &workarea, 0);
        MONITORINFO info;
        info.cbSize = sizeof(MONITORINFO);
        POINT pt = { 0, 0 };
        GetMonitorInfo(MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY), &info);
        workarea = info.rcWork;
        #else
        MONITORINFO info;
        info.cbSize = sizeof(MONITORINFO);
        GetMonitorInfo(MonitorFromWindow(GetDesktopWindow(), MONITOR_DEFAULTTONEAREST), &info);
        workarea = info.rcWork;
        #endif
        workarea_w = workarea.right - workarea.left;
        workarea_h = workarea.bottom - workarea.top;
        if(workarea_w == DesktopWidth && workarea_h == DesktopHeight)
        {
            //hard fix for wine
            workarea_h -= 80;
        }

        RECT rect;
        rect.left = 0;
        rect.right = width;
        rect.top = 0;
        rect.bottom = height;

        SetWindowLong(hwnd, GWL_STYLE,
            (GetWindowLong(hwnd, GWL_STYLE)|WS_BORDER|WS_CAPTION) & (~(WS_SIZEBOX|WS_MAXIMIZEBOX|WS_SYSMENU)));
        AdjustWindowRectEx( &rect, 
                            GetWindowLong(hwnd, GWL_STYLE ),
                            GetMenu(hwnd) != NULL,
                            GetWindowLong(hwnd, GWL_EXSTYLE ) );
        int w = (rect.right - rect.left);
        int h = (rect.bottom - rect.top);
        x = (workarea_w - w)/2;
        y = (workarea_h - h)/2;
        LOGD(INIT, "init window mode pos: %d %d %d %d\n", x, y, w, h);
        SetWindowPos(hwnd, HWND_TOPMOST, x, y, w, h, 
            (curentThread ? 0 : SWP_ASYNCWINDOWPOS)|SWP_FRAMECHANGED|SWP_NOSENDCHANGING|SWP_NOCOPYBITS|SWP_NOREDRAW);
    }

    BitsPerPixel = GetDeviceCaps( hDC, BITSPIXEL );

    ZeroMemory( &pfd, sizeof( pfd ) );
    pfd.nSize        = sizeof( pfd );
    pfd.nVersion     = 1;
    pfd.dwFlags      = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType   = PFD_TYPE_RGBA;
    pfd.cColorBits   = BitsPerPixel;
    pfd.cDepthBits   = BitsPerPixel;
    if(BitsPerPixel > 16)
    {
        pfd.cDepthBits   = 24;
        pfd.cStencilBits = 8;
    }

    if ( !( PixFormat = ChoosePixelFormat( hDC, &pfd ) ) )
    {
        MessageBox( hwnd, "ChoosePixelFormat() failed:  "
                    "Cannot find a suitable pixel format.", "Error", MB_OK );
        exit( 1 );
    } 

    // the window must have WS_CLIPCHILDREN and WS_CLIPSIBLINGS for this call to
    // work correctly, so we SHOULD set this attributes, not doing that yet
    if ( !SetPixelFormat( hDC, PixFormat, &pfd ) )
    {
        MessageBox( hwnd, "SetPixelFormat() failed:  "
                    "Cannot set format specified.", "Error", MB_OK );
        exit( 1 );
    } 

    DescribePixelFormat( hDC, PixFormat, sizeof( PIXELFORMATDESCRIPTOR ), &pfd );
    LOGM(INIT, "ColorBits	= %d\n", pfd.cColorBits );
    LOGM(INIT, "DepthBits	= %d\n", pfd.cDepthBits );

    Glide.ColorBits = pfd.cColorBits;
    Glide.DepthBits = pfd.cDepthBits;

    if ( pfd.cDepthBits > 16 )
    {
        CFG_SetInt("render.PrecisionFix", FALSE);
    }

    #if 0
    HDC pDC = GetDC( NULL );
    ramp_stored = GetDeviceGammaRamp( pDC, &old_ramp );
    ReleaseDC( NULL, pDC );
    #else
    ramp_stored = GetDeviceGammaRamp( hDC, &old_ramp );
    #endif

    //process message to make window changes immediately
    if(curentThread)
    {
        int safecount = HOOK_WNDPROC ? 0x7FFFFFFF : 256; //msg queue never empty in WINE?
        MSG msg;
        #if HOOK_WNDPROC
        WndProcData->AllowResize = TRUE;
        ShowWindow(hwnd, SW_HIDE);
        while(PeekMessage(&msg, hwnd, 0, 0, PM_REMOVE) && (--safecount > 0))
        {
            TranslateMessage(&msg); 
            DispatchMessage(&msg);
        }
        WndProcData->AllowResize = TRUE;
        ShowWindow(hwnd, SW_SHOW);
        SetForegroundWindow(hwnd);
        UpdateWindow(hwnd);
        SetFocus(hwnd);
        safecount = 0x7FFFFFFF;
        #endif

        Sleep_millisec(50); //need sleep before peekmessage to take effect, otherwise window not moved immediately (WINE, dunno why)
        while(PeekMessage(&msg, hwnd, 0, 0, PM_REMOVE) && (--safecount > 0))
        {
            //LOGD(INIT, "msg: %x, hwnd=%x", msg.message, msg.hwnd); //0xF? WM_PAINT
            TranslateMessage(&msg); 
            DispatchMessage(&msg);
        }

        SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, 
            SWP_FRAMECHANGED|SWP_NOSENDCHANGING|SWP_NOCOPYBITS|SWP_NOREDRAW|SWP_NOMOVE|SWP_NOSIZE);

        #if HOOK_WNDPROC
        //prevent recursion
        //TODO: the client might reset the wndproc chain, dropping the wndproc we already set
        //need to detect whether our wndproc is active.
        if(RestoreProc)
        {
            LOGD(INIT, "restore window proc %x to prevent recursion.\n", RestoreProc);
            SetWindowLong(hwnd, GWL_WNDPROC, (LONG)RestoreProc);
        }
        WndProcData->OldWndProc = OldWndProc;
        #endif
    }
    
    //create context for window
    WindowIniting = TRUE;
    ENSURE_GLCONTEXT();
    WindowIniting = FALSE;
#if SHARED_CONTEXT
    if(!hSharedRC)
        hSharedRC = hTLRC;
#endif
    #if HOOK_WNDPROC
    WndProcData->AllowResize = FALSE;
    #endif
    LOGD(INIT, "InitialiseOpenGLWindow done.\n");
    return true;
}

void FinaliseOpenGLWindow( void)
{
    LOGD(INIT, "FinaliseOpenGLWindow\n");
#if HOOK_WNDPROC
    //LOGD(INIT, "FinaliseOpenGLWindow hwnd=%x iswindow=%d, proc=%x %x\n", hWND, IsWindow(hWND), GetWindowLong(hWND, GWL_WNDPROC), WndProcData->WindProcHook);
    if(IsWindow(hWND))
    {
        if(hWND != testmode_wnd)
        {
            LONG curWndProc = GetWindowLong(hWND, GWL_WNDPROC);
            if(curWndProc == (LONG)WndProcData->WindProcHook)
            {
                LOGD(INIT, "restore window proc %x\n", WndProcData->OldWndProc);
                SetWindowLong(hWND, GWL_WNDPROC, (LONG)WndProcData->OldWndProc);
                WndProcData->hwnd = NULL;
                WndProcData->OldWndProc = NULL;
            }
            else
                LOGD(INIT, "skip restore window proc: %x, cur=%x\n", WndProcData->OldWndProc, curWndProc);
        }
    }
    else
    {
        WndProcData->hwnd = NULL;
        WndProcData->OldWndProc = NULL;
    }
#endif

    //wglMakeCurrent( NULL, NULL );
    //wglDeleteContext( hRC ); //context is delete on thread detach

    //some client calls grSstWinClose/grSstWinOpen again when losing focus (Alt+Tab)
    //delete this context so that grSstWinClose acts properly 
    DeleteContext();

    DWORD cpid = GetCurrentProcessId();
#if CREATE_TESTWINDOW
    if(hWND == testmode_wnd)
    {
        DestroyWindow(testmode_wnd);
        UnregisterClass(testmode_classname, testmode_cls.hInstance);
        testmode_wnd = NULL;
        testmode_clsreg = 0;

        if(oldActiveWnd)
        {
            DWORD pid = 0;
            GetWindowThreadProcessId(oldActiveWnd, &pid);
            if(pid != cpid)
                oldActiveWnd = NULL;
        }
        if(oldActiveWnd)
            SetActiveWindow(oldActiveWnd); //restore active window or may crash on some clients
        oldActiveWnd = NULL;
    }
#endif

    if ( ramp_stored )
    {
        #if 0
        HDC pDC = GetDC( NULL );
        #else
        HDC pDC = hDC;
        #endif

        BOOL res = SetDeviceGammaRamp( pDC, &old_ramp );

        ReleaseDC( NULL, pDC );
    }

    ReleaseDC( hWND, hDC );
    hDC = NULL;
    hWND = NULL;

#if FOREGROUND_FIXUP
    LOGD(INIT, "list of windows: ");
    EnumWindows(EnumNextWindowsProc, (LPARAM)cpid);
    LOGD(INIT, "\n");
#endif

    LOGD(INIT, "FinaliseOpenGLWindow done\n");
}

void ChangeDesktopResolution(FxU32& w, FxU32& h, int fullscreen)
{
    if(full_screen == 0 || full_screen == 2) //windowed, or force desktop
    {
        //if(!IsCDSHooked() || GetGlideEnv().env == ENV_3DFXGL) //if not hooked: 1)failed, 2) client just run in window mode
        {
            //check if client is in window mode (resolution not changed), if yes, don't call ResetScreenMode to avoid screen blink.
            DEVMODE m;
            EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &m);
            LONG w = m.dmPelsWidth;
            LONG h = m.dmPelsHeight;
            LOGD(INIT, "current display size %d %d\n", w, h);
            HDC hDC = GetDC(NULL);
            LONG bpp = GetDeviceCaps(hDC, BITSPIXEL);
            ReleaseDC(NULL, hDC);
            if(w != DesktopWidth || h != DesktopHeight || bpp != DesktopColorDepth)
                ResetScreenMode();

            //clients may switch to glide in the middle of running, and before that, ENUM_REGISTRY_SETTINGS may be already altered by it
            //try to reset the mode to default
            if(!fullscreen && (DesktopWidth <= Glide.WindowWidth || DesktopHeight <= Glide.WindowHeight))
            {
                LOGD(INIT, "try to reset screen mode.\n");
                ResetScreenMode();
                EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &m);
                DesktopWidth = m.dmPelsWidth;
                DesktopHeight = m.dmPelsWidth;
                HDC hDC = GetDC(NULL);
                LONG bpp = GetDeviceCaps(hDC, BITSPIXEL);
                ReleaseDC(NULL, hDC);
                DesktopColorDepth = bpp;
            }
        }
    }

    if(fullscreen)
    {
        w = DesktopWidth;
        h = DesktopHeight;
    }
    else
    {
        RECT workarea = {0};
        #if defined(_MSC_VER)
        //SystemParametersInfo(SPI_GETWORKAREA, 0, &workarea, 0); //not working properly for wine when mode changed.
        //need test for vc6
        MONITORINFO info;
        info.cbSize = sizeof(MONITORINFO);
        POINT pt = { 0, 0 };
        GetMonitorInfo(MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY), &info);
        workarea = info.rcWork;
        #else
        MONITORINFO info;
        info.cbSize = sizeof(MONITORINFO);
        GetMonitorInfo(MonitorFromWindow(GetDesktopWindow(), MONITOR_DEFAULTTONEAREST), &info);
        workarea = info.rcWork;
        #endif

        w = workarea.right - workarea.left;
        h = workarea.bottom - workarea.top;
        LOGD(INIT, "workarea size: %d %d\n", w, h);
        if(w == DesktopWidth && h == DesktopHeight)
        {
            //hard fix for wine
            h -= 80;
        }

        RECT rect;
        rect.left = 0;
        rect.right = 800;
        rect.top = 0;
        rect.bottom = 600;

        RECT adj = rect;
        AdjustWindowRectEx( &adj, 
                            WS_OVERLAPPED|WS_BORDER|WS_CAPTION,
                            FALSE,
                            WS_EX_APPWINDOW);

        w -= (adj.right-adj.left)-(rect.right-rect.left); //adj.w - rect.w
        h -= (adj.bottom-adj.top)-(rect.bottom-rect.top); //adj.h - rect.h
    }
}

void SetGamma(float value[3])
{
    struct
    {
        WORD red[256];
        WORD green[256];
        WORD blue[256];
    } ramp;
    int i;

    for ( i = 0; i < 256; i++ )
    {
        WORD v0 = (WORD)( 0xffff * pow( i / 255.0, 1.0 / value[0] ) );
        WORD v1 = (WORD)( 0xffff * pow( i / 255.0, 1.0 / value[1] ) );
        WORD v2 = (WORD)( 0xffff * pow( i / 255.0, 1.0 / value[2] ) );

        ramp.red[ i ] = ( v0 & 0xff00 );
        ramp.green[ i ] = ( v1 & 0xff00 );
        ramp.blue[ i ] = ( v2 & 0xff00 );
    }

    //change desktop ramp is weird on win 10.5
    #if 0
    if(full_screen && ramp_stored)
    {
        HDC pDC = GetDC( NULL );
        BOOL res = SetDeviceGammaRamp( pDC, &ramp );
        ReleaseDC( NULL, pDC );
    }
    else
    #endif
    if(ramp_stored)
    {
        HDC pDC = hDC;
        BOOL res = SetDeviceGammaRamp( pDC, &ramp );
    }
}

void RestoreGamma()
{

}

bool SetScreenMode(int &xsize, int &ysize)
{
    HDC     hdc;
    FxU32   bits_per_pixel;
    bool    found;
    DEVMODE DevMode;

    hdc = GetDC( hWND );
    bits_per_pixel = GetDeviceCaps( hdc, BITSPIXEL );
    ReleaseDC( hWND, hdc );
    
    found = false;
    DevMode.dmSize = sizeof( DEVMODE );
    
    for ( int i = 0; 
          !found && EnumDisplaySettings( NULL, i, &DevMode ) != false; 
          i++ )
    {
        if ( ( DevMode.dmPelsWidth == (FxU32)xsize ) && 
             ( DevMode.dmPelsHeight == (FxU32)ysize ) && 
             ( DevMode.dmBitsPerPel == bits_per_pixel ) )
        {
            found = true;
        }
    }
    
    return ( found && ChangeDisplaySettings( &DevMode, CDS_RESET|CDS_FULLSCREEN ) == DISP_CHANGE_SUCCESSFUL );
}

void ResetScreenMode()
{
    ChangeDisplaySettings( NULL, 0);
}

void SwapBuffers(int swap_interval)
{
    static int last_interval = -1;
    static bool enablevsync = CFG_GetInt("render.VSync");
    if(last_interval != swap_interval)
    {
        if(p_wglSwapIntervalEXT && enablevsync)
            p_wglSwapIntervalEXT(max(1,swap_interval));
        last_interval = swap_interval;
    }
    SwapBuffers(hDC);
}

void* GetContext()
{
    #if 0 //hDC will be checked in MakeCurrent
    if(hDC == NULL)
        hTLRC = NULL;
    #endif

    return (void*)hTLRC;
}

void* CreateContext()
{
    if(hWND == NULL || hDC == NULL)
    {
        LOGE(INIT, "Create context without HWND and HDC.\n");
        return 0;
    }

    hTLRC = wglCreateContext( hDC );

    if(hTLRC == NULL)
    {
        MessageBox(hWND, "wglCreateContext failed", "error", MB_OK);
        exit (1);
    }

    //NOTE: OGLGetProcAddress needs a context, 
    //we create a normal context, make it current, then get proc addr, and create another debug context,
    //and delete the initial context
    int debugOGL = CFG_GetInt("debug.debugOpenGL") && GLExt._GL_ARB_debug_output;
    if(debugOGL || (SHARED_CONTEXT && hSharedRC)) //GLExt._GL_ARB_debug_output will be inited after initial testing mode
    {
        HGLRC hglrc = NULL;
        if(debugOGL)
            LOGD(INIT, "create debug GL context.\n");

        TransientContext = TRUE;
        MakeCurrent();
        TransientContext = FALSE;
        
        if(!p_wglCreateContextAttribsARB)
            p_wglCreateContextAttribsARB = (PFNWGLCREATECONTEXTATTRIBSARB)OGLGetProcAddress("wglCreateContextAttribsARB");

        if(p_wglCreateContextAttribsARB)
        {
            GLint attribs[] = {WGL_CONTEXT_FLAGS_ARB, WGL_CONTEXT_DEBUG_BIT_ARB, 0, 0};
            if(!debugOGL) attribs[0] = attribs[1] = 0;
            hglrc = p_wglCreateContextAttribsARB(hDC, hSharedRC, attribs);
        }
        else
            LOGE(INIT, "wglCreateContextAttribsARB does not exist.\n");
        
        if(!hglrc)
        {
            LOGE(INIT, "wglCreateContextAttribsARB failed.\n");
        }
        else
        {
            LOGD(INIT, "deleting temporary context: ");
            DeleteContext();
            hTLRC = hglrc;
            if(debugOGL)
                LOGD(INIT, "debug context created.\n");
        }
    }

    context_list.insert(hTLRC);
    LOGD(INIT, "context %x created for tid: %x, total contexts: %u\n", hTLRC, GetCurrentThreadId(), context_list.size());
        MakeCurrent();
    return (void*)hTLRC;
}

void DeleteContext()
{
    if(hTLRC == NULL)
        return;
    context_list.erase(hTLRC);

    if(hCurrentRC == hTLRC)
        hCurrentRC = NULL;

#if SHARED_CONTEXT
    if(hSharedRC == hTLRC)
    {
        LOGD(INIT, "clear shared context %x, ", hSharedRC);
        hSharedRC = context_list.size() ? *context_list.begin() : NULL; //all contexts are shared, any one is OK.
        LOGD(INIT, "new shared context %x\n", hSharedRC);
    }
#endif

    if(wglGetCurrentContext() == hTLRC)
    {
        wglMakeCurrent(NULL, NULL);
    }
    if( wglDeleteContext(hTLRC) )
    {
        LOGD(INIT, "delete context %x for tid: %x, total context left: %u\n", hTLRC, GetCurrentThreadId(), context_list.size());
    }
    else
    {
        LOGE(INIT, "wglDeleteContext failed\n");
    }
    hTLRC = NULL;
}

#ifdef GLIDE3
bool DeleteContext(GrContext_t context)
{
    bool ret = false;
    if(!context)
        return ret;

    HGLRC hGLRC = (HGLRC)context;
    ContextList::iterator i = context_list.find(hGLRC);

    if( i != context_list.end())
    {
        if(wglGetCurrentContext() == hGLRC)
        {
            wglMakeCurrent(NULL, NULL);
        }
        context_list.erase(i);

        LOGD(INIT, "delete context %x from tid: %x, total context left: %u\n", hGLRC, GetCurrentThreadId(), context_list.size());
        wglDeleteContext(hGLRC);

        if(hTLRC == hGLRC)
            hTLRC = NULL;
        if(hCurrentRC == hGLRC)
            hCurrentRC = NULL;

#if SHARED_CONTEXT
    if(hSharedRC == hGLRC)
    {
        LOGD(INIT, "clear shared context %x, ", hSharedRC);
        hSharedRC = context_list.size() ? *context_list.begin() : NULL; //all contexts are shared, any one is OK.
        LOGD(INIT, "new shared context %x\n", hSharedRC);
    }
#endif

        ret = true;
    }

	return ret;
}
#endif

int DeleteAllContexts()
{
#if HOOK_WNDPROC
    if(WndProcData)
    {
        if(!WndProcData->hwnd 
            || (IsWindow(WndProcData->hwnd) && GetWindowLong(WndProcData->hwnd, GWL_WNDPROC) == (LONG)WndProcData->WindProcHook))
        {
            if(IsWindow(WndProcData->hwnd))
                SetWindowLong(WndProcData->hwnd, GWL_WNDPROC, (LONG)WndProcData->OldWndProc);
            LOGD(INIT, "free windproc data\n");
            VirtualFree(WndProcData, PERSIST_WNDPROC_SIZE, MEM_DECOMMIT|MEM_RELEASE);
            WndProcData = NULL;
        }
        else
        {
            LOGD(INIT, "keep windproc data\n");
            WndProcData->Addr = (LONG)WndProcData->OldWndProc;
            //WndProcData->hwnd = NULL; //don't set to NULL: potential recursion after next grGlideInit with the same window
        }
    }
#endif //HOOK_WNDPROC

    int count = (int)context_list.size();

    LOGD(INIT, "delete all contexts from tid %x: ", GetCurrentThreadId());
     //release all context for threads
    for(ContextList::iterator i = context_list.begin(); i != context_list.end(); ++i)
    {
        LOGD(INIT, "%x ", *i);
        if(wglGetCurrentContext() == *i)
            wglMakeCurrent(NULL, NULL);
        wglDeleteContext(*i);
    }
    LOGD(INIT, "\n");
    context_list.clear();
    hCurrentRC = NULL;

    if( mode_changed )
    {
        ResetScreenMode( );
    }
    return count;
}

FxBool MakeCurrent()
{
    if(hTLRC == NULL || hDC == NULL)
    {
        Sleep_millisec(50); //same some CPU if frequently called
        LOGE(INIT, "MakeCurrent with current context/HDC NULL.\n");
        return 0;
    }

#if !HOOK_WNDPROC || 1  //still needs this for some clients to keep to window style (caption/borders)
                        //i.e. NFS2SE use ddraw fullscreen instead of ChangeDisplaySettings.
    //client may resize window after grSstWinOpen, check it
    if((!full_screen || full_screen == 2) && !IsIconic(hWND))
    {
        static unsigned int tick = 0;
        static unsigned int lasttick = 0;
        tick = GetTickCount();
        if(tick - lasttick >= 100) //no need to check every frame. and don't care about overflow
        {
            //LOGD(INIT, "full_screen=%d\n", full_screen);
            RECT rect;
            GetClientRect(hWND, &rect);
            RECT wrect;
            GetWindowRect(hWND, &wrect);
            
            if(full_screen == 2)
            {
                if(wrect.left != 0 || wrect.top != 0 || wrect.right != (int)OpenGL.DesktopWidth || wrect.bottom != (int)OpenGL.DesktopHeight)
                {
                    SetWindowPos(hWND, HWND_TOPMOST, 0, 0, OpenGL.DesktopWidth, OpenGL.DesktopHeight, SWP_ASYNCWINDOWPOS|SWP_NOSENDCHANGING|SWP_FRAMECHANGED|SWP_NOREDRAW);
                    LOGD(INIT, "Set desktop %d %d %d %d\n", 0, 0, OpenGL.DesktopWidth, OpenGL.DesktopHeight);
                }
            }
            else
            { 
                int x = (workarea_w - (wrect.right-wrect.left))/2;
                int y = (workarea_h - (wrect.bottom-wrect.top))/2;
                //LOGD(INIT, "%d %d %d %d %d %d\n", x, y, wrect.left, wrect.top, workarea_w, workarea_h);

                if(wrect.left != x || wrect.top != y
                    || rect.right-rect.left != OpenGL.WindowWidth || rect.bottom-rect.top != OpenGL.WindowHeight
                    //|| (GetWindowLong(hWND, GWL_STYLE)&(WS_BORDER|WS_CAPTION)) != (WS_BORDER|WS_CAPTION) 
                )
                {
                    SetWindowLong(hWND, GWL_STYLE, 
                        (GetWindowLong(hWND, GWL_STYLE)|WS_BORDER|WS_CAPTION) & (~(WS_SIZEBOX|WS_MAXIMIZEBOX|WS_SYSMENU)));
                    rect.left = 0;
                    rect.right = OpenGL.WindowWidth;
                    rect.top = 0;
                    rect.bottom = OpenGL.WindowHeight;
                    AdjustWindowRectEx( &rect, 
                                        GetWindowLong(hWND, GWL_STYLE ),
                                        GetMenu(hWND) != NULL,
                                        GetWindowLong(hWND, GWL_EXSTYLE ) );

                    int w = rect.right - rect.left;
                    int h = rect.bottom - rect.top;
                    x = (workarea_w - w)/2;
                    y = (workarea_h - h)/2;
                    SetWindowPos(hWND, HWND_TOPMOST, x, y, w, h, SWP_ASYNCWINDOWPOS|SWP_NOSENDCHANGING|SWP_FRAMECHANGED|SWP_NOREDRAW);
                    LOGD(INIT, "Move window %d %d %d %d\n", x, y, w, h);
                }
            }
            lasttick = tick;
        }
    }
#endif

    if(hCurrentRC == hTLRC)
        return true;

    LOGD(OPENGL_DEBUG|INIT, "make current tid=%x: %x => %x\n", GetCurrentThreadId(), hCurrentRC, hTLRC);

    SetLastError(NO_ERROR);
    FxBool result = wglMakeCurrent( hDC, hTLRC);
    if( !result )
    {
        char error[64];
        snprintf(error, sizeof(error)-1, "error %x", GetLastError());
        LOGE(INIT, "wglMakeCurrent failed. %s\n", error);

        #if 1
        MessageBox(hWND, "wglMakeCurrent failed\n", error, MB_OK);
        exit (1);
        #endif
    }

    hCurrentRC = hTLRC;

    if(!TransientContext && !WindowIniting)
        InitOpenGL(); //sync glide states to GL

    return result;
}


#if HOOK_WNDPROC

static LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    BOOL chain = TRUE;
    LRESULT ret;

    WNDPROC oldwndproc = WndProcData->OldWndProc;
    WNDPROC curproc = (WNDPROC)GetWindowLong(hwnd, GWL_WNDPROC);
    //LOGD(INIT, "WndProc %x %x %x %x msg %x\n", curproc, WndProcData->WindProcHook, oldwndproc, DefWindowProc, uMsg);

    if(uMsg == WM_WINDOWPOSCHANGING)
    {
        //LOGD(INIT, "WM_WINDOWPOSCHANGING %d\n", WndProcData->AllowResize);
        WINDOWPOS* wps = (WINDOWPOS*)lParam;
        if(WndProcData->AllowResize)
        {
            WndProcData->AllowResize = FALSE;
        }
        else
        {
            wps->flags |= SWP_NOMOVE | SWP_NOSIZE;
            ret = 0;
            chain = FALSE;
        }
    }
    #if 1
    else if(uMsg == WM_CLOSE)
    {
        //LOGD(INIT, "WM_CLOSE\n");
        ret = CallWindowProc(oldwndproc, hwnd, uMsg, wParam, lParam);
        if(curproc == WndProcData->WindProcHook)
        {
            LOGD(INIT, "restore window proc %x on WM_CLOSE\n", oldwndproc);
            SetWindowLong(hwnd, GWL_WNDPROC, (LONG)oldwndproc);
            WndProcData->hwnd = NULL;
            WndProcData->OldWndProc = NULL;
        }
        chain = FALSE;
    }
    #endif
    else if(uMsg == WM_SHOWWINDOW)
    {
        LOGD(INIT, "WM_SHOWWINDOW %d\n", wParam);

        ret = CallWindowProc(oldwndproc, hwnd, uMsg, wParam, lParam);
        if(oldwndproc != DefWindowProc && !wParam 
            && curproc == WndProcData->WindProcHook
        )
        {
            LOGD(INIT, "restore window proc %x on WM_SHOWWINDOW\n", oldwndproc);
            SetWindowLong(hwnd, GWL_WNDPROC, (LONG)oldwndproc);
            WndProcData->hwnd = NULL;
            WndProcData->OldWndProc = NULL;
        }
        chain = FALSE;
    }

    if(chain)
        ret = CallWindowProc(oldwndproc, hwnd, uMsg, wParam, lParam);
    return ret;
}

#endif //HOOK_WNDPROC

#if FOREGROUND_FIXUP
BOOL CALLBACK EnumNextWindowsProc(HWND hWnd, LPARAM lParam) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hWnd, &pid);
    if (pid == lParam)
    {
        LOGD(INIT, " %x ", hWnd);
        if( IsWindowVisible(hWnd) && !IsIconic(hWnd) )
        {
            LOGD(INIT, " fg-%x ", hWnd);
            if(!SetForegroundWindow(hWnd))
                LOGD(INIT, "-failed:%x", GetLastError());
            else
            {
                //not working, WINE related? https://bugs.winehq.org/show_bug.cgi?id=2155 probably fixed in v10.5. 04/2025
                //but I'm using 10.7.
                ShowWindow(hWnd, SW_HIDE);

                int safecount = 256;
                MSG msg;
                while(PeekMessage(&msg, hWnd, 0, 0, PM_REMOVE) && (--safecount > 0))
                {
                    TranslateMessage(&msg); 
                    DispatchMessage(&msg);
                }
                ShowWindow(hWnd, SW_SHOW);
                SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOSIZE|SWP_NOMOVE);
                Sleep_millisec(50);
                safecount = 256;
                while(PeekMessage(&msg, hWnd, 0, 0, PM_REMOVE) && (--safecount > 0))
                {
                    TranslateMessage(&msg); 
                    DispatchMessage(&msg);
                }
                SetForegroundWindow(hWnd);
            }
            return FALSE;
        }
    }
    return TRUE; // continue
}
#endif

HWND GetHWND()
{
    return hWND;
}

#endif // !C_USE_SDL && WIN32
