#!/bin/bash

mkdir -p build/glide3x
cd build/glide3x
../../configure --enable-glide3x
make clean
make -j4
