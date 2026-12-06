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

#include "OpenGlide.h"
#include <winuser.h>
#include "GLExtensions.h"
#include "platform/window.h"
#include "platform/openglext.h"
#include "win32_config.h"

//create window for CREATE_WINDOW_TESTINGMODE
//otherwise might crash on client quaility settings switching,
//or if clients haven't created a window yet
#define CREATE_TESTWINDOW 1

//magic to create a window for testing, usually it's safe (no collision to real handle) because it's not aligned to 4 bytes, but
//it actually depends on the windows system implementation, which might utilize the last 2 bits.
#define CREATE_WINDOW_TESTINGMODE 0xbeaf2333

#define HOOK_WNDPROC 1
#define PERSIST_WNDPROC 1 //keep wndproc in memory after unloading, incase wndproc is referenced by clients.
#define PERSIST_WNDPROC_SIZE 4096

//OpenGL ICDs hooks windows events (focus/activate/show/hide/size etc.) to trigger grSstWinOpen/grSstWinClose,
//disable them by not chaining the hooks, to avoid recursion
//not needed by current hacks for wine, needs more tests

//it might have a bad impact on Windows gl driver, (if the driver uses hooks?)
//on win11 after context creation, resizing window with hook chain skipping makes
//an incorrect presentation area: 1/4 backbbuffer shown in whole window,
//so context creation is moved to the last phase.
#define SETUP_WINDOWSHOOK 1

#define SHARED_CONTEXT 1

//fix window not moving properly by hide and show (WINE specific)
#define WINOWPOS_FIX_WINE 1

#define PROCESS_MESSAGES(_hwnd) do {\
    int safecount = 0x7FFFFFFF; \
    MSG msg; \
    while(PeekMessage(&msg, _hwnd, 0, 0, PM_REMOVE) && (--safecount>0)) \
    { \
        /*LOGD(INIT, "msg: %x, hwnd=%p wndproc=%p\n", msg.message, msg.hwnd, GetWindowLongPtr(hwnd, GWLP_WNDPROC));*/ /*0xF? WM_PAINT*/ \
        TranslateMessage(&msg); \
        DispatchMessage(&msg); \
    } \
} while(0)

