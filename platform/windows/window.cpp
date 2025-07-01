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
//**************************************************************
#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#if !defined C_USE_SDL && defined WIN32

#include <io.h>
#include <math.h>
#include <stdio.h>

#include "OpenGlide.h"
#include <winuser.h>
#include "GLExtensions.h"
#include "platform/window.h"
#include "platform/openglext.h"
#include <set>

#define WGL_CONTEXT_FLAGS_ARB 0x2094 
typedef HGLRC (WINAPI *PFNWGLCREATECONTEXTATTRIBSARB)(HDC dc, HGLRC share, const GLint *attribs);
static PFNWGLCREATECONTEXTATTRIBSARB p_wglCreateContextAttribsARB = NULL;

//create window for CREATE_WINDOW_TESTINGMODE
//otherwise might crash on client quaility settings switching.
#define CREATE_WINDOW 1
#define HOOK_WNDPROC 1


ThreadLocal HGLRC hTLRC;
static HGLRC hCurrentRC;
typedef std::set<HGLRC> ContextList;
static ContextList context_list; 

static HDC   hDC;
static HWND  hWND;

static struct
{
    FxU16 red[ 256 ];
    FxU16 green[ 256 ];
    FxU16 blue[ 256 ];
} old_ramp;

static BOOL ramp_stored  = false;
static BOOL mode_changed = false;
static int full_screen = 0;
static int workarea_w;
static int workarea_h;

#if CREATE_WINDOW
static const char testmode_classname[] = "openglide windows";
static WNDCLASS testmode_cls;
static HWND testmode_wnd;
static ATOM testmode_clsreg;
static HWND oldActiveWnd;
#endif

#if HOOK_WNDPROC
WNDPROC oldWndProc;
LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if(uMsg == WM_WINDOWPOSCHANGING)
    {
        WINDOWPOS* wps = (WINDOWPOS*)lParam;
        wps->flags |= SWP_NOMOVE | SWP_NOSIZE;
        //wps->flags &= ~(SWP_FRAMECHANGED|SWP_DRAWFRAME);
        return 0;
    }
    else
        return oldWndProc(hwnd, uMsg, wParam, lParam);
}
#endif

bool InitialiseOpenGLWindow(FxU wnd, int x, int y, int width, int height)
{
    PIXELFORMATDESCRIPTOR   pfd;
    int                     PixFormat;
    unsigned int            BitsPerPixel;
    HWND                    hwnd = (HWND) wnd;

    bool fullscrenn = (hwnd == NULL);
    bool testing = wnd == CREATE_WINDOW_TESTINGMODE;
    #if CREATE_WINDOW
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

    mode_changed = false;

    full_screen = CFG_GetInt("mode.FullScreen");
    if (full_screen && !testing)
    {
        if(full_screen == 2) //desktop
        {
            //ResetScreenMode();
            //GetDesktopResolution(OpenGL.DesktopWidth, OpenGL.DesktopHeight, full_screen);
            SetWindowLong(hwnd, 
                       GWL_STYLE, 
                       WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS );
            SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, OpenGL.DesktopWidth, OpenGL.DesktopHeight, SWP_FRAMECHANGED|SWP_NOSENDCHANGING|SWP_NOCOPYBITS|SWP_NOREDRAW);
        }
        else
        {
            mode_changed = SetScreenMode( width, height );
            SetWindowLong( hwnd, 
                       GWL_STYLE, 
                       WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS );
            SetWindowPos(hwnd, NULL, 0, 0, width, height, SWP_FRAMECHANGED|SWP_NOSENDCHANGING|SWP_NOCOPYBITS|SWP_NOREDRAW);
        }
    }
    else
    {
        //ResetScreenMode();
        RECT workarea = {0};
        SystemParametersInfo(SPI_GETWORKAREA, 0, &workarea, 0);
        workarea_w = workarea.right - workarea.left;
        workarea_h = workarea.bottom - workarea.top;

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
        SetWindowPos(hwnd, NULL, x, y, w, h, SWP_FRAMECHANGED|SWP_NOSENDCHANGING|SWP_NOCOPYBITS|SWP_NOREDRAW);
        //process message to make window changes immediately
        int safecount = 256; //msg queue never empty in WINE?
        MSG msg;
        while(PeekMessage(&msg, NULL, 0, 0, PM_REMOVE) && (--safecount > 0))
        {
            //LOGD(INIT, "msg: %x, hwnd=%x", msg.message, msg.hwnd); 0xF? WM_PAINT
            TranslateMessage(&msg); 
            DispatchMessage(&msg);
        }
    }
    hWND = hwnd;

    hDC = GetDC( hwnd );
    if(hDC == NULL)
    {
        MessageBox(hwnd, "GetDC failed", "error", MB_OK);
        exit (1);
    }

    BitsPerPixel = GetDeviceCaps( hDC, BITSPIXEL );

    ZeroMemory( &pfd, sizeof( pfd ) );
    pfd.nSize        = sizeof( pfd );
    pfd.nVersion     = 1;
    pfd.dwFlags      = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType   = PFD_TYPE_RGBA;
    pfd.cColorBits   = BitsPerPixel;
    pfd.cDepthBits   = BitsPerPixel;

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

    HDC pDC = GetDC( NULL );

    ramp_stored = GetDeviceGammaRamp( pDC, &old_ramp );

    ReleaseDC( NULL, pDC );

