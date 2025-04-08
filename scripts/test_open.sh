#!/bin/bash

cd build

cmake --build .

cd ../scripts/

gcc code.c

LD_PRELOAD=/home/mirelois/Documents/HasLab/Tese/prototype/build/libplaceholder.so ./a.out

