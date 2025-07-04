# Openglide
OpenGLide is a Glide to OpenGL wrapper. It emulates a Voodoo board so you can run old Windows Glide games by translating Glide calls into OpenGL.

This repo is based from https://github.com/voyageur/openglide, with changes includes:

1. Maintainance and engineering: improve logging/configs/glextensions.
2. Glide improvement:
    - Client threading support.
    - Windowed & Fullscreen mode with scale methods.
    - VSync.
    - Compeleting features and bugfixes (WIP).
        - glDrawArrays fix and other bugfixes
        - TMU improvements (2 TMUs tested)
        - Optimizations (WIP)
        - Glide3x (testing)
        - Alpha/color/texture Combine functions (planned)
        - LFB improvements (testing)
        - Napalm (investigating)
        - Shaders. shaders may greatly optimize CPU usage but current not planned.

The code still uses OpenGL 1.1 with extensions to support legacy platforms (retro PCs), and the code changes mantain compatibility with VC6, it stil can be built using vc6, to generate a win9x compatible dll.  
However, the recommended way to build win32 dll is:

``
./configure --host=i686-w64-mingw32
``  

The minimal platform of mingw32 build is not tested yet.  

To build the linux library, just use  
``
./configure
``  

There are 4 build scripts to help with the build: `build2x_mingw.sh` to build glide2x linux, `buildbuild2x_mingw.sh` to build mingw32.  
`build3x.sh` and `build3x_mingw.sh` likewise.

Note that the current focus is the win32 build and the modifications are tested in WINE, so the linux build is broken now, but will be fixed.

