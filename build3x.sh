#!/bin/bash

mkdir -p build/glide3x
cd build/glide3x
../../configure --enable-glide3x --enable-config-utility
make clean
make -j4
