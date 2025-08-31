#!/bin/bash

#export PATH=/opt/llvm-mingw/llvm-mingw-msvcrt/bin/:$PATH

mkdir -p build/glide3x_mingw
cd build/glide3x_mingw
../../configure --host=i686-w64-mingw32 --enable-glide3x --enable-config-utility
make clean
make -j4