#if HOOK_WNDPROC
    if(hwnd != testmode_wnd && full_screen != 1)
        oldWndProc = (WNDPROC)SetWindowLong(hwnd, GWL_WNDPROC, (LONG)WndProc);
#endif
    ENSURE_GLCONTEXT();
    return true;
}

void FinaliseOpenGLWindow( void)
{
    //wglMakeCurrent( NULL, NULL );
    //wglDeleteContext( hRC ); //context is delete on thread detach

    //some client calls grSstWinClose/grSstWinOpen again when losing focus (Alt+Tab)
    //delete this context so that grSstWinClose acts properly 
    DeleteContext();

#ifndef GLIDE3
    if(context_list.size() > 0) //release all context for threads
    {
        LOGD(INIT, "FinaliseOpenGLWindow: delete all contexts.\n");
        for(ContextList::iterator i = context_list.begin(); i != context_list.end(); ++i)
            wglDeleteContext(*i);
        context_list.clear();
    }
#else
    if(context_list.size() == 0)
#endif
    {
        if ( ramp_stored )
        {
            HDC pDC = GetDC( NULL );

            BOOL res = SetDeviceGammaRamp( pDC, &old_ramp );

            ReleaseDC( NULL, pDC );
        }

        ReleaseDC( hWND, hDC );
        hDC = NULL;

        if( mode_changed )
        {
            ResetScreenMode( );
        }
    }

#if CREATE_WINDOW
    if(hWND == testmode_wnd)
    {
        DestroyWindow(testmode_wnd);
        UnregisterClass(testmode_classname, testmode_cls.hInstance);
        testmode_clsreg = 0;
    }
    if(oldActiveWnd)
        SetActiveWindow(oldActiveWnd); //restore active window or may crash on some clients
    oldActiveWnd = NULL;
#endif
    hWND = NULL;
}

extern "C"
{
    extern BOOL IsCDSHooked();
    extern DWORD DesktopWidth;
    extern DWORD DesktopHeight;
    extern DWORD DesktopColorDepth;
}

