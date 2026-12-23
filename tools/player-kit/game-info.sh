#!/bin/sh
# Release metadata and CI checks for this repository's combined download.
set -eu
unset CDPATH  # (set, a relative cd can go to a folder of that name elsewhere and prints it: $(cd ... && pwd) would hold it twice)
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
. "$here/../game.conf"

case "${1:-}" in
env)
    printf 'PACKAGE=%s\nTITLE=%s\nDISC=%s\nCHANGELOG=%s\n' "$PACKAGE" "$TITLE" "$RELEASE" "$CHANGELOG"
    ;;
notes)
    release_notes "${2:?version}"
    ;;
version)
    case "${GITHUB_REF:-}" in
    refs/tags/*)
        tag=${GITHUB_REF_NAME:?missing tag name}
        version=${tag#"$TAG_PREFIX"}
        cmake_version=$(tr -d '\r' < "$root/CMakeLists.txt" | sed -nE "$VERSION_SED")
        [ "$tag" = "$TAG_PREFIX$cmake_version" ] && [ -n "$cmake_version" ] ||
            { echo "game-info: tag $tag does not match CMake version $cmake_version" >&2; exit 1; }
        ;;
    *)
        version=$(cd "$root" && git describe --tags --always --match "${TAG_PREFIX}[0-9]*")
        version=${version#"$TAG_PREFIX"}
        ;;
    esac
    printf '%s\n' "$version"
    ;;
flag)
    case "${2:?name}" in
    CI_SANITIZE) echo "$CI_SANITIZE" ;;
    CI_TSAN) echo "$CI_TSAN" ;;
    *) echo "game-info: no flag $2" >&2; exit 2 ;;
    esac
    ;;
ci-checks)
    cd "$root"
    ci_checks
    ;;
*)
    echo "usage: game-info.sh env | notes <version> | version | flag <name> | ci-checks" >&2
    exit 2
    ;;
esac
