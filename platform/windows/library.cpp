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
#include <sys/stat.h>

#define HOOK_CDS 1
#define HOOK_EDS 0 //bug no fixed

static HMODULE module;

typedef LONG (WINAPI *PFN_CHANGEDISPLAYSETTINGSA)(DEVMODEA *lpDevMode, DWORD dwFlags);
typedef LONG (WINAPI *PFN_CHANGEDISPLAYSETTINGSW)(DEVMODEW *lpDevMode, DWORD dwFlags);
typedef BOOL (WINAPI *PFN_ENUMDISPLAYSETTINGSA)(const char* lpszDeviceName, DWORD iModeNum, DEVMODEA *lpDevMode);
typedef BOOL (WINAPI *PFN_ENUMDISPLAYSETTINGSW)(const wchar_t* lpszDeviceName, DWORD iModeNum, DEVMODEW *lpDevMode);
typedef BOOL (WINAPI *PFN_GETCLIENTRECT)(HWND hWnd, LPRECT lpRect); //half-life will use window client rect to render window coordinate vertices, hack it.

typedef BOOL (WINAPI* PFN_CLIENTTOSCREEN)(HWND hWnd, LPPOINT lpPoint);
typedef BOOL (WINAPI* PFN_GETWINDOWRECT)(HWND hWnd, LPRECT lpRect);

static PFN_CHANGEDISPLAYSETTINGSA oldCDSA;
static PFN_CHANGEDISPLAYSETTINGSW oldCDSW;

static PFN_ENUMDISPLAYSETTINGSA oldEDSA;
static PFN_ENUMDISPLAYSETTINGSW oldEDSW;

static DEVMODEW currentModeW;
static DEVMODEA currentModeA;

extern HWND GetHWND();

const char* dlls[] = 
{
    NULL,
    "ref_gl.dll", //quake2
    "hw.dll", //half-life
    "3dfxvgl.dll", //fix GetClientRect/ClienToScreen/GetWindowRect for custom mode
    "3dfxogl.dll", //untested, probably needed too.
};

static PFN_GETCLIENTRECT pfnGetClientRect;
static PFN_CLIENTTOSCREEN pfnClientToScreen;
static PFN_GETWINDOWRECT pfnGetWindowRect;

extern "C"
{
    BOOL IsCDSHooked()
    {
        return oldCDSA != NULL || oldCDSW != NULL;
    }

    DWORD DesktopWidth = 0;
    DWORD DesktopHeight = 0;
    DWORD DesktopColorDepth = 0;
}

