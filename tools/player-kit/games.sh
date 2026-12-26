# Shared metadata and kit layout. The release identity is separate from each
# title's build and save paths.
# The oldest macOS the download is for, which the README names and Finder checks (Info.plist): that of the
# command line tools the game is compiled with (Xcode 16's). check-macos.sh sees that no part needs a newer one.
MACOS_MINIMUM=14.5
. "$here/../game.conf"

game_list() { printf '%s\n' $GAMES | paste -sd ';' - | sed 's/;/; /g'; }

build_desktop_kit() (
    build_dir=$1
    destination=$2
    set -- qilin qilin_launcher
    for g in $GAMES; do set -- "$@" "${g}_kit" "${g}_kit_link_check"; done
    # (A number: without one, make starts a compiler for every file at once.)
    cmake --build "$build_dir" --target "$@" --parallel "$(nproc 2>/dev/null || sysctl -n hw.ncpu)"
    cmake --install "$build_dir" --component kit --prefix "$destination"
)

# The download READMEs share the release title and requirements.
fill() {
    sed -e "s|@TITLE@|$TITLE|g" -e "s|@REPO@|$REPO|g" -e "s|@RELEASE@|$RELEASE|g" \
        -e "s|@MACOS_MINIMUM@|$MACOS_MINIMUM|g" "$1"
}

# The licences of what every download holds, by component, into <lic>
# (LICENSES/, or the app's Contents/Resources/LICENSES):
#   add_licences <lic> <build dir> <source root>
# The project's own (all rights reserved); SDL3, Dear ImGui, Vulkan-Headers and volk (the
# launcher's and the game's); AMD FidelityFX FSR 1 and SMAA (the picture; MIT,
# as CMake fetched them); libchdr (the .chd reader) with what it bundles:
# LZMA, miniz, dr_flac (their licence texts are in their sources) and zstd's
# decompressor, taken under its BSD licence (ZSTD_LICENSE: that file from
# zstd's own repository); then the game's own (game.conf's game_licences,
# which must make every EXTRA_LICENCES file). The bundled compiler's are each
# script's own.
add_licences() {
    lic=$1; build=$2; src=$3
    mkdir -p "$lic/$PACKAGE" "$lic/SDL3" "$lic/Dear ImGui" "$lic/Vulkan-Headers" "$lic/volk" \
             "$lic/AMD FidelityFX FSR 1" "$lic/SMAA" "$lic/libchdr"
    cp "$src/LICENSE" "$lic/$PACKAGE/LICENSE.txt"
    cp "$build/_deps/sdl3-src/LICENSE.txt" "$lic/SDL3/"
    imgui=$(sed -n 's/^FETCHCONTENT_SOURCE_DIR_IMGUI:PATH=//p' "$build/CMakeCache.txt")
    [ -n "$imgui" ] || imgui="$build/_deps/imgui-src"
    cp "$imgui/LICENSE.txt" "$lic/Dear ImGui/"
    cp "$build/_deps/vulkanheaders-src/LICENSE.md" "$lic/Vulkan-Headers/" 2>/dev/null || cp "$build/_deps/vulkanheaders-src/LICENSE"* "$lic/Vulkan-Headers/"
    cp -R "$build/_deps/vulkanheaders-src/LICENSES" "$lic/Vulkan-Headers/"  # (LICENSE.md only names them)
    cp "$build/_deps/volk-src/LICENSE.md" "$lic/volk/"
    cp "$build/third_party/fsr1/LICENSE.txt" "$lic/AMD FidelityFX FSR 1/LICENSE.txt"
    cp "$build/third_party/smaa/LICENSE.txt" "$lic/SMAA/LICENSE.txt"
    chdr=$(sed -n 's/^FETCHCONTENT_SOURCE_DIR_LIBCHDR:PATH=//p' "$build/CMakeCache.txt")
    [ -n "$chdr" ] || chdr="$build/_deps/libchdr-src"
    cp "$chdr/LICENSE.txt" "$lic/libchdr/LICENSE.txt"
    cp "$chdr"/deps/lzma-*/LICENSE "$lic/libchdr/LZMA-LICENSE.txt"
    sed -n '/This is free and unencumbered/,/unlicense.org/p' "$chdr"/deps/miniz-*/miniz.c > "$lic/libchdr/miniz-LICENSE.txt"
    sed -n '/^This software is available as a choice/,$p' "$chdr/include/dr_libs/dr_flac.h" > "$lic/libchdr/dr_flac-LICENSE.txt"
    for f in miniz dr_flac; do [ -s "$lic/libchdr/$f-LICENSE.txt" ] || { echo "no licence text found for $f" >&2; exit 1; }; done
    cp "${ZSTD_LICENSE:?set ZSTD_LICENSE to zstd v1.5.7 LICENSE file}" "$lic/libchdr/zstd-LICENSE.txt"
    game_licences "$lic" "$build" "$src"
    printf '%s\n' "$EXTRA_LICENCES" | while IFS= read -r f; do
        [ -z "$f" ] || [ -s "$lic/$f" ] || { echo "game.conf's game_licences made no LICENSES/$f" >&2; exit 1; }
    done || exit 1
}

