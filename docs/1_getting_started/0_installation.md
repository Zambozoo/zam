# Installation
Zam compiles and links through `zig`, so it needs `zig` on the path. Homebrew and scoop install it along with zam.

## Mac and Linux
Zam is available through homebrew.
```
brew tap zambozoo/zam
brew install zam
zam -h
```

## Windows
Zam is available through scoop.
```
scoop bucket add zambozoo https://github.com/Zambozoo/scoop-zam
scoop install zam
zam -h
```

## Binary
Zam builds itself from this repository: the release `build/seed.txt` pins is downloaded, checked against its pinned checksum, and builds the compiler, which then builds itself.

Make sure you have the following installed:
* `zig`
* `bash` and `curl`, and on Windows `unzip` or the `tar.exe` Windows 10 and later ship
* `task`

Then fetch and build.
```
git clone https://github.com/zambozoo/zam
task bootstrap
bin/bootstrap/stage2 -h
```

This builds against the target packs in `bin/packs`, which `task packs` builds, or those `$ZAM_PACKS` names. `$ZAM_SEED` names a zam to build with in place of the pinned release.

## The Go compiler
The original compiler, written in Go, lives in [zam-golang](https://github.com/zambozoo/zam-golang). It can stand in for the pinned release as `$ZAM_SEED`.