void* Hook_DisplaySettings(HMODULE hModule, const char* name, FARPROC oldfunc, FARPROC newfunc)
{
    if(hModule == NULL)
	    hModule = GetModuleHandle(NULL);
	if (!hModule)
		return NULL;
	PIMAGE_DOS_HEADER MZHeader = (PIMAGE_DOS_HEADER)hModule;

    HANDLE hLib = GetModuleHandle("user32.dll"); //need load user32 or the IAT names may be empty (tested on WINE)
    if(!oldfunc)
    {
        oldfunc = GetProcAddress((HINSTANCE)hLib, name);
    }

	PIMAGE_NT_HEADERS NTHeader = (PIMAGE_NT_HEADERS)((LONG)MZHeader + MZHeader->e_lfanew);

	IMAGE_DATA_DIRECTORY idd = NTHeader->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
	PIMAGE_IMPORT_DESCRIPTOR iid = (PIMAGE_IMPORT_DESCRIPTOR)((LONG)hModule + idd.VirtualAddress);

	while (iid->Name)
	{
        //LOGD(INIT, "dll: %s\n", (const char*)((LONG)MZHeader + iid->Name));
		if (stricmp((const char*)((LONG)MZHeader + iid->Name), "user32.dll") != 0)
		{
			iid++;
			continue;
		}

		PIMAGE_THUNK_DATA oriThunk = (PIMAGE_THUNK_DATA)((LONG)MZHeader + iid->OriginalFirstThunk);
		PIMAGE_THUNK_DATA Thunk = (PIMAGE_THUNK_DATA)((LONG)MZHeader + iid->FirstThunk);

		while (oriThunk->u1.AddressOfData != 0)
		{
			if (oriThunk->u1.Ordinal & IMAGE_ORDINAL_FLAG)
			{
				Thunk++;
				oriThunk++;
				continue;
			}

			const PIMAGE_IMPORT_BY_NAME imp = (PIMAGE_IMPORT_BY_NAME)((DWORD)MZHeader + (DWORD)oriThunk->u1.AddressOfData);

#ifdef _MSC_VER
			if (Thunk->u1.Function == (ULONG*)oldfunc)
#else
			if (Thunk->u1.Function == (ULONG)oldfunc)
#endif
            //if (stricmp((const char*)imp->Name, name) == 0)
			{
                //LOGD(INIT, "FN=%s, addr=%x,%x\n", imp->Name, Thunk->u1.Function, oldfunc);

				MEMORY_BASIC_INFORMATION mbi;

				VirtualQuery(Thunk, &mbi, sizeof(MEMORY_BASIC_INFORMATION));
				if (!VirtualProtect(mbi.BaseAddress, mbi.RegionSize, PAGE_READWRITE, &mbi.Protect))
                {
                    //LOGD(INIT, "VirtualProtect failed.\n");
					return NULL;
                }

				void* oriFunc = (void*)Thunk->u1.Function;
#ifdef _MSC_VER
				Thunk->u1.Function = (ULONG*)newfunc;
#else
				Thunk->u1.Function = (ULONG)newfunc;
#endif

                ULONG dwDummy = 0;
				if (VirtualProtect(mbi.BaseAddress, mbi.RegionSize, mbi.Protect, &dwDummy))
					return oriFunc;
                //else
                    //LOGD(INIT, "VirtualProtect failed.\n");
			}

			Thunk++;
			oriThunk++;
		}

		iid++;
	}
    //LOGD(INIT, "hook %s failed.\n", name);
	return NULL;
}

static LONG WINAPI _ChangeDisplaySettingsA(DEVMODEA *lpDevMode, DWORD dwFlags)
{
    static bool app_controlled = (CFG_GetInt("mode.FullScreen") == 1);
    //LOGD(INIT, "CDS called.\n");
    if(!app_controlled)
    {
        if(lpDevMode != NULL)
            currentModeA = *lpDevMode; //don't convert currentModeA to currentModeW, clients are not likely to use 2 versions at the same time.
        else
        {
            if(oldEDSA)
                oldEDSA(NULL, ENUM_CURRENT_SETTINGS, &currentModeA);
            else
                EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &currentModeA);
        }
        return DISP_CHANGE_SUCCESSFUL;
    }
    else
        return oldCDSA(lpDevMode, dwFlags);
}

static LONG WINAPI _ChangeDisplaySettingsW(DEVMODEW *lpDevMode, DWORD dwFlags)
{
    static bool app_controlled = (CFG_GetInt("mode.FullScreen") == 1);
    if(!app_controlled)
    {
        if(lpDevMode != NULL)
            currentModeW = *lpDevMode;
        else
        {
            if(oldEDSW)
                oldEDSW(NULL, ENUM_CURRENT_SETTINGS, &currentModeW);
            else
                EnumDisplaySettingsW(NULL, ENUM_CURRENT_SETTINGS, &currentModeW);
        }
        return DISP_CHANGE_SUCCESSFUL;
    }
    else
        return oldCDSW(lpDevMode, dwFlags);
}

