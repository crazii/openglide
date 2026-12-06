//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*     Windows specific functions for library initialisation
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originally made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************
#ifdef WIN32

#include "OpenGlide.h"
#include <winuser.h>
#include <tlhelp32.h>
#include <sys/stat.h>
#include <string.h>
#include "win32_config.h"

#define HOOK_CDS 1
#define HOOK_EDS 1

//#define HOOK_LOG DEFAULT
#define HOOK_LOG 0

#ifdef GLIDE3
	const char glide_dllname[] = "glide3x.dll"; 
#else
	const char glide_dllname[] = "glide2x.dll";
#endif

struct HookTab
{
    const char* library;
    const char* function;
    FARPROC* old;
    FARPROC hook;
    int hookcount;
};

typedef LONG (WINAPI *PFN_CHANGEDISPLAYSETTINGSA)(DEVMODEA *lpDevMode, DWORD dwFlags);
typedef LONG (WINAPI *PFN_CHANGEDISPLAYSETTINGSW)(DEVMODEW *lpDevMode, DWORD dwFlags);
typedef BOOL (WINAPI *PFN_ENUMDISPLAYSETTINGSA)(const char* lpszDeviceName, DWORD iModeNum, DEVMODEA *lpDevMode);
typedef BOOL (WINAPI *PFN_ENUMDISPLAYSETTINGSW)(const wchar_t* lpszDeviceName, DWORD iModeNum, DEVMODEW *lpDevMode);
typedef BOOL (WINAPI *PFN_GETCLIENTRECT)(HWND hWnd, LPRECT lpRect); //half-life will use window client rect to render window coordinate vertices, hack it.

typedef BOOL (WINAPI* PFN_CLIENTTOSCREEN)(HWND hWnd, LPPOINT lpPoint);
typedef BOOL (WINAPI* PFN_GETWINDOWRECT)(HWND hWnd, LPRECT lpRect);

typedef BOOL (WINAPI* PFN_CLIPCURSOR)(const RECT *lpRect);

typedef int (WINAPI* PFN_GETSYSTEMMETRICS)(int nIndex);
typedef int (WINAPI* PFN_GETDEVICECAPS)(HDC, int);
typedef int (WINAPI* PFN_DESCRIBEPIXELFORMAT)(HDC, int, UINT, LPPIXELFORMATDESCRIPTOR);

static PFN_CHANGEDISPLAYSETTINGSA pfnCDSA;
static PFN_CHANGEDISPLAYSETTINGSW pfnCDSW;
static PFN_ENUMDISPLAYSETTINGSA pfnEDSA;
static PFN_ENUMDISPLAYSETTINGSW pfnEDSW;
static PFN_GETCLIENTRECT pfnGetClientRect;
static PFN_CLIENTTOSCREEN pfnClientToScreen;
static PFN_GETWINDOWRECT pfnGetWindowRect;
static PFN_CLIPCURSOR pfnClipCursor;
static PFN_GETSYSTEMMETRICS pfnGetSystemMetrics;
static PFN_GETDEVICECAPS pfnGetDeviceCaps;
static PFN_DESCRIBEPIXELFORMAT pfnDescribePixelFormat;

static DEVMODEW currentModeW;
static DEVMODEA currentModeA;
static BOOL currentModeAValid;
static BOOL currentModeWValid;

static LONG WINAPI _ChangeDisplaySettingsA(DEVMODEA *lpDevMode, DWORD dwFlags)
{
    static bool app_controlled = (CFG_GetInt("mode.FullScreen") == MODE_APP);
    LOGD(HOOK_LOG, "CDS called %x %x app=%d, lpfn=%p.\n", lpDevMode, dwFlags, app_controlled, pfnCDSA);
    if(!app_controlled)
    {
        if (!pfnEDSA)
        {
            HMODULE huser32 = GetModuleHandle("user32.dll");
            if (huser32)
                pfnEDSA = (PFN_ENUMDISPLAYSETTINGSA)GetProcAddress(huser32, "EnumDisplaySettingsA");
        }

        if(lpDevMode != NULL)
        {
            memset(&currentModeA, 0, sizeof(currentModeA));
            currentModeA.dmSize = sizeof(currentModeA);
            if (pfnEDSA)
                pfnEDSA(NULL, ENUM_REGISTRY_SETTINGS, &currentModeA);                

            //currentModeA = *lpDevMode; //don't convert currentModeA to currentModeW, clients are not likely to use 2 versions at the same time.
            currentModeA.dmPelsWidth = lpDevMode->dmPelsWidth;
            currentModeA.dmPelsHeight = lpDevMode->dmPelsHeight;
            currentModeA.dmBitsPerPel = lpDevMode->dmBitsPerPel;
        }
        else
        {
            if(pfnEDSA)
                pfnEDSA(NULL, ENUM_REGISTRY_SETTINGS, &currentModeA);
        }
        currentModeAValid = TRUE;
        return DISP_CHANGE_SUCCESSFUL;
    }
    else
        return pfnCDSA(lpDevMode, dwFlags);
}

