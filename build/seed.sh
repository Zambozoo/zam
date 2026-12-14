#!/bin/bash
# Prints the path of the zam that builds the compiler: $ZAM_SEED when set, else
# the published release build/seed.txt pins, its archive for this platform
# downloaded from $ZAM_RELEASES_URL, or zam's releases, checked against the
# SHA-256 pinned for it, and kept in zam's cache. The release is the one for
# the architecture zig targets, as the compiler's host is, which on Windows on
# Arm is not the x86 Git Bash runs as. It needs zig and curl, and on Windows,
# whose release is a zip, unzip or the tar.exe Windows ships, which reads zips
# where Git Bash's own tar does not.
#
# usage: build/seed.sh
set -euo pipefail

if [[ -n ${ZAM_SEED:-} ]]; then
    echo "$ZAM_SEED"
    exit 0
fi

cd "$(dirname "$0")/.."
pin=build/seed.txt
version=$(awk '$1 == "version" { print $2 }' "$pin")

case $(uname -s) in
Darwin) os=darwin ;;
Linux) os=linux ;;
MINGW* | MSYS* | CYGWIN*) os=windows ;;
*) echo "seed: no release is built for $(uname -s)" >&2 && exit 1 ;;
esac
host=$(zig env | sed -n 's/.*\.target = "\([^-"]*\)-.*/\1/p')
case $host in
aarch64) arch=arm64 ;;
x86_64) arch=amd64 ;;
*) echo "seed: no release is built for ${host:-the architecture zig env reports}" >&2 && exit 1 ;;
esac
extension=tar.gz
binary=zam
if [[ $os == windows ]]; then
    extension=zip
    binary=zam.exe
fi
archive=zam-$version-$os-$arch.$extension
want=$(awk -v archive="$archive" '$2 == archive { print $1 }' "$pin")
if [[ -z $want ]]; then
    echo "seed: $pin pins no checksum for $archive" >&2
    exit 1
fi

if [[ -n ${ZAM_CACHE_DIR:-} ]]; then
    cache=$ZAM_CACHE_DIR
elif [[ $os == darwin ]]; then
    cache=$HOME/Library/Caches/zam
elif [[ $os == windows ]]; then
    cache=$LOCALAPPDATA/zam
else
    cache=${XDG_CACHE_HOME:-$HOME/.cache}/zam
fi
dir=$cache/seed/$version-$os-$arch
if [[ -f $dir/$binary ]]; then
    echo "$dir/$binary"
    exit 0
fi

mkdir -p "$cache/seed"
staging=$(mktemp -d "$dir.tmp-XXXXXX")
trap 'rm -rf "$staging"' EXIT
releases=${ZAM_RELEASES_URL:-https://github.com/zambozoo/zam/releases/download}
curl -fsSL -o "$staging/$archive" "${releases%/}/$version/$archive"
if command -v sha256sum >/dev/null; then
    got=$(sha256sum <"$staging/$archive" | awk '{ print $1 }')
else
    got=$(shasum -a 256 <"$staging/$archive" | awk '{ print $1 }')
fi
if [[ $got != "$want" ]]; then
    echo "seed: $archive has checksum $got, not the $want $pin pins" >&2
    exit 1
fi

mkdir -p "$staging/seed"
if [[ $extension == zip ]]; then
    bsdtar=
    if [[ -n ${SYSTEMROOT:-} ]] && command -v cygpath >/dev/null; then
        bsdtar=$(cygpath -u "$SYSTEMROOT")/System32/tar.exe
    fi
    if command -v unzip >/dev/null; then
        unzip -q "$staging/$archive" -d "$staging/seed"
    elif [[ -n $bsdtar && -x $bsdtar ]]; then
        "$bsdtar" -xf "$(cygpath -w "$staging/$archive")" -C "$(cygpath -w "$staging/seed")"
    else
        echo "seed: unzip or Windows' tar.exe is needed to extract $archive" >&2
        exit 1
    fi
else
    tar -xzf "$staging/$archive" -C "$staging/seed"
fi
mv "$staging/seed" "$dir" 2>/dev/null || [[ -f $dir/$binary ]]
echo "$dir/$binary"
