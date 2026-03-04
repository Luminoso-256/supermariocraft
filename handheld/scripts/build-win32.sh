#!/bin/bash

set -e

# Create Workspace
mkdir -p build-win32
cd build-win32

# Clone quasi-msys2
if [ ! -d quasi-msys2 ]; then
    git clone https://github.com/holyblackcat/quasi-msys2

    # Setup quasi-msys2
    cd quasi-msys2
    make install \
        _gcc \
        _angleproject \
        _zlib \
        _openal
    cd ../
fi
cd quasi-msys2

# Update quasi-msys2
git pull
make upgrade

# Use quasi-msys2
. env/all_quiet.src

# Create Build Directory
cd ../
rm -rf build
mkdir build
cd build

# Configure Build
cmake -GNinja "$@" ../../

# Build
cmake --build .

# Bundle
cd ../
rm -rf dist
mkdir dist
cp build/minecraft.exe dist
cp -r ../data dist/data
cp quasi-msys2/root/ucrt64/bin/*.dll dist
