#!/usr/bin/env bash
# Usage: test/consumer/run.sh [cmake]
# The C consumer needs CMake 3.10, the C++20 one 3.12.
set -euo pipefail
CMAKE=${1:-cmake}
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$HERE/../..
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

version=$("$CMAKE" --version | awk 'NR==1 {print $3}')
echo "== consumer test with CMake $version"

# A newer compiler's new warning must not stop a user's build.
no_werror() { # <dir>
    if grep -r --include=flags.make -e '-Werror' "$1"; then
        echo "FAIL: a consumer build compiles the corelib with -Werror"; return 1
    fi
}

build() { # <dir> <cmake args...>
    local dir=$1; shift
    mkdir -p "$dir"
    (cd "$dir" && "$CMAKE" "$@" >configure.log 2>&1) || { cat "$dir/configure.log"; return 1; }
    "$CMAKE" --build "$dir" >"$dir/build.log" 2>&1 || { cat "$dir/build.log"; return 1; }
}

# A pure C project must not need a C++ compiler.
echo "-- C, add_subdirectory"
CXX=/bin/false build "$WORK/c" "$HERE"
"$WORK/c/consumer"
no_werror "$WORK/c"
if [ -e "$WORK/c/_deps" ]; then
    echo "FAIL: embedding the corelib fetched third-party sources"; exit 1
fi

echo "-- C, installed package"
(mkdir -p "$WORK/lib" && cd "$WORK/lib" &&
    "$CMAKE" -DSOFAB_BUILD_TESTS=OFF -DSOFAB_ENABLE_BENCH=OFF \
        -DCMAKE_INSTALL_PREFIX="$WORK/prefix" "$ROOT" >configure.log 2>&1) || { cat "$WORK/lib/configure.log"; exit 1; }
"$CMAKE" --build "$WORK/lib" --target install >"$WORK/lib/build.log" 2>&1 || { cat "$WORK/lib/build.log"; exit 1; }
no_werror "$WORK/lib"
CXX=/bin/false build "$WORK/pkg" -DCONSUMER_INSTALLED=ON -DCMAKE_PREFIX_PATH="$WORK/prefix" "$HERE"
"$WORK/pkg/consumer"

if [ "$(printf '3.12\n%s\n' "$version" | sort -V | head -n1)" = 3.12 ]; then
    echo "-- C++20 wrapper, add_subdirectory"
    build "$WORK/cxx" -DCONSUMER_CXX=ON "$HERE"
    "$WORK/cxx/consumer"
fi
echo "consumer test OK"