static DWORD DesktopWidth;
static DWORD DesktopHeight;
static DWORD DesktopColorDepth;
static inline void InitDesktopResolution()
{
    if(!DesktopWidth || !DesktopHeight || !DesktopColorDepth)
    {
        DEVMODE m;
        ZeroMemory(&m, sizeof(m));
        m.dmSize = sizeof(DEVMODE);
        EnumDisplaySettings(NULL, ENUM_REGISTRY_SETTINGS, &m);
        DesktopWidth = m.dmPelsWidth;
        DesktopHeight = m.dmPelsHeight;
        DesktopColorDepth = m.dmBitsPerPel;
        LOGD(INIT|DEFAULT, "Desktop size: %d %d %dbpp\n", DesktopWidth, DesktopHeight, DesktopColorDepth);
    }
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

//ThreadLocal HGLRC hTLRC;
TLS_Handle<HGLRC> hTLRC;
static DWORD ActiveTID;

static HGLRC hSharedRC;
typedef std::set<HGLRC> ContextList;
static ContextList context_list; 
static BOOL WindowIniting;
static BOOL TransientContext;

HWND  hWND;
static HDC   hDC;
#if SET_CAPTURE
static HWND  hWndOldCapture;
#endif

static BOOL ramp_stored  = FALSE;
static BOOL mode_changed = FALSE;
static int full_screen = 0;
static int workarea_w;
static int workarea_h;

static HWND testmode_wnd;
#if CREATE_TESTWINDOW
static HWND oldActiveWnd;
static const char wnd_classname[] = "openglide windows";
static WNDCLASS wnd_class;
static ATOM wnd_classreg;
static HWND CreateNewWindow();
static void FreeWindowClass();
#endif

#if HOOK_WNDPROC
struct WNDPROCDATA
{
    HWND    hwnd;
    BOOL    AllowResize;
    WNDPROC WindProcHook;
    WNDPROC OldWndProc;
    LONG_PTR Addr;
};
WNDPROCDATA* WndProcData;
static LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
#endif

BOOL CALLBACK EnumNextWindowsProc_Init(HWND hWnd, LPARAM lParam);

#if SETUP_WINDOWSHOOK
static HHOOK hHookCallWndProc;
static HHOOK hHookCallWndRetProc;
static HHOOK hHookGetMsg;
static HHOOK hHookCBT;
static HWND HookSkipHWND;
inline void SkipWindowsHooks(HWND hwnd) {HookSkipHWND = hwnd;}
void SetupWindowsHooks();
void FreeWindowsHooks();
#endif

void DetectOpenGL()
{
    if(IsWin9x)
    {
        static bool FristTimeTest = true; //only call once

        //init window (testing mode) to fully init glext related values, i.e. OpenGL.MultiTextureTMUs/ShaderEnabled
        //this is because glGetString() only works when a window&context is present.
        //this also added the related config entry to config file
        if (FristTimeTest)
        {
            LOGD(INIT, "first time testing mode for GL extensions.\n");
            int mask = LOG_EnableChannel(INIT, false); //silent
            //OpenGL.WindowWidth = OpenGL.WindowHeight = 1;
            InitWindow(CREATE_WINDOW_TESTINGMODE);
            FinaliseOpenGLWindow();

            LOG_EnableChannel(INIT, !!(mask & INIT));
            LOGD(INIT, "first time testing mode done.\n");

            FristTimeTest = false;
        }
    }
    else
    {
        //for NV cards, TMU for Riva TNT (NV4) is 2.
        //FIXME: theoretically even in XP era there may be a card that only with 1 TMU (ATI and others)
        //need documents to let user set it manually.
        OpenGL.MultiTextureTMUs = CFG_GetInt("glide.TMUs");
    }
}

bool InitialiseOpenGLWindow(FxU wnd, int x, int y, int width, int height)
{
    PIXELFORMATDESCRIPTOR   pfd;
    int                     PixFormat;
    unsigned int            BitsPerPixel;
    HWND                    hwnd = (HWND) wnd;

    bool appfullscreen = (hwnd == NULL) || true; //TODO: banshee config.
    bool testing = (wnd == CREATE_WINDOW_TESTINGMODE);
    if(testing)
    {
#if CREATE_TESTWINDOW
        oldActiveWnd = GetActiveWindow();
        if(!testmode_wnd)
            testmode_wnd = CreateNewWindow();

        if(!testmode_wnd)
            return false;
        hwnd = testmode_wnd;
        //LOGD(INIT|DEFAULT, "testing window created: %p\n", hwnd);
        //ShowWindow(hwnd, SW_HIDE);
#else
        hwnd = NULL;
#endif
    }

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

    SetWindowLong(hwnd, GWL_STYLE, GetWindowLong(hwnd, GWL_STYLE) | WS_CLIPCHILDREN | WS_CLIPSIBLINGS);

    BitsPerPixel = GetDeviceCaps( hDC, BITSPIXEL );

    ZeroMemory( &pfd, sizeof( pfd ) );
    pfd.nSize        = sizeof( pfd );
    pfd.nVersion     = 1;
    pfd.dwFlags      = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType   = PFD_TYPE_RGBA;
    pfd.cColorBits   = BitsPerPixel;
    pfd.cDepthBits   = BitsPerPixel;
    pfd.cAuxBuffers  = 1;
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

#if !OG_SHADER_GAMMA_CORRECTION
    #if 0
    HDC pDC = GetDC( NULL );
    ramp_stored = GetDeviceGammaRamp( pDC, &old_ramp );
    ReleaseDC( NULL, pDC );
    #elif
    ramp_stored = GetDeviceGammaRamp( hDC, &old_ramp );
    #endif
#endif

    InitDesktopResolution();
#if PERSIST_LIBRARY
    static BOOL loadlibrary = FALSE;
    if(!loadlibrary)
    {
        #ifdef GLIDE3
        LoadLibrary("glide3x.dll");
        #else
        LoadLibrary("glide2x.dll");
        #endif
        loadlibrary = TRUE;
    }
#endif
    //some clients unload ICD dlls on focus switch (i.e. window minimize)
    //need hook them everytime
    if(hwnd != testmode_wnd) //hooklibraries can be called for testmode_wnd. it's skipped just to show the first hook message
        HookLibrariies();

    mode_changed = false;
    assert(GetWindowThreadProcessId(hwnd, NULL) == GetCurrentThreadId());

    WNDPROC OldWndProc = (WNDPROC)GetWindowLongPtr(hwnd, GWLP_WNDPROC);

#if HOOK_WNDPROC
    if(!WndProcData)
    {
        WndProcData = (WNDPROCDATA*)VirtualAlloc(NULL, PERSIST_WNDPROC_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        DWORD dummy;
        VirtualProtect(WndProcData, PERSIST_WNDPROC_SIZE, PAGE_EXECUTE_READWRITE, &dummy);
#if PERSIST_WNDPROC
        WndProcData->WindProcHook = (WNDPROC)ALIGN(((FxU)WndProcData + sizeof(WNDPROCDATA)),64);

        //TODO: Try to implement in architecture-independent way
        unsigned char* bytes = (unsigned char*)WndProcData->WindProcHook;
        //abs indrect jmp to [WndProcData->Add]

#if defined(_WIN64) && (defined(_M_AMD64) || defined(__x86_64__))
        *(bytes++) = 0x48; // mov rax, addr
        *(bytes++) = 0xB8;
        *(LONG_PTR*)(bytes) = (LONG_PTR)&WndProcData->Addr;
        bytes += sizeof((LONG_PTR)&WndProcData->Addr);
        *(bytes++) = 0xFF; // jmp [rax]
        *(bytes++) = 0x20;
#elif defined(_WIN32) && !defined(_WIN64) && (defined(__i386__) || defined(_M_IX86))
        *(bytes++) = 0xFF; // jmp [addr]
        *(bytes++) = 0x25;
        *(LONG_PTR*)(bytes) = (LONG_PTR)&WndProcData->Addr;
#else

#error The target architecture is not supported! (Only x86 and x86-64 supported on Windows with PERSIST_WNDPROC)

#endif // _WIN64


#else
        WndProcData->WindProcHook = WndProc;
#endif // PERSIST_WNDPROC
    }

#if PERSIST_WNDPROC
    WndProcData->Addr = (LONG_PTR)WndProc;
#endif

    if( OldWndProc != WndProcData->WindProcHook
        && hwnd != testmode_wnd 
        //&& full_screen != MODE_APP
        )
    {
        LOGD(INIT, "Set wndproc: %p\n", WndProcData->WindProcHook);
        SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)WndProcData->WindProcHook);
        LOGD(INIT, "old wndproc: %p\n", OldWndProc);
        if(WndProcData->hwnd != hwnd)
        {
            WndProcData->OldWndProc = OldWndProc;
            WndProcData->hwnd = hwnd;
            OldWndProc = NULL;
        }
        else
            assert(WndProcData->OldWndProc);
    }
    else
        OldWndProc = NULL;

    //prevent recursion
    //TODO: the client might reset the wndproc chain, dropping the wndproc we already set
    //need to detect whether our wndproc is active.
    if(OldWndProc)
    {
        LOGD(INIT, "restore window proc %p to prevent recursion.\n", OldWndProc);
        SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)OldWndProc);
    }
    WndProcData->AllowResize = FALSE;
