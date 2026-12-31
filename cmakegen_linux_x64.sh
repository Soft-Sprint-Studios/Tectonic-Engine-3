#!/bin/bash

set -e

if [ ! -d "build_linux_x64" ]; then
    mkdir build_linux_x64
fi

cd build_linux_x64

echo "Configuring CMake..."
cmake -S .. -B . -DCMAKE_BUILD_TYPE=Release

echo "Building..."
cmake --build . -- -j$(nproc)

echo "Build complete."
