#!/bin/bash
set -e
IFS=''

if [ $# -lt 2 ]; then
    echo "usage: $0 [arch] [dist_dir]"
    exit 1
fi

export APPIMAGE_ARCH=$1
dist_dir=$2

if [ ! -d $dist_dir ]; then
    echo "$dist_dir does not exist"
fi

source=../..

export APP_VERSION=$(cat $source/version.txt)

build_dir=build/$APPIMAGE_ARCH
appdir=$build_dir/AppDir
appimage_build_dir=$build_dir/build

rm -rf $build_dir
mkdir -p $appdir

builder_base=build/appimage-builder

if [ -x $builder_base/squashfs-root/AppRun ]; then
    APPIMAGE_BUILDER=$builder_base/squashfs-root/AppRun
elif [ -x $builder_base/appimage-builder ]; then
    APPIMAGE_BUILDER=$builder_base/appimage-builder
else
    echo "appimage-builder not found"
    exit 1
fi

echo "BUILDER = $APPIMAGE_BUILDER"

dest=$appdir/opt/lab3d-sdl
icon_source=$source/icons/ken.png
icon_dest=$appdir/usr/share/icons

mkdir -p $dest $icon_dest

cp -a $dist_dir/libs/. $appdir/usr/lib/
cp -a $icon_source $icon_dest/kens-labyrinth.png
cp -a $dist_dir/ken $dist_dir/gamedata $dist_dir/ksmmidi.txt $icon_source $dest

$APPIMAGE_BUILDER --appdir=$appdir --build-dir=$appimage_build_dir --skip-tests
#rm *.zsync
#mv Kens-Labyrinth-$APP_VERSION-$APPIMAGE_ARCH.AppImage $dist_dir/Kens-Labyrinth-$APPIMAGE_ARCH.AppImage
