#!/bin/bash
# Builds the compiler from its source with no Go: the seed build/seed.sh answers
# builds stage 1 from src/Main.zam, and stage 1 builds stage 2, the compiler,
# into dir, bin/bootstrap unless given, stamped as the release version when
# given. Both stages read the standard library and the runtime beside it in
# this checkout, and the target packs at $ZAM_PACKS, bin/packs unless set.
# Prints stage 2's path.
#
# usage: build/bootstrap.sh [dir [version]]
set -euo pipefail

cd "$(dirname "$0")/.."
dir=${1:-bin/bootstrap}
stamp=()
if [[ -n ${2:-} ]]; then
    stamp=(--version "$2")
fi
suffix=
case $(uname -s) in
MINGW* | MSYS* | CYGWIN*) suffix=.exe ;;
esac

seed=$(build/seed.sh)
export ZAM_STD=$PWD/src/std
export ZAM_PACKS=${ZAM_PACKS:-$PWD/bin/packs}
mkdir -p "$dir"
"$seed" build -o "$dir/stage1" src/Main.zam >&2
"$dir/stage1$suffix" build ${stamp[@]+"${stamp[@]}"} -o "$dir/stage2" src/Main.zam >&2
echo "$dir/stage2$suffix"