#endif

#if SETUP_WINDOWSHOOK
    SetupWindowsHooks();
#endif
#if HOOK_WINDOWSHOOKS
    EnableWindowsHooks(FALSE);
#endif

    //LOGD(INIT, "Window visible: %d, foreground win=%p\n", IsWindowVisible(hwnd), GetForegroundWindow());
    OldWndProc = (WNDPROC)SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);

    if(hwnd != testmode_wnd)
    {
        full_screen = CFG_GetInt("mode.FullScreen");
        if ((full_screen == MODE_DESKTOP || full_screen == MODE_APP && appfullscreen))
        {
            if(full_screen == MODE_DESKTOP) //desktop
            {
                x = y = 0;
                width = OpenGL.DesktopWidth;
                height = OpenGL.DesktopHeight;
                SetWindowLong(hwnd, 
                        GWL_STYLE, 
                        WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS );

                LOGD(INIT, "init full screen size: 0 0 %d %d\n", width, height);
            }
            else //app controlled
            {
                mode_changed = SetScreenMode( width, height );
                x = y = 0;

                SetWindowLong( hwnd, 
                        GWL_STYLE, 
                        WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS );
            }
        }
        else
        {
            RECT workarea = {0};
            #if defined(_MSC_VER)
            SystemParametersInfo(SPI_GETWORKAREA, 0, &workarea, 0);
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
                (GetWindowLong(hwnd, GWL_STYLE)|WS_BORDER|WS_CAPTION|WS_SYSMENU) & (~(WS_SIZEBOX|WS_MAXIMIZEBOX)));
            AdjustWindowRectEx( &rect, 
                                GetWindowLong(hwnd, GWL_STYLE ),
                                GetMenu(hwnd) != NULL,
                                GetWindowLong(hwnd, GWL_EXSTYLE ) );

            width = (rect.right - rect.left);
            height = (rect.bottom - rect.top);
            x = (workarea_w - width)/2;
            y = (workarea_h - height)/2;
            LOGD(INIT, "init window mode pos: %d %d %d %d\n", x, y, width, height);
        }

        RECT rect;
        GetWindowRect(hwnd, &rect);
        LOGD(INIT, "current window pos: %d %d %d %d\n", x, y, rect.right-rect.left, rect.bottom-rect.top);

        //skip re-position for at+tab/wind+d as it is already done, otherwise the hide/show will message mess up the window states
        BOOL inposition = rect.left == x && rect.top == y && (rect.right-rect.left) == width && (rect.bottom-rect.top) == height;
        if(!inposition)
        {
            SetWindowPos(hwnd, NULL, x, y, width, height, 
                SWP_FRAMECHANGED|SWP_NOREDRAW|SWP_NOZORDER);

            //process message to make window changes immediately
            //the OpenGL ICDs will duplicate a rendering window, overlaping the actual client window
            //move all other windows (belonging to this process, visible or not) to the same location
            LOGD(INIT, "reposition background visible windows\n");
            {
                LONG movewindow[5];
                movewindow[0] = (LONG)GetCurrentProcessId();
                POINT p = {rect.left, rect.top};
                ClientToScreen(hwnd, &p);
                movewindow[1] = p.x;
                movewindow[2] = p.y;
                movewindow[3] = rect.right - rect.left;
                movewindow[4] = rect.bottom - rect.top;
                EnumWindows(EnumNextWindowsProc_Init, (LPARAM)movewindow);
            }

            LOGD(INIT, "fix window reposition\n");       
        #if WINOWPOS_FIX_WINE
            ShowWindow(hwnd, SW_HIDE);
            PROCESS_MESSAGES(hwnd); //PROCESS_MESSAGES(NULL) for all windows will cause grSstWinOpen recursion on 3dfxvgl or alt+tab list corruption

            ShowWindow(hwnd, SW_SHOW); //SW_SHOWNORMAL reverse the minimize on FinaliseOpenGLWindow for the same window
            PROCESS_MESSAGES(hwnd);
        #endif
        }
        else
            LOGD(INIT, "window already in position\n");

        LOGD(INIT, "set window z-order\n"); 
        SetWindowLongPtr(hwnd, GWL_EXSTYLE, GetWindowLongPtr(hwnd, GWL_EXSTYLE)&~WS_EX_TOPMOST);
        SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE|SWP_NOSIZE|SWP_FRAMECHANGED);
        UpdateWindow(hwnd);
        SetFocus(hwnd);

#if SET_CAPTURE
        if(GetCapture() != hWND)
            hWndOldCapture = SetCapture(hWND);
        else
            hWndOldCapture = (HWND)-1;
#endif

#if CLIP_CURSOR
        {
            RECT rect;
            GetClientRect(hWND, &rect);
            ClientToScreen(hWND, (LPPOINT)&rect.left);
            ClientToScreen(hWND, (LPPOINT)&rect.right);
            //GetWindowRect(hWND, &rect);
            LOGD(INIT, "ClipCursor: %d %d %d %d\n", rect.left, rect.top, rect.right, rect.bottom);
            //SetCursorPos((rect.left+rect.right)/2, (rect.top+rect.bottom)/2);
            ClipCursor(&rect);
        }
