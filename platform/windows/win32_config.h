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
//*               this file was by crazii. shared configs between WIN32 window and library
//**************************************************************
#ifndef __WIN32_CONFIG_H__
#define __WIN32_CONFIG_H__
#include <windows.h>

//some clients unload OpenGL ICDs (which then unload glide) and then switch to desktop res on a focus lost event (alt+tab or win+D etc.)
//keep everything (CDS hooks especially, to avoid mode-switch) alive by calling LoadLibrary()
//glide dll will be unloaded on process termination
#define PERSIST_LIBRARY 1

//the inital clip cursor is corrupted in wine, it only works after focus switching; set capture can help with it
#define SET_CAPTURE 1

//custom clip cursor, this will hook clients call to an empty function
#define CLIP_CURSOR 1

//hook SetWindowsHookEx so that hooks can be disabled,
//not working if hooks are installed prior to glide dll loading
#define HOOK_WINDOWSHOOKS 0

//HOOK_WINDOWSHOOKS only be safe if library is persistent
#if !PERSIST_LIBRARY
#undef HOOK_WINDOWSHOOKS
#define HOOK_WINDOWSHOOKS 0
#endif

//library function
extern BOOL IsWin9x;
#if HOOK_WINDOWSHOOKS
extern void EnableWindowsHooks(BOOL enable);
#endif
extern void SaveCurrentDisplaySettings();
extern void HookLibrariies();

//window function
extern HWND hWND;
static inline HWND GetHWND() {return hWND;}

//TLS calls to replace __thread or __declspec(thread), to work around a bug that TLS may not inited when
//the DLL is dynamically loaded through LoadLibrary, after thread creates, on Old OS (seen on Win98SE).
//here is a ref of a similar bug:
// https://developercommunity.visualstudio.com/t/thread-local-variables-fail-to-be-initialized-when/124121
//the fix here is calling ThreadInit to init the tls storage to NULL for each thread attach.

//the instane (object) of this struct should be unique and set a real whole data struct for all tls data,
//but for openglide and for now, it is only a context pointer

template <typename T>
struct TLS_Handle
{
    DWORD tls_index;
    inline TLS_Handle() {tls_index = TLS_OUT_OF_INDEXES;}

    //should be called in process_attach
    inline void ProcessInit() { if(tls_index==TLS_OUT_OF_INDEXES) tls_index = TlsAlloc();}
    inline void ThreadInit() {if(tls_index!=TLS_OUT_OF_INDEXES) TlsSetValue(tls_index,NULL);}
    inline void Free() { if(tls_index!=TLS_OUT_OF_INDEXES) {TlsFree(tls_index); tls_index = TLS_OUT_OF_INDEXES;}}
    inline operator T() const { return tls_index!=TLS_OUT_OF_INDEXES ? (T)TlsGetValue(tls_index) : NULL;}
    inline T operator=(const T val) {return tls_index!=TLS_OUT_OF_INDEXES && TlsSetValue(tls_index, val) ? val : NULL;}
};

extern TLS_Handle<HGLRC> hTLRC;

#endif