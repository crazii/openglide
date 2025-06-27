#!/bin/bash

mkdir -p build/glide3x_mingw
cd build/glide3x_mingw
../../configure --host=i686-w64-mingw32 --enable-glide3x
make clean
make -j4
