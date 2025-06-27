#!/bin/bash

mkdir -p build/glide2x
cd build/glide2x
../../configure
make clean
make -j4