static BOOL WINAPI _EnumDisplaySettingsA(const char* lpszDeviceName, DWORD iModeNum, DEVMODEA *lpDevMode)
{
    if(iModeNum == ENUM_CURRENT_SETTINGS)
    {
        *lpDevMode = currentModeA;
        return TRUE;
    }
    else
        return oldEDSA(lpszDeviceName, iModeNum, lpDevMode);
}
static BOOL WINAPI _EnumDisplaySettingsW(const wchar_t* lpszDeviceName, DWORD iModeNum, DEVMODEW *lpDevMode)
{
    if(iModeNum == ENUM_CURRENT_SETTINGS)
    {
        *lpDevMode = currentModeW;
        return TRUE;
    }
    else
        return oldEDSW(lpszDeviceName, iModeNum, lpDevMode);
}

static BOOL WINAPI _GetClientRect(HWND hwnd, RECT* rect)
{
    LOGD(INIT, "GetClientRect: hwnd=%x, gethwnd()=%x\n", hwnd, GetHWND());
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
    LOGD(INIT, "ClientToScreen: hwnd=%x, gethwnd()=%x\n", hwnd, GetHWND());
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
    LOGD(INIT, "GetWindowRect: hwnd=%x, gethwnd()=%x\n", hwnd, GetHWND());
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

BOOL WINAPI DllMain( HINSTANCE hinstDLL, LONG dwReason, void* lpvreserved )
{
    switch ( dwReason )
    {
    case DLL_THREAD_ATTACH:
        break;

    case DLL_PROCESS_ATTACH:
        //multiple DLL loading will init cfg&lod multiple times,
        //but if InitLib is called in grGlideInit(), then the log of multiple grGlideInit()
        //will be missing (reinit log clear previous data),
        //so better put it here.
        InitLib();

        {
            EnumDisplaySettings(NULL, ENUM_REGISTRY_SETTINGS, &currentModeA);
            DesktopWidth = currentModeA.dmPelsWidth;
            DesktopHeight = currentModeA.dmPelsHeight;
            HDC hDC = GetDC(NULL);
            DesktopColorDepth = GetDeviceCaps(hDC, BITSPIXEL);
            ReleaseDC(NULL, hDC);
            LOGD(INIT, "desktop size: %d %d\n", DesktopWidth, DesktopHeight);

            for(int i = 0; i < ARRAYSIZE(dlls); ++i)
            {
                HMODULE curmodule = GetModuleHandle(dlls[i]);

#if HOOK_EDS
                EnumDisplaySettingsW(NULL, ENUM_REGISTRY_SETTINGS, &currentModeW);
                oldEDSA = (PFN_ENUMDISPLAYSETTINGSA)Hook_DisplaySettings(curmodule, "EnumDisplaySettingsA", NULL, (FARPROC)_EnumDisplaySettingsA);
                oldEDSW = (PFN_ENUMDISPLAYSETTINGSW)Hook_DisplaySettings(curmodule, "EnumDisplaySettingsW", NULL, (FARPROC)_EnumDisplaySettingsW);
#endif

#if HOOK_CDS
                oldCDSA = (PFN_CHANGEDISPLAYSETTINGSA)Hook_DisplaySettings(curmodule, "ChangeDisplaySettingsA", NULL, (FARPROC)_ChangeDisplaySettingsA);
                oldCDSW = (PFN_CHANGEDISPLAYSETTINGSW)Hook_DisplaySettings(curmodule, "ChangeDisplaySettingsW", NULL, (FARPROC)_ChangeDisplaySettingsW);
#endif

                if(oldEDSA) LOGD(INIT, "EnumDisplaySettingsA hooked.\n");
                if(oldEDSW) LOGD(INIT, "EnumDisplaySettingsW hooked.\n");
                if(oldCDSA) LOGD(INIT, "ChangeDisplaySettingsA hooked.\n");
                if(oldCDSW) LOGD(INIT, "ChangeDisplaySettingsW hooked.\n");

                if(oldEDSA || oldEDSW || oldCDSA || oldCDSW)
                {
                    module = curmodule;
                    break;
                }
            }

            pfnGetClientRect = (PFN_GETCLIENTRECT)GetProcAddress(GetModuleHandle("user32.dll"),"GetClientRect");
            pfnClientToScreen = (PFN_CLIENTTOSCREEN)GetProcAddress(GetModuleHandle("user32.dll"),"ClientToScreen");
            pfnGetWindowRect = (PFN_GETWINDOWRECT)GetProcAddress(GetModuleHandle("user32.dll"),"GetWindowRect");

            for(int i = 0; i < ARRAYSIZE(dlls); ++i)
            {
                HMODULE curmodule = GetModuleHandle(dlls[i]);
                if(Hook_DisplaySettings(curmodule, "GetClientRect", NULL, (FARPROC)_GetClientRect))
                    LOGD(INIT, "GetClientRect hooked for %s.\n", dlls[i] ? dlls[i] : "current program");

                if(Hook_DisplaySettings(curmodule, "ClientToScreen", NULL, (FARPROC)_ClientToScreen))
                    LOGD(INIT, "ClientToScreen hooked for %s.\n", dlls[i] ? dlls[i] : "current program");

                if(Hook_DisplaySettings(curmodule, "GetWindowRect", NULL, (FARPROC)_GetWindowRect))
                    LOGD(INIT, "GetWindowRect hooked for %s.\n", dlls[i] ? dlls[i] : "current program");
            }
        }
        break;

    case DLL_THREAD_DETACH:
        //LOGD(INIT, "thread detach %x\n", GetCurrentThreadId());
        DeleteContext();
        break;

    case DLL_PROCESS_DETACH:
#if HOOK_CDS
        if(oldCDSA)
            Hook_DisplaySettings(module, "ChangeDisplaySettingsA", (FARPROC)_ChangeDisplaySettingsA, (FARPROC)oldCDSA);
        if(oldCDSW)
            Hook_DisplaySettings(module, "ChangeDisplaySettingsW", (FARPROC)_ChangeDisplaySettingsW, (FARPROC)oldCDSW);
#endif

#if HOOK_EDS
        if(oldEDSA)
            Hook_DisplaySettings(module, "EnumDisplaySettingsA", (FARPROC)_EnumDisplaySettingsA, (FARPROC)oldEDSA);
        if(oldEDSW)
            Hook_DisplaySettings(module, "EnumDisplaySettingsW", (FARPROC)_EnumDisplaySettingsW, (FARPROC)oldEDSW);
#endif

        for(int i = 0; i < ARRAYSIZE(dlls); ++i)
        {
            HMODULE curmodule = GetModuleHandle(dlls[i]);
            Hook_DisplaySettings(curmodule, "GetClientRect", (FARPROC)_GetClientRect, (FARPROC)pfnGetClientRect);
            Hook_DisplaySettings(curmodule, "ClientToScreen", (FARPROC)_ClientToScreen, (FARPROC)pfnClientToScreen);
            Hook_DisplaySettings(curmodule, "GetWindowRect", (FARPROC)_GetWindowRect, (FARPROC)pfnGetWindowRect);
        }

        grGlideShutdown();
        CFG_Close();
        LOG_Close();
        break;
    }
    return TRUE;
}

bool GetLocalPath(char* buf, unsigned int size)
{
    HMODULE hModule = NULL;
#ifdef GLIDE3
	const char dllname[] = "glide3x.dll"; 
#else
	const char dllname[] = "glide2x.dll";
#endif
    if (!(hModule=GetModuleHandle(dllname))) {
        return false;
    }
    memset(buf, 0, size);
    DWORD dwSize = GetModuleFileName(hModule, buf, size); 
    bool result = buf[0] != '\0' && GetLastError() != ERROR_INSUFFICIENT_BUFFER && dwSize != 0 && dwSize < size;
    buf[dwSize - sizeof(dllname)] = '\0';
	return true;
}

//Note: this only works for native usage (windows/wine), not working for emulators
GlideEnv  GetGlideEnv()
{
    static GlideEnv env = (GlideEnv)-1;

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
            env = ENV_DEFAULT;
    }
    return env;
}

#endif // WIN32