#endif
    } //if(hwnd != testmode_wnd)

    SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)OldWndProc);

#if SETUP_WINDOWSHOOK
    //FIXME: enable hooks after initing window will crash 3dfxvgl on Alt+Tab without holding Alt, or Alt+Tab cycling to client itself
    //or cause grSstWinOpen recursion on WIN+D, (caused by EnumWindows with EnumNextWindowsProc_Init which messed up Alt+Tab list in X11)
    //currently
    //FreeWindowsHooks is called in FinaliseOpenGLWindow which actually disable hooks during the whole time of rendering.
    FreeWindowsHooks();
#endif
#if HOOK_WINDOWSHOOKS
    EnableWindowsHooks(TRUE);
#endif

    if(hwnd != testmode_wnd)
        PROCESS_MESSAGES(NULL); //window not not shown for grSplash unless all messagess are processed

    //create context for window
    WindowIniting = TRUE;
    ENSURE_GLCONTEXT();
    WindowIniting = FALSE;
#if SHARED_CONTEXT
    if (!hSharedRC)
        hSharedRC = hTLRC;
#endif
   
    LOGD(INIT, "InitialiseOpenGLWindow done.\n");
    return true;
}

void FinaliseOpenGLWindow( void)
{
    LOGD(INIT, "FinaliseOpenGLWindow\n");
#if HOOK_WNDPROC
    assert(WndProcData || !hWND);
    //LOGD(INIT, "FinaliseOpenGLWindow hwnd=%p iswindow=%d, proc=%p %p\n", hWND, IsWindow(hWND), GetWindowLongPtr(hWND, GWLP_WNDPROC), WndProcData->WindProcHook);
    if(hWND && IsWindow(hWND) && hWND != testmode_wnd)
    {
        LONG curWndProc = GetWindowLongPtr(hWND, GWLP_WNDPROC);
        if(curWndProc == (LONG_PTR)WndProcData->WindProcHook)
        {
            LOGD(INIT, "restore window proc %p\n", WndProcData->OldWndProc);
            SetWindowLongPtr(hWND, GWLP_WNDPROC, (LONG_PTR)WndProcData->OldWndProc);
            WndProcData->hwnd = NULL;
            WndProcData->OldWndProc = NULL;
        }
        else
            LOGD(INIT, "skip restore window proc: %p, cur=%p\n", WndProcData->OldWndProc, curWndProc);
    }
    else if(WndProcData) //WndProcData always valid except InitialiseOpenGLWindow failed.
    {
        WndProcData->hwnd = NULL;
        WndProcData->OldWndProc = NULL;
    }
    if(WndProcData)
        WndProcData->Addr = (LONG_PTR)WndProcData->OldWndProc;
#endif

    //some client calls grSstWinClose/grSstWinOpen again when losing focus (Alt+Tab)
    //delete this context so that grSstWinClose acts properly 
    DeleteContext();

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

    if(hWND != testmode_wnd)
    {
#if SET_CAPTURE
        if(hWndOldCapture != (HWND)-1)
            SetCapture(hWndOldCapture);
#endif
#if CLIP_CURSOR
        ClipCursor(NULL);
#endif
    }

#if CREATE_TESTWINDOW
    if(hWND == testmode_wnd)
    {
        if(testmode_wnd)
            DestroyWindow(testmode_wnd);
        testmode_wnd = NULL;
        if(oldActiveWnd)
            SetActiveWindow(oldActiveWnd); //restore active window or may crash on some clients
        oldActiveWnd = NULL;
    }
    FreeWindowClass();
#endif

#if SETUP_WINDOWSHOOK
    FreeWindowsHooks();
#endif

    hDC = NULL;
    hWND = NULL;

    LOGD(INIT, "FinaliseOpenGLWindow done\n");
}

