#!/bin/bash

set -e

# Create Workspace
mkdir -p build-wasm
cd build-wasm

# Clone Emscripten SDK
if [ ! -d emsdk ]; then
    git clone https://github.com/emscripten-core/emsdk.git
fi
cd emsdk

# Update Emscripten SDK
git pull
./emsdk install latest
./emsdk activate latest

# Use Emscripten SDK
. ./emsdk_env.sh

# Create Build Directory
cd ../
rm -rf build
mkdir build
cd build

# Configure Build
emcmake cmake -GNinja "$@" ../../

# Build
cmake --build .

# Bundle
cd ../
rm -rf dist
mkdir dist
cp build/minecraft.* dist
cp ../src/wasm_shell.html dist/minecraft.html
