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
#if HOOK_WINDOWSHOOKS
extern void EnableWindowsHooks(BOOL enable);
#endif
extern void SaveCurrentDisplaySettings();
extern void HookLibrariies();

//window function
extern HWND hWND;
static inline HWND GetHWND() {return hWND;}

#endif