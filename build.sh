#!/bin/bash
# Build the Qt6 port. The upstream script used qmake (Qt5 on many systems)
# and did a plain git pull in PKControls, which discarded our local patch.
set -e

MYDIR=$(pwd)
RELEASE=$(grep "QCoreApplication::setApplicationVersion(\"" src/main.cpp \
	| grep -o "\([0-9.]\)\+")

echo "Building version $RELEASE"

# Fetch the sibling dependency and apply the Qt6/dark-mode patch if needed.
./scripts/setup-pkcontrols.sh

if [ "$1" == "build_deb" ]
then
	qmake6 iConnConfig.pro "PREFIX=$2"
else
	qmake6 iConnConfig.pro "PREFIX=${2:-/usr}"
fi
make -j"$(nproc)"