void ChangeDesktopResolution(FxU32& w, FxU32& h, int fullscreen)
{
    InitDesktopResolution();

    if(full_screen == MODE_WINDOWED || full_screen == MODE_DESKTOP) //windowed, or force desktop
    {
        //check if client is in window mode (resolution not changed), if yes, don't call ResetScreenMode to avoid screen blink.
        DEVMODE m;
        ZeroMemory(&m, sizeof(m));
        m.dmSize = sizeof(DEVMODE);
        EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &m);
        LONG w = m.dmPelsWidth;
        LONG h = m.dmPelsHeight;
        LONG bpp = m.dmBitsPerPel;
        LOGD(INIT, "current display size %d %d, bpp=%d\n", w, h, bpp);

        if(w != DesktopWidth || h != DesktopHeight || bpp != DesktopColorDepth)
        {
            //save the current display settings incase clients query it later
            SaveCurrentDisplaySettings();
            ResetScreenMode();
        }

        //clients may switch to glide in the middle of running, and before that, ENUM_REGISTRY_SETTINGS may be already altered (occasionally in WINE)
        //try to reset the mode to default
        if(!fullscreen && (DesktopWidth <= Glide.WindowWidth || DesktopHeight <= Glide.WindowHeight))
        {
            LOGD(INIT, "try to reset screen mode.\n");
            ResetScreenMode();
            EnumDisplaySettings(NULL, ENUM_CURRENT_SETTINGS, &m);
            DesktopWidth = m.dmPelsWidth;
            DesktopHeight = m.dmPelsWidth;
            DesktopColorDepth = m.dmBitsPerPel;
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
        SystemParametersInfo(SPI_GETWORKAREA, 0, &workarea, 0); //not working properly for wine (10.0) when mode changed.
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
    ChangeDisplaySettings( NULL, CDS_UPDATEREGISTRY);
}

void SwapBuffers(int swap_interval)
{
    static int last_interval = -1;
    static int enablevsync = CFG_GetInt("render.VSync");
    if(last_interval != swap_interval)
    {
        if(p_wglSwapIntervalEXT && enablevsync)
        {
            LOGM(INIT, "wglSwapIntervalEXT: %d\n", max(1,swap_interval));
            p_wglSwapIntervalEXT(max(1,swap_interval));
        }
        last_interval = swap_interval;
    }
    SwapBuffers(hDC);
}

void* GetContext()
{

#if !HOOK_WNDPROC || 1  //still needs this for some clients to keep to window style (caption/borders)
    //i.e. NFS2SE use ddraw fullscreen instead of ChangeDisplaySettings.
    //client may resize window after grSstWinOpen, check it
    if ((full_screen == MODE_WINDOWED || full_screen == MODE_DESKTOP) && IsWindow(hWND) && !IsIconic(hWND) && !WindowIniting)
    {
        static unsigned int tick = 0;
        static unsigned int lasttick = 0;
        tick = GetTickCount();
        if (tick - lasttick >= 100) //no need to check every frame. and don't care about overflow
        {
            //LOGD(INIT, "full_screen=%d\n", full_screen);
            RECT rect;
            GetClientRect(hWND, &rect);
            RECT wrect;
            GetWindowRect(hWND, &wrect);

            if (full_screen == 2)
            {
                if (wrect.left != 0 || wrect.top != 0 || wrect.right != (int)OpenGL.DesktopWidth || wrect.bottom != (int)OpenGL.DesktopHeight)
                {
                    SetWindowPos(hWND, HWND_TOP, 0, 0, OpenGL.DesktopWidth, OpenGL.DesktopHeight, SWP_ASYNCWINDOWPOS | SWP_NOSENDCHANGING | SWP_FRAMECHANGED);
                    LOGD(INIT, "Set desktop %d %d %d %d\n", 0, 0, OpenGL.DesktopWidth, OpenGL.DesktopHeight);
                }
            }
            else
            {
                int x = (workarea_w - (wrect.right - wrect.left)) / 2;
                int y = (workarea_h - (wrect.bottom - wrect.top)) / 2;
                //LOGD(INIT, "%d %d %d %d : %d %d %d %d, %d %d\n", wrect.left, wrect.top, 
                //    rect.right-rect.left, rect.bottom-rect.top,
                //    x, y, OpenGL.WindowWidth, OpenGL.WindowHeight, workarea_w, workarea_h);

                if (wrect.left != x || wrect.top != y
                    || rect.right - rect.left != OpenGL.WindowWidth || rect.bottom - rect.top != OpenGL.WindowHeight
                    //|| (GetWindowLongPtr(hWND, GWL_STYLE)&(WS_BORDER|WS_CAPTION)) != (WS_BORDER|WS_CAPTION) 
                    )
                {
                    SetWindowLongPtr(hWND, GWL_STYLE,
                        (GetWindowLongPtr(hWND, GWL_STYLE) | WS_BORDER | WS_OVERLAPPEDWINDOW) & (~(WS_SIZEBOX | WS_MAXIMIZEBOX | WS_MINIMIZEBOX)));
                    rect.left = 0;
                    rect.right = OpenGL.WindowWidth;
                    rect.top = 0;
                    rect.bottom = OpenGL.WindowHeight;
                    AdjustWindowRectEx(&rect,
                        GetWindowLong(hWND, GWL_STYLE),
                        GetMenu(hWND) != NULL,
                        GetWindowLong(hWND, GWL_EXSTYLE));

                    int w = rect.right - rect.left;
                    int h = rect.bottom - rect.top;
                    x = (workarea_w - w) / 2;
                    y = (workarea_h - h) / 2;
                    SetWindowPos(hWND, NULL, x, y, w, h, SWP_ASYNCWINDOWPOS | SWP_NOSENDCHANGING | SWP_FRAMECHANGED | SWP_NOZORDER);
                    //Note: windows size & pos may not changed, but the client area may change due to style change.
                    LOGD(INIT, "Move window %d %d %d %d => %d %d %d %d\n", wrect.left, wrect.top,
                        wrect.right - wrect.left, wrect.bottom - wrect.top, x, y, w, h);
                }
            }
            lasttick = tick;
        }
    }
#endif

    HGLRC hrc = (HGLRC)hTLRC;
    DWORD tid;

    if(hrc && ((tid = GetCurrentThreadId()) != ActiveTID))
    {
        ActiveTID = tid;
        InitOpenGL(); //sync glide states on threads switch
    }
    return (void*)hrc;
}

void* CreateContext()
{
    if(hWND == NULL || hDC == NULL)
    {
        LOGE(INIT, "Create context without HWND and HDC.\n");
        return 0;
    }

    HGLRC hrc = wglCreateContext( hDC );

    if(hrc == NULL)
    {
        MessageBox(hWND, "wglCreateContext failed", "error", MB_OK);
        exit (1);
    }

    //NOTE: OGLGetProcAddress needs a context, 
    //we create a normal context, make it current, then get proc addr, and create another debug context,
    //and delete the initial context
    BOOL debugOGL = CFG_GetInt("debug.debugOpenGL") && GLExt._GL_ARB_debug_output;
    if(debugOGL || (SHARED_CONTEXT && hSharedRC)) //GLExt._GL_ARB_debug_output will be inited after initial testing mode
    {
        HGLRC newrc = NULL;
        if(debugOGL)
            LOGD(INIT, "create debug GL context.\n");

        TransientContext = TRUE;
        hTLRC = hrc;
        MakeCurrent();
        TransientContext = FALSE;
        
        if(!p_wglCreateContextAttribsARB)
            p_wglCreateContextAttribsARB = (PFNWGLCREATECONTEXTATTRIBSARB)OGLGetProcAddress("wglCreateContextAttribsARB");

        if(p_wglCreateContextAttribsARB)
        {
            GLint attribs[] = {WGL_CONTEXT_FLAGS_ARB, WGL_CONTEXT_DEBUG_BIT_ARB, 0, 0};
            if(!debugOGL) attribs[0] = attribs[1] = 0;
            newrc = p_wglCreateContextAttribsARB(hDC, hSharedRC, attribs);
        }
        else
            LOGE(INIT, "wglCreateContextAttribsARB does not exist.\n");
        
        if(!newrc)
        {
            LOGE(INIT, "wglCreateContextAttribsARB failed.\n");
        }
        else
        {
            LOGD(INIT, "deleting temporary context: ");
            DeleteContext();
            hrc = newrc;
            if(debugOGL)
                LOGD(INIT, "debug context created.\n");
        }
    }
    context_list.insert(hrc);
    LOGD(INIT, "context %p created for tid: %x, total contexts: %u\n", hrc, GetCurrentThreadId(), context_list.size());

    hTLRC = hrc;
    //MakeCurrent(); //do it in ENSURE_GLCONTEXT, which is more readable.
    return (void*)hrc;
}

void DeleteContext()
{
    if(hTLRC == NULL)
        return;
    context_list.erase(hTLRC);

#if SHARED_CONTEXT
    if(hSharedRC == hTLRC)
    {
        LOGD(INIT, "clear shared context %p, ", hSharedRC);
        hSharedRC = context_list.size() ? *context_list.begin() : NULL; //all contexts are shared, any one is OK.
        LOGD(INIT, "new shared context %p\n", hSharedRC);
    }
#endif

    if(wglGetCurrentContext() == hTLRC)
    {
        wglMakeCurrent(NULL, NULL);
    }
    if( wglDeleteContext(hTLRC) )
    {
        LOGD(INIT, "delete context %p for tid: %x, total context left: %u\n", (HGLRC)hTLRC, GetCurrentThreadId(), context_list.size());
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

        LOGD(INIT, "delete context %p from tid: %x, total context left: %u\n", hGLRC, GetCurrentThreadId(), context_list.size());
        wglDeleteContext(hGLRC);

        if(hTLRC == hGLRC)
            hTLRC = NULL;

#if SHARED_CONTEXT
        if(hSharedRC == hGLRC)
        {
            LOGD(INIT, "clear shared context %p, ", hSharedRC);
            hSharedRC = context_list.size() ? *context_list.begin() : NULL; //all contexts are shared, any one is OK.
            LOGD(INIT, "new shared context %p\n", hSharedRC);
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
        BOOL oldWndProcValid = TRUE;
        MEMORY_BASIC_INFORMATION mbi;
        if(WndProcData->OldWndProc && VirtualQueryEx(GetCurrentProcess(), (LPVOID)WndProcData->OldWndProc, &mbi, sizeof(mbi)))
            oldWndProcValid = (mbi.State == MEM_COMMIT);

        if(!oldWndProcValid || !WndProcData->hwnd 
            || (IsWindow(WndProcData->hwnd) && GetWindowLongPtr(WndProcData->hwnd, GWLP_WNDPROC) == (LONG_PTR)WndProcData->WindProcHook))
        {
            if(WndProcData->hwnd && IsWindow(WndProcData->hwnd))
                SetWindowLongPtr(WndProcData->hwnd, GWLP_WNDPROC, (LONG_PTR)WndProcData->OldWndProc);
            LOGD(INIT, "free windproc data\n");
            VirtualFree(WndProcData, 0, MEM_RELEASE);
            WndProcData = NULL;
        }
        else
        {
            LOGD(INIT, "keep windproc data\n");
            WndProcData->Addr = (LONG_PTR)WndProcData->OldWndProc;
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

    if( mode_changed )
    {
        ResetScreenMode( );
    }

    return count;
}

FxBool MakeCurrent()
{
    HGLRC hrc = hTLRC;
    if(hrc == NULL || hDC == NULL)
    {
        LOGE(INIT, "MakeCurrent with current context/HDC NULL.\n");
        Sleep_millisec(50); //save some CPU if frequently called
        return FXFALSE;
    }
    //if(wglGetCurrentContext() == hrc)
    //    return FXTRUE;

    LOGD(OPENGL_DEBUG|INIT, "make current tid=%x: %p: ", GetCurrentThreadId(), hrc);

    SetLastError(NO_ERROR);
    FxBool result = wglMakeCurrent(hDC, hrc);
    if( !result )
    {
        char error[64];
        snprintf(error, sizeof(error)-1, "error %lx", GetLastError());
        LOGE(INIT, "wglMakeCurrent failed. %s\n", error);

        #if 1
        MessageBox(hWND, "wglMakeCurrent failed\n", error, MB_OK);
        exit (1);
        #endif
    }
    LOGD(OPENGL_DEBUG|INIT, "success.\n");

    ActiveTID = GetCurrentThreadId();
    if(!TransientContext && !WindowIniting)
    {
        InitOpenGL(); //sync glide states to GL
    }

    return result;
}

#if CREATE_TESTWINDOW
static HWND CreateNewWindow()
{
    if(!wnd_classreg)
    {
        wnd_class.style = CS_OWNDC;
        wnd_class.lpfnWndProc = DefWindowProc;
        wnd_class.hInstance = GetModuleHandle(NULL);
        wnd_class.lpszClassName = wnd_classname;
        wnd_classreg = RegisterClass(&wnd_class);
    }
    if(!wnd_classreg)
        return NULL;
    
    HWND hwnd = CreateWindowEx(
        WS_EX_TOOLWINDOW,                          // Optional window styles
        wnd_classname,             // Window class name
        "OpenGlide",                    // Window title
        WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN|WS_CLIPSIBLINGS,            // Window style
        0, 0,   // X, Y position
        1, 1,                           // Width, Height
        NULL,                           // Parent window handle
        NULL,                           // Menu handle
        wnd_class.hInstance,         // Instance handle
        NULL                            // Additional application data
    );

    return hwnd;
}

static void FreeWindowClass()
{
    if(wnd_classreg)
        UnregisterClass(wnd_classname, wnd_class.hInstance);
    wnd_classreg = 0;
}
#endif

#if HOOK_WNDPROC

static LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    BOOL chain = TRUE;
    LRESULT ret;

    WNDPROC oldwndproc = WndProcData->OldWndProc;
    WNDPROC curproc = (WNDPROC)GetWindowLongPtr(hwnd, GWLP_WNDPROC);
    //LOGD(INIT, "WndProc cur=%p set=%p old=%p def=%p msg %x wparm=%p lparam=%p\n", curproc, WndProcData->WindProcHook, oldwndproc, DefWindowProc, uMsg, wParam, lParam);

    if(uMsg == WM_WINDOWPOSCHANGING)
    {
        WINDOWPOS* wps = (WINDOWPOS*)lParam;
        LOGD(INIT, "WM_WINDOWPOSCHANGING %d, flags=%x\n", WndProcData->AllowResize, wps->flags);
        if(WndProcData->AllowResize)
        {
        }
        else
        {
            wps->flags |= SWP_NOMOVE | SWP_NOSIZE;
            if(wps->hwndInsertAfter == HWND_TOPMOST)
                wps->hwndInsertAfter = HWND_TOP;
            //CallWindowProc(oldwndproc, hwnd, uMsg, wParam, lParam);
            ret = 0;
            chain = FALSE;
        }
    }
    #if 0 //dont do anything, wait for grSstWinClose
    else if(uMsg == WM_CLOSE)
    {
        //LOGD(INIT, "WM_CLOSE\n");
        ret = CallWindowProc(oldwndproc, hwnd, uMsg, wParam, lParam);
        if(curproc == WndProcData->WindProcHook)
        {
            LOGD(INIT, "restore window proc %p on WM_CLOSE\n", oldwndproc);
            SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)oldwndproc);
            WndProcData->Addr = (LONG_PTR)WndProcData->OldWndProc;
            WndProcData->hwnd = NULL;
            WndProcData->OldWndProc = NULL;
        }
        chain = FALSE;
    }
    else if(uMsg == WM_SHOWWINDOW)
    {
        LOGD(INIT, "WM_SHOWWINDOW %d\n", wParam);

        ret = CallWindowProc(oldwndproc, hwnd, uMsg, wParam, lParam);
        if(oldwndproc != DefWindowProc && !wParam 
            && curproc == WndProcData->WindProcHook
        )
        {
            LOGD(INIT, "restore window proc %p on WM_SHOWWINDOW\n", oldwndproc);
            SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)oldwndproc);
            WndProcData->Addr = (LONG_PTR)WndProcData->OldWndProc;
            WndProcData->hwnd = NULL;
            WndProcData->OldWndProc = NULL;
        }
        chain = FALSE;
    }
    #endif
    //some clients doesn't handle WM_PAINT, it cause the system to keep sending WM_PAINT,
    //so that PROCESS_MESSAGES() got stuck for long. 
    //here we just validate the rect by calling BeginPaint/EndPaint to avoid that.
    else if(uMsg == WM_PAINT)
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        ret = 0;
        chain = FALSE;
        //SendMessage(hwnd, WM_NCPAINT, 0, 0);
        CallWindowProc(DefWindowProc, hwnd, WM_NCPAINT, 0, 0); //fix black NC area (caption etc.)
    }
    else if(uMsg == WM_DESTROY)
    {
        LOGD(INIT, "reset window proc %p on WM_DESTROY wndprocdata=%p\n", oldwndproc, WndProcData);
        if(WndProcData)
        {
            WndProcData->Addr = (LONG_PTR)WndProcData->OldWndProc;
            WndProcData->hwnd = NULL;
            WndProcData->OldWndProc = NULL;
        }
    }

    if(chain)
        ret = CallWindowProc(oldwndproc, hwnd, uMsg, wParam, lParam);
    return ret;
}

