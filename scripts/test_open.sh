#!/bin/bash

cd ..

cd build

cmake .. -DWITH_DEBUG_LOG=ON
cmake --build .

cd ../scripts/

gcc -g code.c

LD_PRELOAD=/home/mirelois/Documents/HasLab/Tese/prototype/build/libplaceholder.so ./a.out