static void InitEnumDisplaySettingsW()
{
    if(!pfnEDSW)
    {
        HMODULE module = IsWin9x ? GetModuleHandle("unicows.dll") : GetModuleHandle("user32.dll");
        if(module)
            pfnEDSW = (PFN_ENUMDISPLAYSETTINGSW)GetProcAddress(module, "EnumDisplaySettingsW");
    }
}

static LONG WINAPI _ChangeDisplaySettingsW(DEVMODEW *lpDevMode, DWORD dwFlags)
{
    static bool app_controlled = (CFG_GetInt("mode.FullScreen") == MODE_APP);
    if(!app_controlled)
    {
        if(lpDevMode != NULL)
            currentModeW = *lpDevMode;
        else
        {
            InitEnumDisplaySettingsW();
            if(!pfnEDSW)
                return DISP_CHANGE_FAILED;
            pfnEDSW(NULL, ENUM_CURRENT_SETTINGS, &currentModeW);
        }
        currentModeWValid = TRUE;
        return DISP_CHANGE_SUCCESSFUL;
    }
    else
        return pfnCDSW(lpDevMode, dwFlags);
}

static BOOL WINAPI _EnumDisplaySettingsA(const char* lpszDeviceName, DWORD iModeNum, DEVMODEA *lpDevMode)
{
    LOGD(HOOK_LOG, "EDSA called %s %x %d lpfn=%p.\n", lpszDeviceName, lpDevMode, iModeNum, pfnCDSA);
    if(iModeNum == ENUM_CURRENT_SETTINGS)
    {
        if(!currentModeAValid)
        {
            if (!pfnEDSA)
            {
                HMODULE huser32 = GetModuleHandle("user32.dll");
                if(huser32)
                    pfnEDSA = (PFN_ENUMDISPLAYSETTINGSA)GetProcAddress(huser32, "EnumDisplaySettingsA");
            }
            if(pfnEDSA)
                pfnEDSA(NULL, ENUM_CURRENT_SETTINGS, &currentModeA);
            currentModeAValid = TRUE;
        }
        //*lpDevMode = currentModeA;
        memcpy(lpDevMode, &currentModeA, lpDevMode->dmSize);
        return TRUE;
    }
    else
        return pfnEDSA(lpszDeviceName, iModeNum, lpDevMode);
}
static BOOL WINAPI _EnumDisplaySettingsW(const wchar_t* lpszDeviceName, DWORD iModeNum, DEVMODEW *lpDevMode)
{
    if(iModeNum == ENUM_CURRENT_SETTINGS)
    {
        if(!currentModeWValid)
        {
            InitEnumDisplaySettingsW();
            if(!pfnEDSW)
                return FALSE;
            pfnEDSW(NULL, ENUM_CURRENT_SETTINGS, &currentModeW);
            currentModeWValid = TRUE;
        }
        *lpDevMode = currentModeW;
        return TRUE;
    }
    else
        return pfnEDSW(lpszDeviceName, iModeNum, lpDevMode);
}

static BOOL WINAPI _GetClientRect(HWND hwnd, RECT* rect)
{
    LOGD(HOOK_LOG, "GetClientRect: hwnd=%p, gethwnd()=%p, lpfn=%p\n", hwnd, GetHWND(), pfnGetClientRect);
    if(hwnd == GetHWND())
    {
        rect->left = 0;
        rect->top = 0;
        rect->right = Glide.WindowWidth;
        rect->bottom = Glide.WindowHeight;
        return TRUE;
    }
    else
        return pfnGetClientRect(hwnd, rect);
}

