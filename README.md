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
        - TMU improvements (2 TMUs to be tested)
        - Optimizations (WIP)
        - Glide3x (WIP)
        - Alpha/color/texture Combine functions (planned)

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
Note that the current focus is the win32 build and the modifications are tested in WINE, so the linux build is broken now, but will be fixed.