#endif //HOOK_WNDPROC

BOOL CALLBACK EnumNextWindowsProc_Init(HWND hWnd, LPARAM lParam)
{
    if(hWND == hWnd)
        return TRUE; //continue enum
    
    LONG* pid_x_y_w_h = (LONG*)lParam;
    DWORD pid = 0;
    GetWindowThreadProcessId(hWnd, &pid);
    if (pid != (DWORD)pid_x_y_w_h[0])
        return TRUE; //continue enum

    BOOL visible = IsWindowVisible(hWnd);
    BOOL iconic = IsIconic(hWnd);
    //X11 wm may auto activate a full screen window, which will corrupt the OpenGL ICD states.
    BOOL fs = full_screen || (pid_x_y_w_h[3] == DesktopWidth && pid_x_y_w_h[4] == DesktopHeight);

    if(visible)
    {
        //LONG oldproc = SetWindowLong(hWnd, GWL_WNDPROC, (LONG)DefWindowProc);
        LONG_PTR oldproc = SetWindowLongPtr(hWnd, GWLP_WNDPROC, (LONG_PTR)DefWindowProc);

        #if SETUP_WINDOWSHOOK
        SkipWindowsHooks(hWnd);
        #endif

        if(!fs)
        {
            LOGD(INIT, "move window %p\n", hWnd);
            SetWindowPos(hWnd, HWND_BOTTOM, pid_x_y_w_h[1], pid_x_y_w_h[2], pid_x_y_w_h[3], pid_x_y_w_h[4], SWP_NOACTIVATE|SWP_NOSENDCHANGING|SWP_NOREDRAW);

            //this will mess up 3dfxvgl's window sates if using PROCESS_MESSAGES(NULL), the window here hide&show will be activated and cause recursion
            #if WINOWPOS_FIX_WINE && 0
            if(!iconic)
            {
                ShowWindow(hWnd, SW_HIDE);
                ShowWindow(hWnd, SW_SHOWNOACTIVATE);
                //PROCESS_MESSAGES(hWnd);
            }
            #endif
        }
        else
            SetWindowPos(hWnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOACTIVATE|SWP_NOSENDCHANGING|SWP_NOREDRAW|SWP_NOSIZE|SWP_NOSIZE);

        SetWindowLongPtr(hWnd, GWLP_WNDPROC, oldproc);
    }
    return TRUE; //continue enum
}