static BOOL WINAPI _ClientToScreen(HWND hwnd, LPPOINT lpPoint)
{
    LOGD(HOOK_LOG, "ClientToScreen: hwnd=%p, gethwnd()=%p\n", hwnd, GetHWND());
    //if(hwnd == GetHWND())
    if(GetHWND()) //3dfxvgl.dll created another window?
    {
        return TRUE;
    }
    else
        return pfnClientToScreen(hwnd, lpPoint);
}

static BOOL WINAPI _GetWindowRect(HWND hwnd, LPRECT lpRect)
{
    LOGD(HOOK_LOG, "GetWindowRect: hwnd=%p, gethwnd()=%p\n", hwnd, GetHWND());
    //if(hwnd == GetHWND())
    if(GetHWND())
    {
        lpRect->left = 0;
        lpRect->top = 0;
        lpRect->right = Glide.WindowWidth;
        lpRect->bottom = Glide.WindowHeight;
        return TRUE;
    }
    else
        return pfnGetWindowRect(hwnd, lpRect);
}

static BOOL WINAPI _ClipCursor(LPRECT rect)
{
    return TRUE;
}

static int WINAPI _GetSystemMetrics(int index)
{
    LOGD(HOOK_LOG, "GetSystemMetrics: index=%d, gethwnd()=%p\n", index, GetHWND());

    if((index == SM_CXSCREEN || index == SM_CYSCREEN) && GetHWND())
        return ( (index==SM_CXSCREEN) ? Glide.WindowWidth : Glide.WindowHeight);
    return pfnGetSystemMetrics(index);
}

static int WINAPI _GetDeviceCaps(HDC hdc, int index)
{
    LOGD(HOOK_LOG, "GetDeviceCaps: hdc=%p index=%d\n", hdc, index);
    return index == BITSPIXEL ? 16 : pfnGetDeviceCaps(hdc, index);
}

static int _DescribePixelFormat(HDC hdc, int iPixelFormat, UINT nBytes, LPPIXELFORMATDESCRIPTOR ppfd)
{
    LOGD(HOOK_LOG, "DescribePixelFormat: hdc=%p i=%d\n", hdc, iPixelFormat);

    int ret = pfnDescribePixelFormat(hdc, iPixelFormat, nBytes, ppfd);
    if(ret != 0)
    {
        ppfd->cColorBits = 16;
        ppfd->cRedBits = 5;
        ppfd->cRedShift = 11;
        ppfd->cGreenBits = 6;
        ppfd->cGreenShift = 5;
        ppfd->cBlueBits = 5;
        ppfd->cBlueShift = 0;
        ppfd->cAlphaBits = ppfd->cAlphaShift = 0;
        ppfd->cDepthBits = 16;
    }
    return ret;
}

static int Hook_LocalLibrary(HMODULE hModule, const char* library, const char* function, FARPROC oldfunc, FARPROC newfunc)
{       
	PIMAGE_DOS_HEADER MZHeader = (PIMAGE_DOS_HEADER)hModule;
	PIMAGE_NT_HEADERS NTHeader = (PIMAGE_NT_HEADERS)((LONG_PTR)MZHeader + MZHeader->e_lfanew);

	IMAGE_DATA_DIRECTORY idd = NTHeader->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
	PIMAGE_IMPORT_DESCRIPTOR iid = (PIMAGE_IMPORT_DESCRIPTOR)((LONG_PTR)hModule + idd.VirtualAddress);

    int n = 0;
    char buff[4096];

	while (iid->Name)
	{
        const char* name = (const char*)((LONG_PTR)MZHeader + iid->Name);

        //check if name is valid address
        {
			MEMORY_BASIC_INFORMATION mbi;
			VirtualQuery(name, &mbi, sizeof(MEMORY_BASIC_INFORMATION));
            if(mbi.State != MEM_COMMIT)
            {
                ++iid;
                continue;
            }
        }

        if(strcasecmp(name, library) != 0)
        {
            ++iid;
            continue;
        }

		PIMAGE_THUNK_DATA oriThunk = (PIMAGE_THUNK_DATA)((LONG_PTR)MZHeader + iid->OriginalFirstThunk);
		PIMAGE_THUNK_DATA Thunk = (PIMAGE_THUNK_DATA)((LONG_PTR)MZHeader + iid->FirstThunk);

		while (oriThunk->u1.AddressOfData != 0)
		{
			if (oriThunk->u1.Ordinal & IMAGE_ORDINAL_FLAG)
			{
				Thunk++;
				oriThunk++;
				continue;
			}

			const PIMAGE_IMPORT_BY_NAME imp = (PIMAGE_IMPORT_BY_NAME)((DWORD_PTR)MZHeader + (DWORD_PTR)oriThunk->u1.AddressOfData);

#if defined(_MSC_VER) && _MSC_VER <= 1200
			if (Thunk->u1.Function == (ULONG*)oldfunc)
#else
			if (Thunk->u1.Function == (ULONG_PTR)oldfunc)
#endif
            //if (stricmp((const char*)imp->Name, name) == 0)
			{
                //LOGD(INIT, "FN=%s, addr=%p,%p\n", imp->Name, Thunk->u1.Function, oldfunc);

				MEMORY_BASIC_INFORMATION mbi;

				VirtualQuery(Thunk, &mbi, sizeof(MEMORY_BASIC_INFORMATION));
				if (!VirtualProtect(mbi.BaseAddress, mbi.RegionSize, PAGE_READWRITE, &mbi.Protect))
                {
                    LOGD(HOOK_LOG, "VirtualProtect failed.\n");
                }

				void* oriFunc = (void*)Thunk->u1.Function;
#if defined(_MSC_VER) && _MSC_VER <= 1200
				Thunk->u1.Function = (ULONG*)newfunc;
#else
				Thunk->u1.Function = (ULONG_PTR)newfunc;
#endif

                ULONG dwDummy = 0;
				if (VirtualProtect(mbi.BaseAddress, mbi.RegionSize, mbi.Protect, &dwDummy))
                {
                    GetModuleFileName(hModule, buff, sizeof(buff));
                    LOGD(INIT, "%s: %s hooked.\n", buff, function);
					++n;
                }
                else
                    LOGD(HOOK_LOG, "VirtualProtect failed.\n");
			}

			Thunk++;
			oriThunk++;
		}

		iid++;
	}
	return n;
}


