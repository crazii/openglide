dnl Setup library CURRENT, REVISION and AGE
m4_define([LIBCUR],0)
m4_define([LIBREV],0)
m4_define([LIBAGE],0)
m4_include(wxwin.m4)

dnl Process this file with autoconf to produce a configure script.
AC_INIT(libglide2x,2.LIBCUR.LIBREV)
AM_CONFIG_HEADER(config.h)
AC_CONFIG_SRCDIR(Makefile.am)

dnl libtool-style version-info number
LIBVERSION=LIBCUR:LIBREV:LIBAGE
AC_SUBST(LIBVERSION)
AC_SUBST(DLLFLAGS)

AC_CANONICAL_HOST
AC_CANONICAL_TARGET
AM_INIT_AUTOMAKE(no-define)

dnl Checks for programs.
AC_PROG_CXX

dnl Initialize libtool.
AC_LIBTOOL_WIN32_DLL
AC_PROG_LIBTOOL

dnl Checks for header files.
AC_HEADER_STDC

dnl Checks for data type sizes
AC_CHECK_SIZEOF(unsigned char)
AC_CHECK_SIZEOF(unsigned short)
AC_CHECK_SIZEOF(unsigned int)
AC_CHECK_SIZEOF(unsigned long)
AC_CHECK_SIZEOF(unsigned long long)
AC_CHECK_SIZEOF(int *)

AC_SUBST(SIZEOF_UNSIGNED_CHAR,$ac_cv_sizeof_unsigned_char)
AC_SUBST(SIZEOF_UNSIGNED_SHORT,$ac_cv_sizeof_unsigned_short)
AC_SUBST(SIZEOF_UNSIGNED_INT,$ac_cv_sizeof_unsigned_int)
AC_SUBST(SIZEOF_UNSIGNED_LONG,$ac_cv_sizeof_unsigned_long)
AC_SUBST(SIZEOF_UNSIGNED_LONG_LONG,$ac_cv_sizeof_unsigned_long_long)
AC_SUBST(SIZEOF_INT_P,$ac_cv_sizeof_int_p)

dnl Check for the X11 library
AC_PATH_XTRA

AM_CONDITIONAL([BUILD_WIN32DLL], [test x"${host}" == xi686-w64-mingw32 -o x"${host}" == xx86_64-w64-mingw32])

AC_ARG_ENABLE(glide3x,AC_HELP_STRING([--enable-glide3x],[build glide3x.dll(.so)]),enable_3x=yes,enable_3x=no)

AC_ARG_ENABLE(config_utility,AC_HELP_STRING([--enable-config-utility],[build config utility]),build_configurator=yes,build_configurator=no)

AM_CONDITIONAL([BUILD_GLIDE3X], [test x"${enable_3x}" == xyes])
AM_CONDITIONAL([BUILD_CONFIGURATOR], [test x"${build_configurator}" == xyes])

if test x$enable_3x = xyes ; then
    CXXFLAGS="$CXXFLAGS -DGLIDE3"
fi

if test x$build_configurator = xyes ; then

case "$host" in
    *mingw32*) 
        ;;
    *)
        dnl Check for WxWidgets
        AM_OPTIONS_WXCONFIG
        reqwx=2.8.0
        AM_PATH_WXCONFIG($reqwx, wxWin=1)
        if test "$wxWin" != 1; then
            AC_MSG_ERROR([
                wxWidgets must be installed on your system.

                Please check that wx-config is in path, the directory
                where wxWidgets libraries are installed (returned by
                'wx-config --libs' or 'wx-config --static --libs' command)
                is in LD_LIBRARY_PATH or equivalent variable and
                wxWidgets version is $reqwx or above.
                ])
        fi
        CPPFLAGS="$CPPFLAGS $WX_CPPFLAGS"
        CXXFLAGS="$CXXFLAGS $WX_CXXFLAGS_ONLY"
        CFLAGS="$CFLAGS $WX_CFLAGS_ONLY"
        LIBS="$LIBS $WX_LIBS"
        ;;
esac

fi

AH_TEMPLATE(C_USE_SDL,[Define to use SDL library])
AC_ARG_ENABLE(sdl,AC_HELP_STRING([--disable-sdl],[Disable SDL support]),,disable_sdl=yes)

dnl Check for SDL
if test x$disable_sdl = xno ; then
    SDL_VERSION=1.2.0
    AM_PATH_SDL($SDL_VERSION,
            have_sdl_lib=yes,
            AC_MSG_WARN([SDL version $SDL_VERSION not found!])
    )
fi

if test x$have_sdl_lib = xyes ; then
    AC_DEFINE(C_USE_SDL)
    # Don't need SDLmain since we're a library
    LIBS="$LIBS ${SDL_LIBS/-lSDLmain/}"
    CPPFLAGS="$CPPFLAGS $SDL_CFLAGS"
fi

dnl The target cpu checks
AH_TEMPLATE(HAVE_MMX,[Define if you have mmx support])
AC_MSG_CHECKING(for target cpu type)
case "$target_cpu" in
  x86_64 | amd64)
    AC_DEFINE(HAVE_MMX,1)
    AC_MSG_RESULT(x86-64 bit compatible)
  ;;
  i?86)
    AC_DEFINE(HAVE_MMX,1)
    AC_MSG_RESULT(x86 compatible)
    CXXFLAGS="$CXXFLAGS -mmmx -march=pentium-mmx"
    #CXXFLAGS="-march=$target_cpu -fomit-frame-pointer $CXXFLAGS"
  ;;
  *)
   AC_MSG_RESULT(unknown)
  ;;
esac

dnl OS flag define test
osflag=""
case "$host" in
    *cygwin* | *mingw32*) 
        CXXFLAGS="$CXXFLAGS -static-libgcc -static-libstdc++ -DWIN32 -DWINVER=0x0400 -I\$(top_srcdir)/platform/windows"
        LIBS="$LIBS -luser32 -lgdi32 -lopengl32 -lglu32"
        #DLLFLAGS="-avoid-version -Wc,-def -Wc,Glide2x.def"
        ;;
    *darwin*)
        osflag="__linux__"
        CXXFLAGS="$CXXFLAGS -D__unix__ -D$osflag -I\$(top_srcdir)/platform/linux"
        LIBS="$LIBS -Wl,-framework,OpenGL"
        ;;
    *freebsd*)
        ;;
    *hpux*)
        ;;
    *irix*)
        ;;
    *linux*)
        osflag="__linux__"
        CXXFLAGS="$CXXFLAGS -DLOG_DISABLE_D=1 -D__unix__ -D$osflag -I\$(top_srcdir)/platform/linux $X_CFLAGS"
        LIBS="$LIBS -lGL -lGLU"
        if test x$have_sdl_lib != xyes ; then
            X_EXTRA_LIBS="$X_EXTRA_LIBS -lXxf86vm"
        fi
        ;;
    *netbsd*)
        ;;
    *qnx*)
        ;;
    *solaris*)
        ;;
    *sunos*)
        ;;
    *)
        ;;
esac

AC_OUTPUT(
Makefile \
sdk2_unix.h \
platform/Makefile \
platform/linux/Makefile \
platform/sdl/Makefile \
platform/windows/Makefile \
)
