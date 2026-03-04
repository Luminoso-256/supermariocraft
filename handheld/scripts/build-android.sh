#!/bin/sh

set -e

# Create Output Folder
rm -rf build-android
mkdir -p build-android/dist

# Build
cd project/android
./gradlew build

# Copy
find app/build/outputs/apk -name '*.apk' -exec cp {} ../../build-android/dist \;
