AUTOMAKE_OPTIONS = foreign

SUBDIRS=platform
EXTRA_DIST=splash.dat banner.dat

if BUILD_GLIDE3X
lib_LTLIBRARIES = libglide3x.la
else
lib_LTLIBRARIES = libglide2x.la
endif

if BUILD_CONFIGURATOR

bin_PROGRAMS = openglide-settings

openglide_settings_SOURCES = openglide-settings.cpp openglide-settings_rc.cpp

if BUILD_WIN32DLL

openglide_settings_CXXFLAGS = -I$(top_srcdir)/wx/include -I$(top_srcdir)/wx/lib_mingw_15.1.0/wx/include/msw-ansi-release-static-2.8
openglide_settings_LDFLAGS = -L$(top_srcdir)/wx/lib_mingw_15.1.0
openglide_settings_LDADD = -lwx_msw-2.8 -lwxexpat-2.8 -lwxpng-2.8 -lwxzlib-2.8 -lwxtiff-2.8 -lwxjpeg-2.8 -lcomdlg32 -lcomctl32 -lole32 -luuid -loleaut32

#hack again, as autotools moves '-lwinpthread' out of '-static' and '-dynamic' pair.
openglide-settings.exe:
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@ $(openglide_settings_LDFLAGS) $(openglide_settings_LDADD) -static -lstdc++ -lwinpthread -dynamic $(LIBS) \
		-Wl,--subsystem,windows:4.0

else #BUILD_WIN32DLL

#openglide_settings_CXXFLAGS="$(WX_CXXFLAGS_ONLY)"
#openglide_settings_LDFLAGS="$(WX_CFLAGS_ONLY)"
#openglide_settings_LDADD="$(WX_LIBS)"

endif #BUILD_WIN32DLL

endif #BUILD_CONFIGURATOR

#############################################################################################
# this a hack for libtool, it re-arranges LDFLAGS so we don't use it 
if BUILD_WIN32DLL

libglide2x.la: glide2x.dll
	cp $< $@

libglide3x.la: glide3x.dll
	cp $< $@

glide2x.dll: grguDepth.o grguMisc.o grgu3df.o grguDraw.o \
	grguSstGlide.o \
	grguFog.o \
	grguTex.o \
	grguLfb.o \
	GLRender.o \
	OGLFogTables.o \
	OGLTextureTables.o \
	OGLColorAlphaTables.o \
	TexDB.o \
	PGUTexture.o \
	Glide.o \
	GLExtensions.o \
	PGTexture.o \
	FormatConversion.o \
	grguBuffer.o \
	grguColorAlpha.o \
	GLutil.o \
	gsplash.o \
	log.o \
	cfg.o \
	OGLShaders.o \
	./platform/windows/.libs/libwindows.a

	$(CXX) -shared $(CXXFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS) -static -lwinpthread -dynamic -Wl,--enable-auto-image-base \
		-Wl,--subsystem,windows:4.0 -def $(top_srcdir)/Glide2x.def

glide3x.dll: grguDepth.o grguMisc.o grgu3df.o grguDraw.o \
	grguSstGlide.o \
	grguFog.o \
	grguTex.o \
	grguLfb.o \
	GLRender.o \
	OGLFogTables.o \
	OGLTextureTables.o \
	OGLColorAlphaTables.o \
	TexDB.o \
	PGUTexture.o \
	Glide.o \
	GLExtensions.o \
	PGTexture.o \
	FormatConversion.o \
	grguBuffer.o \
	grguColorAlpha.o \
	GLutil.o \
	gsplash.o \
	log.o \
	cfg.o \
	OGLShaders.o \
	glide3x.o \
	commonpb.o \
	./platform/windows/.libs/libwindows.a

	$(CXX) -shared $(CXXFLAGS) $(LDFLAGS) $^ -o $@ $(LIBS) -static -lwinpthread -dynamic -Wl,--enable-auto-image-base \
		-Wl,--subsystem,windows:4.0 -def $(top_srcdir)/Glide3x.def

CLEANFILES = glide2x.dll glide3x.dll

#.cpp.o:
#	$(CXX) $(CXXFLAGS) -c $< -o $@
endif #BUILD_WIN32DLL
#############################################################################################

libglide2xincludedir = $(includedir)/openglide
libglide2xinclude_HEADERS = \
sdk2_glide.h \
sdk2_3dfx.h \
sdk2_glidesys.h \
sdk2_glideutl.h \
sdk2_sst1vid.h

libglide2x_la_SOURCES = \
grguDepth.cpp \
grguMisc.cpp \
grgu3df.cpp \
grguDraw.cpp \
grguSstGlide.cpp \
grguFog.cpp \
grguTex.cpp \
grguLfb.cpp \
GLRender.cpp \
OGLFogTables.cpp \
OGLTextureTables.cpp \
OGLColorAlphaTables.cpp \
TexDB.cpp \
PGUTexture.cpp \
Glide.cpp \
GLExtensions.cpp \
PGTexture.cpp \
FormatConversion.cpp \
grguBuffer.cpp \
grguColorAlpha.cpp \
GLutil.cpp \
gsplash.cpp \
cfg.cpp \
log.cpp \
\
FormatConversion.h \
GLExtensions.h \
OpenGlide.h \
GLRender.h \
OGLTables.h \
PGTexture.h \
PGUTexture.h \
TexDB.h \
OGLShaders.h \
OGLFBO.h


# We substitute the libtool-specific library version in configure.in.
libglide2x_la_LDFLAGS = -no-undefined -version-info $(LIBVERSION) $(DLLFLAGS)

libglide2x_la_LIBADD = ./platform/linux/libplatform.la ./platform/sdl/libsdl.la ./platform/windows/libwindows.la

libglide3xincludedir = $(libglide2xincludedir)
libglide3xinclude_HEADERS = $(libglide2xinclude_HEADERS)
libglide3x_la_SOURCES = $(libglide2x_la_SOURCES) glide3x.cpp commonpb.cpp
libglide3x_la_LDFLAGS = $(libglide2x_la_LDFLAGS)
libglide3x_la_LIBADD = $(libglide2x_la_LIBADD)

install-data-hook:
	cd $(DESTDIR)$(includedir) && \
		$(LN_S) -f openglide/sdk2_glide.h glide.h

install-exec-hook:
	cd $(DESTDIR)$(libdir) && \
		$(LN_S) -f libglide2x.so libglide.so.2
