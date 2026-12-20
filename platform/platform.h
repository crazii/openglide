//**************************************************************
//*            OpenGLide - Glide to OpenGL Wrapper
//*             http://openglide.sourceforge.net
//*
//*           Windows specific includes and macros
//*
//*         OpenGLide is OpenSource under LGPL license
//*              Originaly made by Fabio Barros
//*      Modified by Paul for Glidos (http://www.glidos.net)
//*               Linux version by Simon White
//**************************************************************
#ifndef __PLATFORM_H__
#define __PLATFORM_H__


#ifdef _MSC_VER //MSVC6
#pragma warning(disable:4244) //double to float

#define  _CRT_SECURE_NO_WARNINGS //for MSVC6+

#if _MSC_VER <= 1200
#define snprintf _snprintf //note: always use size-1 for legacy vc6 compatibility
#endif

#define ThreadLocal __declspec(thread)
#define RDTSC(v)    __asm _emit 0x0f                \
                    __asm _emit 0x31                \
                    __asm mov dword ptr v, eax      \
                    __asm mov dword ptr v+4, edx

#pragma warning(disable:4035)
static inline int BSF(int v)
{
    __asm bsf eax, v
}
static inline int BSR(int v)
{
    __asm bsr eax, v
}
#pragma warning(default:4035)


#define DATA_ALIGN(n) //__declspec(align(n)) //not supported by VC6

#endif//_MSC_VER


#ifdef __GNUC__
#include "config.h"
#define ThreadLocal __thread
#define RDTSC(v)    asm volatile ("rdtsc;" : "=A" (v) )

#if SIZEOF_INT_P == 4
#define BSF __builtin_ctzl
#define BSR __builtin_clzl
#else
#define BSF __builtin_ctzll
#define BSR __builtin_clzll
#endif

#define DATA_ALIGN(n) __attribute__((aligned(n)))

#endif//__GNUC__




#ifdef WIN32
#include <windows.h>
#include <io.h>
#include <stddef.h>

#undef min
#undef max
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))

#define FASTCALL __fastcall

#define VARARGDECL(t) t _cdecl
typedef INT_PTR (__stdcall *ExtFn)();

#ifdef _MSC_VER
typedef __int64  FxI64;
typedef unsigned __int64 FxU64;
typedef int FxI;
typedef UINT_PTR FxU;
#endif

#define Sleep_millisec(x) Sleep(x)
#define PATH_SEPARATOR '\\'
#define PATH_SEPARATOR_S "\\"

#else //WIN32

#include <string.h>
#define __STDC_LIMIT_MACROS
#include <stdint.h> // Ansi C99 header
#include <stdlib.h>
#include <unistd.h>
#define _strtime(s) {time_t t = time(0); strftime(s, 99, "%H:%M:%S", localtime (&t));}
#define _strdate(s) {time_t t = time(0); strftime(s, 99, "%d %b %Y", localtime (&t));}
#define ZeroMemory(d,l) memset(d,0,l)
#define CopyMemory(d,s,l) memcpy(d,s,l)
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(x,y) ((x) < (y) ? (y) : (x))

#if HAVE_MMX
#include "config.h"
# if SIZEOF_INT_P == 4
#  define FASTCALL __attribute__((__fastcall__))
# else
#  define FASTCALL
# endif
#else
#define FASTCALL
#endif

#define VARARGDECL(t) extern "C" t
typedef void (*ExtFn)();

#define Sleep_millisec(x) usleep((x)*1000)
#define PATH_SEPARATOR '/'
#define PATH_SEPARATOR_S "/"

#endif //WIN32

#ifndef ARRAYSIZE
#define ARRAYSIZE(x) (sizeof(x)/sizeof(x[0]))
#endif

#define CLAMP(x, _min, _max) min(_max, max(x, _min))
#define CLAMP01(x) CLAMP(x, 0 , 1)

#define ALIGN(x,a) (((x)+(a)-1)&(~(a-1)))
#define ALIGNUP(x, a) ((x)&(~(a-1)))

#ifndef offsetof
#define offsetof(st, m) ((size_t)&(((st *)0)->m))
#endif

//get path of current dll/so
bool GetLocalPath(char* buf, unsigned int size);

//get path of current program
bool GetExePath(char* buf, unsigned int size);


#if __cplusplus < 201103L
#define static_assert(exp) extern char neg_index[(exp)?1:-1]
#endif

#endif //__PLATFORM_H__
