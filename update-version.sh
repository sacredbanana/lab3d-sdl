#!/bin/bash

if [ $# -lt 3 ]; then
    echo "usage: $0 [major] [minor] [release]"
    exit 1
fi

major=$1
minor=$2
release=$3

cat <<EOF > version.cmake
set(LAB3D_VERSION_MAJOR $major)
set(LAB3D_VERSION_MINOR $minor)
set(LAB3D_VERSION_PATCH $release)
EOF

echo "$major.$minor.$release" > version.txt