void ChangeDesktopResolution(FxU32& w, FxU32& h, int fullscreen)
{
    if(full_screen == 0 || full_screen == 2) //windowed, or force desktop
    {
        if(!IsCDSHooked())
        {
            DEVMODE m;
            EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &m);
            LONG w = m.dmPelsWidth;
            LONG h = m.dmPelsHeight;
            HDC hDC = GetDC(NULL);
            LONG bpp = GetDeviceCaps(hDC, BITSPIXEL);
            ReleaseDC(NULL, hDC);
            if(w != DesktopWidth || h != DesktopHeight || bpp != DesktopColorDepth)
                ResetScreenMode();
        }
    }

    if(fullscreen)
    {
        DEVMODE fsmode;
        fsmode.dmSize = sizeof( DEVMODE );
        w = h = 0;
        if(EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &fsmode))
        {
            w = fsmode.dmPelsWidth;
            h = fsmode.dmPelsHeight;
        }
    }
    else
    {
        RECT workarea = {0};
        SystemParametersInfo(SPI_GETWORKAREA, 0, &workarea, 0);
        w = workarea.right - workarea.left;
        h = workarea.bottom - workarea.top;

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

void SetGamma(float value)
{
    struct
    {
        WORD red[256];
        WORD green[256];
        WORD blue[256];
    } ramp;
    int i;
    HDC pDC = GetDC( NULL );

    for ( i = 0; i < 256; i++ )
    {
        WORD v = (WORD)( 0xffff * pow( i / 255.0, 1.0 / value ) );

        ramp.red[ i ] = ramp.green[ i ] = ramp.blue[ i ] = ( v & 0xff00 );
    }

    BOOL res = SetDeviceGammaRamp( pDC, &ramp );

    ReleaseDC( NULL, pDC );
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
    ChangeDisplaySettings( NULL, 0 );
}

void SwapBuffers(int swap_interval)
{
    static int last_interval = -1;
    if(last_interval != swap_interval)
    {
        if(p_wglSwapIntervalEXT && GLExt._WGL_EXT_swap_control)
            p_wglSwapIntervalEXT(max(1,swap_interval));
        last_interval = swap_interval;
    }
    SwapBuffers(hDC);
}

void* GetContext()
{
    if(hDC == NULL)
        hTLRC = NULL;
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
    int debugOGL = CFG_GetInt("debug.debugOpenGL");
    if(debugOGL && GLExt._GL_ARB_debug_output) //GLExt._GL_ARB_debug_output will be inited after initial testing mode
    {
        HGLRC hglrc = NULL;
        LOGD(INIT, "create debug GL context.\n");

        MakeCurrent();
        
        if(!p_wglCreateContextAttribsARB)
            p_wglCreateContextAttribsARB = (PFNWGLCREATECONTEXTATTRIBSARB)OGLGetProcAddress("wglCreateContextAttribsARB");

        if(p_wglCreateContextAttribsARB)
        {
            GLint attribs[] = {WGL_CONTEXT_FLAGS_ARB, WGL_CONTEXT_DEBUG_BIT_ARB, 0, 0};
            hglrc = p_wglCreateContextAttribsARB(hDC, NULL, attribs);
        }
        else
            LOGE(INIT, "wglCreateContextAttribsARB does not exist.\n");
        
        if(!hglrc)
        {
            LOGE(INIT, "wglCreateContextAttribsARB falied.\n");
        }
        else
        {
            DeleteContext();
            hTLRC = hglrc;
            LOGD(INIT, "debug context created.\n");
        }
    }

    context_list.insert(hTLRC);
    LOGD(INIT, "context created for tid: %x, total contexts: %u\n", GetCurrentThreadId(), context_list.size());
    //new context has saperated rendersates, needs reset states
    if(context_list.size() > 1)
    {
        MakeCurrent();
        InitOpenGL();
        GrState s;
        grGlideGetState(&s);
        grGlideSetState(&s);
    }
    return (void*)hTLRC;
}

void DeleteContext()
{
    if(hTLRC == NULL)
        return;
    context_list.erase(hTLRC);
    if(wglGetCurrentContext() == hTLRC)
    {
        wglMakeCurrent(NULL, NULL);
    }
    if( wglDeleteContext(hTLRC) )
    {
        hTLRC = NULL;
        LOGD(INIT, "delete context for tid: %x, total context left: %u\n", GetCurrentThreadId(), context_list.size());
    }
    else
    {
        LOGE(INIT, "wglDeleteContext failed\n");
    }
}

#ifdef GLIDE3
bool DeleteContext(GrContext_t context)
{
    bool ret = false;
    HGLRC hGLRC = (HGLRC)context;
    ContextList::iterator i = context_list.find(hGLRC);

    if( i != context_list.end())
    {
        if(wglGetCurrentContext() == hGLRC)
        {
            wglMakeCurrent(NULL, NULL);
        }
        context_list.erase(i);

        wglDeleteContext(hGLRC);

        if(hTLRC == hGLRC)
            hTLRC = NULL;

        ret = true;
    }

    if(context_list.size() == 0)
    {
        if ( ramp_stored )
        {
            HDC pDC = GetDC( NULL );

            BOOL res = SetDeviceGammaRamp( pDC, &old_ramp );

            ReleaseDC( NULL, pDC );
        }

        ReleaseDC( hWND, hDC );
        hDC = NULL;

        if( mode_changed )
        {
            ResetScreenMode( );
        }
    }
	return ret;
}
#endif

FxBool MakeCurrent()
{
    if(hTLRC == NULL)
    {
        LOGE(INIT, "MakeCurrent with current context NULL.\n");
        return 0;
    }

#if !HOOK_WNDPROC || 1 //still needs this for some clients to keep to window style (caption/borders)
    //client may resize window after grSstWinOpen, check it
    if((!full_screen || full_screen == 2) && !IsIconic(hWND))
    {
        static unsigned int tick = 0;
        static unsigned int lasttick = 0;
        tick = GetTickCount();
        if(tick - lasttick >= 100) //no need to check every time, don't care about overflow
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
            else if(wrect.left < 0 || wrect.top < 0 || wrect.left > workarea_w/2 || wrect.top > workarea_h/2
                || rect.right-rect.left != OpenGL.WindowWidth || rect.bottom-rect.top != OpenGL.WindowHeight)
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
                int x = (workarea_w - w)/2;
                int y = (workarea_h - h)/2;
                SetWindowPos(hWND, HWND_NOTOPMOST, x, y, w, h, SWP_ASYNCWINDOWPOS|SWP_NOSENDCHANGING|SWP_FRAMECHANGED|SWP_NOREDRAW);
                LOGD(INIT, "Move window %d %d %d %d\n", x, y, w, h);
            }
            lasttick = tick;
        }
    }
#endif

    if(hCurrentRC == hTLRC)
        return true;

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
    return result;
}


#endif // !C_USE_SDL && WIN32