#if SETUP_WINDOWSHOOK

static inline LRESULT CallNextHook(int nCode, WPARAM wParam, LPARAM lParam, HWND hwnd, UINT msg, LPARAM msg_lparam)
{
    if(hwnd == HookSkipHWND || hwnd == hWND)
    {
        //LOGD(INIT, "HOOK Skip msg=%x\n", msg);
        return 0;
    }
    //LOGD(INIT, "HOOK CallNextHookEx\n");
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}

static LRESULT CALLBACK CallWndProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if(nCode < 0 ) return CallNextHookEx(hHookCallWndProc, nCode, wParam, lParam);
    CWPSTRUCT* cwp = (CWPSTRUCT*)lParam;
    //LOGD(INIT, "HOOK CallWndProc %p msg=%x\n", cwp->hwnd, cwp->message);
    return CallNextHook(nCode, wParam, lParam, cwp->hwnd, cwp->message, cwp->lParam);
}

static LRESULT CALLBACK CallWndRetProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if(nCode < 0 ) return CallNextHookEx(hHookCallWndRetProc, nCode, wParam, lParam);

    CWPRETSTRUCT* cwpret = (CWPRETSTRUCT*)lParam;
    //LOGD(INIT, "HOOK CallWndRetProc %p msg=%x\n", cwpret->hwnd, cwpret->message);

    return CallNextHook(nCode, wParam, lParam, cwpret->hwnd, cwpret->message, cwpret->lParam);
}

