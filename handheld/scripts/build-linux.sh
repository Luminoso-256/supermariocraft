#!/bin/sh

set -e

# Create Workspace
mkdir -p build-linux
cd build-linux

# Create Build Directory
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
cp build/minecraft dist
cp -r ../data dist/data
