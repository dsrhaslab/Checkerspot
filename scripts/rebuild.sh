#!/bin/bash

cd ..

rm -rf build

mkdir build

cd build

cmake .. -DWITH_DEBUG_LOG=ON
cmake --build .