# write_game_txt <kit folder> <exe suffix> <compiler> [compiler arguments]
write_game_txt() (
    folder=$1 suffix=$2 compiler=$3 compiler_args=${4:-}
    mkdir -p "$folder/games"
    {
        printf 'game=%s\ntitle=%s\ngames=%s\n' "$DOWNLOAD" "$TITLE" "$(game_list)"
        printf 'package=%s\nrepo=%s\nrelease_tag_prefix=%s\nrelease_asset_prefix=%s-\n' "$PACKAGE" "$REPO" "$TAG_PREFIX" "$PACKAGE"
        printf 'input=file\ninput_extensions=cue;gdi;chd\ninput_noun=disc\n'
        printf "input_hint=Choose your disc's .cue file (with its .bin tracks beside it), its .gdi or its .chd.\n"
        printf 'identify={qilin} identify {input} --json --build {game:build}\n'
        game_steps
        printf 'compile_memory_mb=1200\nbuild_space_mb=2048\ncache_mb=2048\nrun_args={input}\n'
        # "Save crash report" once the game stopped with an error, with its newest F9 capture (its data folder's).
        printf 'crash_report=1\ncrash_captures=captures\n'
        printf 'data_folder=%s\ncompiler=%s\n' "$DATA_FOLDER" "$compiler"
        if [ -n "$compiler_args" ]; then printf 'compiler_args=%s\n' "$compiler_args"; fi
    } | game_txt_ends > "$folder/game.txt"
    for g in $GAMES; do
        game_details "$g"
        {
            printf 'title=%s\nexe=%s%s\nboot=%s\n' "$GAME_TITLE" "$EXE" "$suffix" "$BOOT"
            printf 'build=%s\nproduct=%s\ndisc_version=%s\n' "$BUILD_TITLE" "$PRODUCT" "$DISC_VERSION"
            printf 'ios_settings=QILIN_GAME=%s "QILIN_DISPLAY_NAME=%s" PRODUCT_NAME=%s\n' "$g" "$GAME_TITLE" "$EXE"
        } | game_txt_ends > "$folder/games/$g.txt"
    done
)
game_txt_ends() { if [ "${GAME_TXT_CRLF:-0}" = 1 ]; then sed 's/$/\r/'; else cat; fi; }

check_game_txt() (
    folder=$1 suffix=$2
    config_has() {
        tr -d '\r' < "$1" | grep -qxF "$2" || { echo "$1 lacks $2" >&2; exit 1; }
    }
    config_has "$folder/game.txt" "game=$DOWNLOAD"
    config_has "$folder/game.txt" "title=$TITLE"
    config_has "$folder/game.txt" "games=$(game_list)"
    config_has "$folder/game.txt" "repo=$REPO"
    config_has "$folder/game.txt" "release_tag_prefix=$TAG_PREFIX"
    config_has "$folder/game.txt" "release_asset_prefix=$PACKAGE-"
    config_has "$folder/game.txt" "data_folder=$DATA_FOLDER"
    config_has "$folder/game.txt" 'input_extensions=cue;gdi;chd'
    for g in $GAMES; do
        game_details "$g"
        config_has "$folder/games/$g.txt" "title=$GAME_TITLE"
        config_has "$folder/games/$g.txt" "exe=$EXE$suffix"
        config_has "$folder/games/$g.txt" "build=$BUILD_TITLE"
        [ -s "$folder/lib/lib${g}_kit.a" ] || exit 1
    done
    [ -s "$folder/lib/libqilin_runtime.a" ]
)