#if HOOK_WINDOWSHOOKS

struct WindowsHook
{
    int idHook;
    HOOKPROC lpfn;
    HINSTANCE hModule;
    DWORD dwThreadId;
    HHOOK hhook;
    BOOL enabled;
};

struct WindowsHookList
{
#define CAP 512
    int count;
    BOOL enabled;
    WindowsHook list[CAP];
    WindowsHook& operator[](int index) {return list[index];}
    int size() const {return count;}
    void push_back(const WindowsHook& h) {assert(count+1 < CAP); list[count] = h; list[count].hhook = NULL; ++count;}
#undef CAP
};

static WindowsHookList WindowsHooks;

typedef HHOOK (WINAPI* PFN_SETWINDOWSHOOKEXA)(int idHook, HOOKPROC lpfn, HINSTANCE hmod, DWORD dwThreadId);
typedef BOOL (WINAPI* PFN_UNHOOKWINDOWSHOOKEX)(HHOOK hhk);
static PFN_SETWINDOWSHOOKEXA pfnSetWindowsHookExA;
static PFN_UNHOOKWINDOWSHOOKEX pfnUnhookWindowsHookEx;

static HHOOK WINAPI _SetWindowsHookExA(int idHook, HOOKPROC lpfn, HINSTANCE hmod, DWORD dwThreadId)
{
    char modulename[512] = "";
    #ifndef _MSC_VER //not supported by msvc6
    HMODULE hm;
    GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                          (LPCSTR)lpfn,
                          &hm);
    if(hm) GetModuleFileName(hm, modulename, sizeof(modulename));
    #endif

    LOGD(HOOK_LOG, "SetWindowsHookExA idHook=%x lpfn=%p (%s) hmod=%p, tid=%x ", idHook, lpfn, modulename, hmod, dwThreadId);
    HHOOK ret;
    if(WindowsHooks.enabled)
        ret = pfnSetWindowsHookExA(idHook, lpfn, hmod, dwThreadId);
    else
        ret = (HHOOK)0xFFFFFFFF;
    
    if(!ret)
    {
        LOGD(HOOK_LOG, "failed\n");
        return ret;
    }

    int index = -1;
    for(int i = 0; i < WindowsHooks.size(); ++i)
    {
        if(WindowsHooks[i].hhook == NULL)
        {
            index = i;
            break;
        }
    }

    if(index == -1)
    {
        WindowsHooks.push_back(WindowsHook());
        index = WindowsHooks.size()-1;
    }

    WindowsHook& hook = WindowsHooks[index];
    assert(hook.hhook == NULL);

    hook.idHook = idHook;
    hook.lpfn = lpfn;
    hook.hModule = hmod;
    hook.dwThreadId = dwThreadId;
    hook.hhook = ret;
    hook.enabled = WindowsHooks.enabled;
    LOGD(HOOK_LOG, "result=%p, index=%d\n", ret, index);
    return (HHOOK)index;
}

