#!/bin/sh
# Checks a game's Windows download as a player gets it (CI, after package.sh):
#   tools/player-kit/check-windows.sh <download.zip> <version>
# The files the launcher needs, the runtime's headers and every licence
# (tools/game.conf's KIT_HEADERS and EXTRA_LICENCES too), kit/VERSION,
# kit/files.txt naming every file and nothing else, and game.txt's names for
# this game's releases.
set -eu
unset CDPATH  # (set, a relative cd can go to a folder of that name elsewhere and prints it: $(cd ... && pwd) would hold it twice)
[ $# -eq 2 ] || { echo "usage: tools/player-kit/check-windows.sh <download.zip> <version>" >&2; exit 2; }
zip=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
version=$2
here=$(cd "$(dirname "$0")" && pwd)
. "$here/games.sh"
fail() { echo "check-windows: $*" >&2; exit 1; }
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT

unzip -q "$zip" -d "$scratch/unpacked"
top="$scratch/unpacked/$PACKAGE"
[ -d "$top" ] || fail "the zip holds no $PACKAGE folder"
for f in "Play $TITLE.exe" README.txt kit/qilin.exe kit/lib/icon.o \
         kit/build-flags.txt kit/game.txt kit/files.txt kit/VERSION kit/toolchain/bin/x86_64-w64-mingw32-clang++.exe \
         "LICENSES/$PACKAGE/LICENSE.txt" LICENSES/SDL3/LICENSE.txt "LICENSES/Dear ImGui/LICENSE.txt" \
         LICENSES/Vulkan-Headers/LICENSES/Apache-2.0.txt LICENSES/Vulkan-Headers/LICENSES/MIT.txt \
         LICENSES/volk/LICENSE.md "LICENSES/AMD FidelityFX FSR 1/LICENSE.txt" LICENSES/SMAA/LICENSE.txt \
         LICENSES/libchdr/LICENSE.txt LICENSES/libchdr/zstd-LICENSE.txt; do
    [ -f "$top/$f" ] || fail "missing: $f"
done
for h in $KIT_HEADERS; do [ -f "$top/kit/include/$h" ] || fail "missing: kit/include/$h"; done
printf '%s\n' "$EXTRA_LICENCES" | while IFS= read -r f; do
    [ -z "$f" ] || [ -s "$top/LICENSES/$f" ] || fail "missing: LICENSES/$f"
done || exit 1
[ -n "$(ls "$top/LICENSES/llvm-mingw")" ] && [ -n "$(ls "$top/LICENSES/Vulkan-Headers")" ] || fail "a licence folder is empty"
[ "$(tr -d '\r' < "$top/kit/VERSION")" = "$version" ] || fail "kit/VERSION isn't $version"
tr -d '\r' < "$top/kit/game.txt" > "$scratch/game.txt"
check_game_txt "$top/kit" .exe || fail "invalid game definitions"
grep -qxF 'compiler=toolchain/bin/x86_64-w64-mingw32-clang++.exe' "$scratch/game.txt" || fail "wrong compiler"
# files.txt names every file, and only those.
(cd "$top" && find . -type f | sed 's|^\./||' | LC_ALL=C sort) > "$scratch/present.txt"
tr -d '\r' < "$top/kit/files.txt" | LC_ALL=C sort > "$scratch/listed.txt"
diff "$scratch/listed.txt" "$scratch/present.txt" || fail "kit/files.txt doesn't match the files"
cat "$scratch/game.txt"
echo "check-windows: $(basename "$zip") is good ($(wc -l < "$scratch/listed.txt") files)"
