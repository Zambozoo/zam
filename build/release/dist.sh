#!/bin/bash
# Builds zam for version from its source, as build/bootstrap.sh does, and
# archives it with the standard library's sources in std and the runtime's in
# runtime beside it, as a release publishes it for platform: a zip on Windows,
# which scoop installs, and a gzipped tarball elsewhere. Prints the archive.
#
# usage: build/release/dist.sh <version> <platform>
set -euo pipefail

version=$1
platform=$2
cd "$(dirname "$0")/../.."

runtime=src/runtime
rm -rf dist/zam dist/zam.exe dist/std dist/runtime
mkdir -p dist/std dist/runtime
(cd src/std && cp -R ./*.yml codec crypto data io lang math sync test ../../dist/std/)
cp -R "$runtime/include" "$runtime/src" "$runtime/zam_lldb.py" dist/runtime/

zam=$(build/bootstrap.sh bin/dist "$version")
case $(uname -s) in
MINGW* | MSYS*)
    cp "$zam" dist/zam.exe
    archive=zam-$version-$platform.zip
    rm -f "$archive"
    (cd dist && 7z a "../$archive" zam.exe std runtime >/dev/null)
    ;;
*)
    cp "$zam" dist/zam
    archive=zam-$version-$platform.tar.gz
    tar -czf "$archive" -C dist zam std runtime
    ;;
esac
echo "$archive"