static BOOL WINAPI _UnhookWindowsHookEx(HHOOK hhk)
{
    LOGD(HOOK_LOG, "UnhookWindowsHookEx %p ", hhk);
    int index = (int)hhk;
    if(index >= 0 && index < WindowsHooks.size())
    {
        WindowsHook& hook = WindowsHooks[index];
        LOGD(HOOK_LOG, " %d - %p, enabled=%d", index, hook.hhook, hook.enabled);
        if(hook.hhook && hook.enabled)
        {
            BOOL ret = pfnUnhookWindowsHookEx(hook.hhook);
            if(ret) hook.hhook = NULL; //make empty slot
            LOGD(HOOK_LOG, " result=%d\n", ret);
            return ret;
        }
    }
    LOGD(HOOK_LOG, "done\n");
    return pfnUnhookWindowsHookEx(hhk);
}

void EnableWindowsHooks(BOOL enable)
{
    for(int i = 0; i < WindowsHooks.size(); ++i)
    {
        WindowsHook& hook = WindowsHooks[i];
        if(!hook.hhook) //emtpy
            continue;
        if(hook.idHook != WH_CALLWNDPROC && hook.idHook != WH_CALLWNDPROCRET && hook.idHook != WH_GETMESSAGE)
            continue;
        if(enable && !hook.enabled)
        {
            LOGD(1, "enable windows hook: %d-%p\n", i, hook.hhook);
            HHOOK hhk = pfnSetWindowsHookExA(hook.idHook, hook.lpfn, hook.hModule, hook.dwThreadId);
            if(hhk)
            {
                hook.hhook = hhk;
                hook.enabled = TRUE;
            }
        }
        if(!enable && hook.enabled)
        {
            LOGD(1, "disable windows hook: %d-%p\n", i, hook.hhook);
            if(pfnUnhookWindowsHookEx(hook.hhook)) //DONOT clear hhook
                hook.enabled = FALSE;
        }
    }
    WindowsHooks.enabled = enable;
}
#endif

static HookTab hooktab[] =
{
#if HOOK_CDS
    "user32.dll", "ChangeDisplaySettingsA", (FARPROC*)&pfnCDSA, (FARPROC)_ChangeDisplaySettingsA, 0,
    //"user32.dll", "ChangeDisplaySettingsW", (FARPROC*)&pfnCDSW, (FARPROC)_ChangeDisplaySettingsW, 0,
#endif

#if HOOK_EDS
    "user32.dll", "EnumDisplaySettingsA", (FARPROC*)&pfnEDSA, (FARPROC)_EnumDisplaySettingsA, 0,
    //"user32.dll", "EnumDisplaySettingsW", (FARPROC*)&pfnEDSW, (FARPROC)_EnumDisplaySettingsW, 0,
#endif
    "user32.dll", "GetClientRect", (FARPROC*)&pfnGetClientRect, (FARPROC)_GetClientRect, 0,
    "user32.dll", "GetWindowRect", (FARPROC*)&pfnGetWindowRect, (FARPROC)_GetWindowRect, 0,
    //"user32.dll", "ClientToScreen", (FARPROC*)&pfnClientToScreen, (FARPROC)_ClientToScreen, 0, //commented out: causing mouse cursor clip problems.

#if HOOK_WINDOWSHOOKS
    "user32.dll", "SetWindowsHookExA", (FARPROC*)&pfnSetWindowsHookExA, (FARPROC)_SetWindowsHookExA, 0,
    "user32.dll", "UnhookWindowsHookEx", (FARPROC*)&pfnUnhookWindowsHookEx, (FARPROC)_UnhookWindowsHookEx, 0,
#endif

#if CLIP_CURSOR
    "user32.dll", "ClipCursor", (FARPROC*)&pfnClipCursor, (FARPROC)_ClipCursor, 0,
#endif

    //untested
    "user32.dll", "GetSystemMetrics", (FARPROC*)&pfnGetSystemMetrics, (FARPROC)_GetSystemMetrics, 0,

    //untested
    //"gdi32.dll", "GetDeviceCaps", (FARPROC*)&pfnGetDeviceCaps, (FARPROC)_GetDeviceCaps, 0,
    //"gdi32.dll", "DescribePixelFormat", (FARPROC*)&pfnDescribePixelFormat, (FARPROC)_DescribePixelFormat, 0,
};

