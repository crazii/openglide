#!/bin/bash

#export PATH=/opt/llvm-mingw/llvm-mingw-msvcrt/bin/:$PATH

mkdir -p build/glide2x_mingw
cd build/glide2x_mingw
../../configure --host=i686-w64-mingw32
make clean
make -j4
