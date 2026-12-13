#!/bin/bash
# Build the Qt6 port in an out-of-source build directory.
set -e

MYDIR=$(pwd)
BUILD_DIR="$MYDIR/build"

# Fetch the sibling dependency and apply our Qt6/dark-mode patch if needed.
"$MYDIR/scripts/setup-pkcontrols.sh"

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

if [ "$1" == "build_deb" ]; then
    qmake6 "$MYDIR/iConnConfig.pro" "PREFIX=${2:-/usr}"
else
    qmake6 "$MYDIR/iConnConfig.pro" "PREFIX=${2:-/usr/local}"
fi
make -j"$(nproc)"

echo "Binary: $BUILD_DIR/iconnconfig"
