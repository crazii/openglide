# Openglide
OpenGLide is a Glide to OpenGL wrapper. It emulates a Voodoo board so you can run old Windows Glide games by translating Glide calls into OpenGL.

This repo is based from https://github.com/voyageur/openglide, with changes includes:

1. Maintainance and engineering: improve logging/configs/glextensions.
2. Glide improvement:
    - Client threading support.
    - Windowed & Fullscreen mode.
    - VSync  (WIP).
    - Compeleting features and bugfixes (WIP).

The code changes mantain compatibility with VC6, it stil can be built using vc6, to generate a win9x compatible dll.  
However, the recommended way to build win32 dll is:

``
./configure --host=i686-w64-mingw32
``

The minimal platform of this dll is not tested.
