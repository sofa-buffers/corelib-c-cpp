#!/usr/bin/env bash
# Creates the Conan package and builds the consumer against it.
# Requires: conan 2, cmake 3.15+ (for the toolchain file Conan writes).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
export CONAN_HOME="$WORK/home"

conan --version
conan profile detect
conan create "$HERE/../.." -s compiler.cppstd=20
version=$(conan inspect "$HERE/../.." | sed -n 's/^version: //p')
conan install --requires="sofa-buffers-corelib-c-cpp/$version" -s compiler.cppstd=20 \
    -g CMakeDeps -g CMakeToolchain -of "$WORK/conan"
for cxx in OFF ON; do
    cmake -S "$HERE" -B "$WORK/$cxx" -DCMAKE_BUILD_TYPE=Release -DCONSUMER_INSTALLED=ON \
        -DCONSUMER_CXX=$cxx -DCMAKE_TOOLCHAIN_FILE="$WORK/conan/conan_toolchain.cmake"
    cmake --build "$WORK/$cxx"
    "$WORK/$cxx/consumer"
done
echo "conan consumer test OK"