#define MODULE_MAX 4096
static HMODULE hModules[MODULE_MAX];
static DWORD dwModuleCount;
BOOL IsWin9x;

void SaveCurrentDisplaySettings()
{
    DEVMODEA dummy;
    _EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &dummy);
}

void HookLibrariies()
{
    GlideEnv env = GetGlideEnv();
    if(env == ENV_CONFIGURATOR)
        return;

    char buff[4096];

    if(dwModuleCount == 0)
    {
        //TODO: CreateToolhelp32Snapshot not available on legacy NT
        //it is available on W9x/ME, (2000?), XP and later
        HANDLE hSnap = CreateToolhelp32Snapshot( TH32CS_SNAPMODULE, GetCurrentProcessId() );
        MODULEENTRY32 me;
        me.dwSize = sizeof(MODULEENTRY32); 

        if(!hSnap || !Module32First(hSnap, &me ))
        {
            LOGE(INIT, "failed to list modules.\n");
            return;
        }

        do
        { 
            HMODULE hm = GetModuleHandle(me.szModule);

            if(!hm)
                continue;

            memset(buff, 0, sizeof(buff));
            GetModuleFileName(hm, buff, sizeof(buff));

            {char* p = buff; while(*p) {*p = tolower(*p); ++p;}}
            
            if(strstr(buff, glide_dllname) 
                || strstr(buff, "\\windows\\") 
                || strstr(buff, "\\system32\\") 
                || strstr(buff, "\\system\\") 
                || strstr(buff, "\\syswow64\\")) //non-local
                continue;

            hModules[dwModuleCount++] = hm;
            if(dwModuleCount >= MODULE_MAX)
                break;

        }  while( Module32Next( hSnap, &me ) );
        CloseHandle(hSnap);   
    }

    for(int j = 0; j < ARRAYSIZE(hooktab); ++j)
    {
        HINSTANCE curmodule = (HINSTANCE)GetModuleHandle(hooktab[j].library);
        LOGD(HOOK_LOG, "lib: %s, handle %p function=%s\n", hooktab[j].library, curmodule, hooktab[j].function);
        //assert(curmodule); //should be loaded.
        if (!curmodule)
            continue;

        *hooktab[j].old = GetProcAddress(curmodule, hooktab[j].function);

        for(DWORD i = 0; i < dwModuleCount; ++i)
        {
            HMODULE hm = hModules[i];

            memset(buff, 0, sizeof(buff));
            GetModuleFileName(hm, buff, sizeof(buff));

            LOGD(HOOK_LOG, "module: %s\n", buff);
            hooktab[j].hookcount += Hook_LocalLibrary(hm,  hooktab[j].library, hooktab[j].function, *hooktab[j].old, hooktab[j].hook);
            LOGD(HOOK_LOG, "module: %s done\n", buff);
        }
        LOGD(INIT, "%s hooked count: %d\n", hooktab[j].function, hooktab[j].hookcount);
    }
}