static LRESULT CALLBACK GetMsgProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if(nCode < 0 ) return CallNextHookEx(hHookGetMsg, nCode, wParam, lParam);

    MSG* msg = (MSG*)lParam;
    //LOGD(INIT, "HOOK GetMsgProc %p msg=%x\n", msg->hwnd, msg->message);

    return CallNextHook(nCode, wParam, lParam, msg->hwnd, msg->message, msg->lParam);
}

static LRESULT CALLBACK CBTProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    return 0;
}

void SetupWindowsHooks()
{
    FreeWindowsHooks();

    assert(hHookCallWndProc == NULL);
    assert(hHookCallWndRetProc == NULL);
    assert(hHookGetMsg == NULL);
    assert(hHookCBT == NULL);

    DWORD tid = GetCurrentThreadId();
    hHookCallWndProc = SetWindowsHookExA(WH_CALLWNDPROC, &CallWndProc, NULL, tid);
    hHookCallWndRetProc = SetWindowsHookExA(WH_CALLWNDPROCRET, &CallWndRetProc, NULL, tid);
    hHookGetMsg = SetWindowsHookExA(WH_CALLWNDPROC, &GetMsgProc, NULL, tid);
    hHookCBT = SetWindowsHookExA(WH_CBT, &CBTProc, NULL, tid);

    assert(hHookCallWndProc != NULL);
    assert(hHookCallWndRetProc != NULL);
    assert(hHookGetMsg != NULL);
    assert(hHookCBT != NULL);
}

void FreeWindowsHooks()
{
    if(hHookCallWndProc)
    {
        UnhookWindowsHookEx(hHookCallWndProc);
        hHookCallWndProc = NULL;
    }

    if(hHookCallWndRetProc)
    {
        UnhookWindowsHookEx(hHookCallWndRetProc);
        hHookCallWndRetProc = NULL;
    }

    if(hHookGetMsg)
    {
        UnhookWindowsHookEx(hHookGetMsg);
        hHookGetMsg = NULL;
    }

    if(hHookCBT)
    {
        UnhookWindowsHookEx(hHookCBT);
        hHookCBT = NULL;
    }
}
#endif


#endif // !C_USE_SDL && WIN32
