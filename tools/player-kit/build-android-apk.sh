#!/bin/bash
# Builds the Android APK that recompiles the player's own disc on the phone:
# the game's runtime and the recompiler cross-built for Android (ARM64), zig's
# compiler for ARM64 Linux to compile the generated code there, and the app
# (tools/player-kit/android) that runs them (DeviceBuild.java).
#
#   build-android-apk.sh <version> <output folder>
#
# Writes <PACKAGE>-<version>-android.apk, one app for both games, Toy
# Commander and Toy Racer, as the desktop download is (ARM64, release, signed
# when QILIN_KEYSTORE is set; the disc the player chooses tells which game it
# is, and each game keeps its own build and saves), and
# <PACKAGE>-<version>-android-selftest.apk (the same app, x86_64, debug: CI's
# emulator check, LauncherActivity's qilin.selftest extra, which runs without
# ARM translation; under it zig's static compiler doesn't start) to the output
# folder.
#
# Environment:
#   ANDROID_HOME   the Android SDK, with build-tools 35.0.0 and platform 35
#   ANDROID_NDK    NDK r29 (29.0.14206865), the one the runtime is built with
#   DEVICE_ZIG     zig 0.17.1's executable for aarch64 Linux (checked by package-android.py)
#   DEVICE_ZIG_X86_64  the same for x86_64 Linux, for the self-test APK
#   ZSTD_LICENSE   zstd v1.5.7's LICENSE file (for LICENSES/libchdr)
#   QILIN_KEYSTORE, QILIN_KEYSTORE_PASSWORD, QILIN_KEY_ALIAS, QILIN_KEY_PASSWORD
#                  the release key (app/build.gradle); unset, the release APK is unsigned
set -euo pipefail
unset CDPATH  # (set, a relative cd can go to a folder of that name elsewhere and prints it: $(cd ... && pwd) would hold it twice)
[ $# = 2 ] || { echo "usage: $0 <version> <output folder>" >&2; exit 2; }
version=$1; out=$(mkdir -p "$2" && cd "$2" && pwd)
root=$(cd "$(dirname "$0")/../.." && pwd)
here=$root/tools/player-kit
builds=${QILIN_ANDROID_BUILD:-$root/build-android}

# This project's part: the games' archives, the runtime they share and the programs the APK carries.
kit_targets="toycommander_kit toyracer_kit qilin toycommander_android_link_check toyracer_android_link_check"

. "$here/games.sh"
case $version in
    *[!0-9.]*|"") code=1 ;;  # a development build
    *) IFS=. read -r major minor patch <<< "$version"
       code=$(( major * 1000000 + minor * 1000 + ${patch:-0} )) ;;
esac

stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT

# The runtime for one ABI, both games': build_kit <abi>
build_kit() {
    abi=$1
    build=$builds/$abi
    # shellcheck disable=SC2086
    "$here/try-again.sh" cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI="$abi" -DANDROID_PLATFORM=android-33 -DANDROID_STL=c++_static \
        -DQILIN_PLAYER_KIT=ON -DQILIN_WERROR=ON $KIT_CMAKE_ARGS
    # shellcheck disable=SC2086
    cmake --build "$build" --target $kit_targets --parallel "$(nproc)"
    if [ "$abi" = arm64-v8a ]; then
        cmake --build "$build" --target qilin_turnip qilin_turnip_probe --parallel "$(nproc)"
    fi
    # Each game's library as a phone links it (tools/player-kit/link_check.cpp for the lifted code): one Android can load.
    for game in $GAMES; do
        python3 "$here/check-android-libs.py" --ndk "$ANDROID_NDK" --abi "$abi" "$build/lib${game}_android_link_check.so"
    done
    rm -rf "$stage/licences-$abi"
    add_licences "$stage/licences-$abi" "$build" "$root"
}

# The Android project for one ABI, built with gradle's tasks: build_apk <abi> <zig> <tasks...>
build_apk() {
    abi=$1; zig=$2; shift 2
    build=$builds/$abi
    project=$stage/project-$abi
    # shellcheck disable=SC2086
    python3 "$here/package-android.py" "$build" --sdl "$build/_deps/sdl3-src" --licenses "$stage/licences-$abi" \
        --ndk "$ANDROID_NDK" --device-zig "$zig" --abi "$abi" --games $GAMES --output "$project"
    if [ "$abi" = x86_64 ]; then  # the self-test APK: its tracer, for a program the system call filter stops
        "$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/x86_64-linux-android33-clang" -O2 -Wall -Werror \
            "$here/android/selftest-trace.c" -o "$(find "$project" -type d -path "*jniLibs/x86_64")/libqilin_trace.so"
    fi
    cp "$build/_deps/sdl3-src/android-project/gradlew" "$project/"
    chmod +x "$project/gradlew"
    (cd "$project" && "$here/try-again.sh" ./gradlew --no-daemon --max-workers 2 -PqilinVersion="$version" -PqilinVersionCode="$code" \
        -PqilinNdk="$ANDROID_NDK" -PqilinAbi="$abi" -PqilinTitle="$TITLE" "$@")
}

build_kit arm64-v8a
build_apk arm64-v8a "$DEVICE_ZIG" assembleRelease
apks=$stage/project-arm64-v8a/app/build/outputs/apk
release=$apks/release/app-release.apk
[ -f "$release" ] || release=$apks/release/app-release-unsigned.apk
apk=$out/$PACKAGE-$version-android.apk
cp "$release" "$apk"
"$ANDROID_HOME/build-tools/35.0.0/zipalign" -c -P 16 4 "$apk"
if [ -n "${QILIN_KEYSTORE:-}" ]; then
    "$ANDROID_HOME/build-tools/35.0.0/apksigner" verify --print-certs "$apk"
fi
build_kit x86_64
build_apk x86_64 "$DEVICE_ZIG_X86_64" assembleDebug
cp "$stage/project-x86_64/app/build/outputs/apk/debug/app-debug.apk" "$out/$PACKAGE-$version-android-selftest.apk"
ls -l "$out"
