#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
prefix="${1:-/usr/local}"

cd "$root"
echo "Building with PREFIX=$prefix"
./build.sh "$prefix"

if [ "$(id -u)" -eq 0 ]; then
    make -C "$root/build" install
else
    echo "Installing with sudo..."
    sudo make -C "$root/build" install
fi

echo "Installed: $prefix/bin/iconnconfig"
