#!/bin/sh

## put together a self-contained build in build/$BUILDPATH, and also create a zip file

# safety
set -euxo pipefail
: "$1"

# platform
if [ "$1" = "linux" ]; then
    PLATFORM=linux-amd64
elif [ "$1" = "windows" ]; then
    PLATFORM=windows-amd64
else
    echo "invalid platform -- exiting!"
    exit
fi

# directory path/name
BUILDDIR=complacency-$(git describe)-$PLATFORM
BUILDPATH=build/$BUILDDIR
mkdir $BUILDPATH

# recompile all
make clean
make

# populate build directory
mkdir $BUILDPATH/assets
mkdir $BUILDPATH/charts
mkdir $BUILDPATH/config
mkdir $BUILDPATH/emulsion
mkdir $BUILDPATH/log
mkdir $BUILDPATH/results

cp bin/* $BUILDPATH
cp -r assets/* $BUILDPATH/assets
cp -r charts/* $BUILDPATH/charts
cp config/default/* $BUILDPATH/config
cp emulsion/* $BUILDPATH/emulsion

cp LICENSE.txt $BUILDPATH
cp README.md $BUILDPATH
cp CHANGELOG.md $BUILDPATH

cp MANUAL.pdf $BUILDPATH
cp CREDITS.md $BUILDPATH

# create zip file
cd build
zip -r $BUILDDIR.zip $BUILDDIR

echo "build finished without any errors!"
