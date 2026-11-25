#!/bin/bash
# Compila las librerías nativas arm64 (necesita Android SDK con NDK 28.2.13676358 y CMake 3.22.1)
set -e
cd "$(dirname "$0")/.."
SDK=${ANDROID_HOME:-/opt/android-sdk}
$SDK/cmake/3.22.1/bin/cmake -S native -B build-arm64 -G Ninja \
  -DCMAKE_MAKE_PROGRAM=$SDK/cmake/3.22.1/bin/ninja \
  -DCMAKE_TOOLCHAIN_FILE=$SDK/ndk/28.2.13676358/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 -DCMAKE_BUILD_TYPE=Release
$SDK/cmake/3.22.1/bin/ninja -C build-arm64
