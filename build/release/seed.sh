#!/bin/bash
# Writes build/seed.txt pinning a release of version as the compiler's seed,
# taking each archive's hash from the release's checksums.txt.
#
# usage: build/release/seed.sh <version> <checksums> <pin>
set -euo pipefail

version=$1
checksums=$2
pin=$3

archives=$(awk -v prefix="zam-$version-" 'index($2, prefix) == 1' "$checksums")
for platform in darwin-amd64.tar.gz darwin-arm64.tar.gz linux-amd64.tar.gz linux-arm64.tar.gz windows-amd64.zip windows-arm64.zip; do
    if ! awk -v archive="zam-$version-$platform" '$2 == archive { found = 1 } END { exit !found }' <<<"$archives"; then
        echo "no checksum for zam-$version-$platform in $checksums" >&2
        exit 1
    fi
done
{
    echo "# The published release the compiler is built by, and the SHA-256 of each of its"
    echo "# archives, as the release's checksums.txt lists them."
    echo "version $version"
    echo "$archives"
} >"$pin"
