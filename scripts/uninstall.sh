#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"

if [ ! -f "$root/build/Makefile" ]; then
    echo "No build found. Run ./build.sh first." >&2
    exit 1
fi

echo "Removing files installed with the prefix configured in build/Makefile."
echo "User settings in ~/.config/iConnConfig are kept."
if [ "$(id -u)" -eq 0 ]; then
    make -C "$root/build" uninstall
else
    echo "Uninstalling with sudo..."
    sudo make -C "$root/build" uninstall
fi

echo "Done."
