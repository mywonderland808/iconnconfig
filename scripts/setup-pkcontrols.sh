#!/usr/bin/env bash
# Fetch the PKControls sibling repository and apply the Qt6 compatibility patch.
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
sibling="$(dirname "$root")/PKControls"

if [ ! -d "$sibling" ]; then
	git clone https://codeberg.org/dehnhardt/PKControls.git "$sibling"
fi

cd "$sibling"

if git apply --check --reverse "$root/patches/PKControls-qt6.patch" >/dev/null 2>&1; then
	echo "PKControls: Qt6 patch already applied"
elif git apply --check "$root/patches/PKControls-qt6.patch" >/dev/null 2>&1; then
	git apply "$root/patches/PKControls-qt6.patch"
	echo "PKControls: applied Qt6 patch"
else
	echo "PKControls: could not apply Qt6 patch, please inspect $sibling" >&2
	exit 1
fi
