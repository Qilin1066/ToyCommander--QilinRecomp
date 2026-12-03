#!/bin/sh
# A release tag's version must be the one CMakeLists.txt gives the game, or
# the download's kit/VERSION (from the tag) and what `qilin --version` and
# the launcher's updater compare (from CMake) would disagree (as APB's
# workflows check):
#   tools/player-kit/check-tag.sh <toycommander|toyracer> <version>
set -eu
game=$1
version=$2
here=$(cd "$(dirname "$0")" && pwd)
cmake_lists="$here/../../CMakeLists.txt"
case "$game" in
toycommander) pattern='s/^project\(ToyCommanderQilinRecomp VERSION ([0-9]+\.[0-9]+\.[0-9]+) .*/\1/p' ;;
toyracer) pattern='s/^set\(QILIN_TOYRACER_VERSION ([0-9]+\.[0-9]+\.[0-9]+)\).*/\1/p' ;;
*) echo "unknown game '$game' (toycommander or toyracer)" >&2; exit 2 ;;
esac
cmake_version=$(tr -d '\r' < "$cmake_lists" | sed -nE "$pattern")
[ -n "$cmake_version" ] || { echo "check-tag: no version for $game in CMakeLists.txt" >&2; exit 1; }
[ "$version" = "$cmake_version" ] || { echo "check-tag: the tag says $game $version, CMakeLists.txt says $cmake_version" >&2; exit 1; }
echo "check-tag: $game $version is CMakeLists.txt's"