BOOL WINAPI DllMain( HINSTANCE hinstDLL, LONG dwReason, void* lpvreserved )
{
    switch ( dwReason )
    {
    case DLL_THREAD_ATTACH:
        hTLRC.ThreadInit();
        break;

    case DLL_PROCESS_ATTACH:
        //multiple DLL loading will init cfg & log multiple times,
        //but if InitLib is called in grGlideInit(), then the log of multiple grGlideInit()
        //will be missing (reinit log clear previous data),
        //so better put it here.
        InitLib();

        GetGlideEnv();

        //current implementation may not be safe in DllMain
        //CreateToolhelp32Snapshot is a kernel32 function, but need to be more careful
        HookLibrariies();

        hTLRC.ProcessInit();

        {
            OSVERSIONINFOEX osvi;
            ZeroMemory(&osvi, sizeof(OSVERSIONINFOEX));
            osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEX);
            if (GetVersionEx((LPOSVERSIONINFO)&osvi))
            {
                IsWin9x = osvi.dwMajorVersion == 4 && osvi.dwPlatformId != VER_PLATFORM_WIN32_NT;
                //GetVersionEx is deprecated and the version returned may be not precise, but it doesn't matter
                //LOGM(INIT, "OS version: %d.%d %s\n", osvi.dwMajorVersion, osvi.dwMinorVersion,
                //    osvi.dwPlatformId == VER_PLATFORM_WIN32_NT ? "(NT)" : "");
            }
        }
        break;

    case DLL_THREAD_DETACH:
        //LOGD(INIT, "thread detach %x\n", GetCurrentThreadId());
        //DeleteContext(); //commented out - TLS not available anymore, at least one some legacy Windows (win98)
        //LOGD(INIT, "thread detach %x done\n", GetCurrentThreadId());
        break;

    case DLL_PROCESS_DETACH:
        LOGD(INIT, "process detach %x\n", GetCurrentProcessId());
        {
            for(int j = 0; j < ARRAYSIZE(hooktab); ++j)
            {
                if(hooktab[j].hookcount)
                {
                    for(DWORD i = 0; i < dwModuleCount; ++i)
                    {
                        HMODULE hmod = hModules[i];
                        if(!hmod) continue;
                        MEMORY_BASIC_INFORMATION mbi;
                        if(!VirtualQuery(hmod, &mbi, sizeof(MEMORY_BASIC_INFORMATION)) || mbi.State != MEM_COMMIT)
                            continue;
                        hooktab[j].hookcount -= Hook_LocalLibrary(hmod, hooktab[j].library, hooktab[j].function, hooktab[j].hook, *hooktab[j].old);
                    }
                }
                LOGD(INIT, "%s unhook left count: %d\n", hooktab[j].function, hooktab[j].hookcount); //left count may not be 0 if the module is unloaded.
            }
        }

        grGlideShutdown();
        CFG_Close();
        LOG_Close();
        hTLRC.Free();
        LOGD(INIT, "process detach %x done\n", GetCurrentProcessId());
        break;
    }
    return TRUE;
}

bool GetLocalPath(char* buf, unsigned int size)
{
    HMODULE hModule = NULL;
    if (!(hModule=GetModuleHandle(glide_dllname))) {
        return false;
    }
    memset(buf, 0, size);
    DWORD dwSize = GetModuleFileName(hModule, buf, size); 
    bool result = buf[0] != '\0' && GetLastError() != ERROR_INSUFFICIENT_BUFFER && dwSize != 0 && dwSize < size;
    buf[dwSize - sizeof(glide_dllname)] = '\0';
	return true;
}

bool GetExePath(char* buf, unsigned int size)
{
    HMODULE hModule = NULL;
    if (!(hModule=GetModuleHandle(NULL))) {
        LOGD(INIT, "gmh=%p\n", GetModuleHandle(NULL));
        return false;
    }
    
    memset(buf, 0, size);
    DWORD dwSize = GetModuleFileName(hModule, buf, size); 
    bool result = buf[0] != '\0' && GetLastError() != ERROR_INSUFFICIENT_BUFFER && dwSize != 0 && dwSize < size;
    buf[dwSize] = '\0';
	return true;
}

//Note: this only works for native usage (windows/wine), not working for emulators
GlideEnv  GetGlideEnv()
{
    static int env = -1;

    if(env == -1)
    {
        struct stat st;
        if(GetModuleHandle("3dfxgl.dll") != NULL)
        {
            LOGM(INIT|DEFAULT, "3dfxgl.dll detected.\n");
            env = ENV_3DFXGL;
        }
        else if(GetModuleHandle("3dfxogl.dll") != NULL)
        {
            LOGM(INIT|DEFAULT, "3dfxogl.dll detected.\n");
            env = ENV_3DFXOGL;
        }
        else if(GetModuleHandle("3dfxvgl.dll") != NULL)
        {
            LOGM(INIT|DEFAULT, "3dfxvgl.dll detected.\n");
            env = ENV_3DFXVGL;
        }
        else if(stat("Diablo II.exe", &st) == 0)
            env = ENV_DIABLO_II;
        else
        {
            env = ENV_DEFAULT;
            char buff[4096];
            if(GetExePath(buff, sizeof(buff)))
            {
                char* p = buff + max((int)(strlen(buff)-(sizeof(OG_CONFIGURATOR)-1)), 0);
                if(strcasecmp(p, OG_CONFIGURATOR) == 0)
                {
                    env = ENV_CONFIGURATOR;
                }
            }
        }
    }
    return (GlideEnv)env;
}

#endif // WIN32
