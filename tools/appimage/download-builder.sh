#!/bin/sh
set -e
IFS=

output=$1
outdir=`dirname $output`

mkdir -p $outdir

echo "Downloading appimage-builder to $output"
host_arch=`uname -m`
curl --fail --location --retry 3 \
    https://github.com/AppImageCrafters/appimage-builder/releases/download/v1.1.0/appimage-builder-1.1.0-${host_arch}.AppImage \
    --output $output

chmod +x $output

if [ "$APPIMAGE_EXTRACT_AND_RUN" -gt 0 ]; then
    cd $outdir
    echo "Extracting appimage-builder..."
    ./`basename $output` --appimage-extract >/dev/null
fi
