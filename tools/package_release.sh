#!/usr/bin/env bash
# Builds the Windows x64 release of ELYMON: one file that needs nothing but Windows.
#
#   bash tools/package_release.sh [--suffix beta] [--skip-tests]
#
# Output:  dist/ELYMON-v<VERSION>[-<suffix>]/ELYMON-v<VERSION>[-<suffix>]-Windows-x64.exe   (nothing else in there)
# VERSION comes from project(... VERSION x.y.z) in CMakeLists.txt; no suffix means a final release.
#
# Needs the MSYS2 UCRT64 toolchain on PATH (gcc, g++, cmake, ninja, objdump), like the normal build.
# data/ and assets/ are packed into the exe and raylib, GLFW and the GCC runtime are linked statically
# (ELYMON_SINGLE_EXE, cmake/SingleExe.cmake). Any failed check stops the script before the exe reaches dist/.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

SUFFIX=""
TESTS=1
while [ $# -gt 0 ]; do
    case "$1" in
        --suffix) SUFFIX="${2-}"; shift 2 ;;
        --skip-tests) TESTS=0; shift ;;
        *) echo "unknown option: $1" >&2; exit 2 ;;
    esac
done
fail() { echo "ERROR: $*" >&2; exit 1; }

VERSION="$(sed -n 's/^[[:space:]]*VERSION \([0-9][0-9.]*\)[[:space:]]*$/\1/p' CMakeLists.txt | head -n 1)"
[ -n "$VERSION" ] || fail "cannot read VERSION from CMakeLists.txt"
LABEL="v${VERSION}${SUFFIX:+-$SUFFIX}"
BUILD="build/package"
STAGE="dist/ELYMON-$LABEL"
FINAL="$STAGE/ELYMON-$LABEL-Windows-x64.exe"
command -v gcc >/dev/null || fail "gcc not found: run from the MSYS2 UCRT64 shell (or add C:/msys64/ucrt64/bin to PATH)"
echo "== ELYMON $LABEL"

# --- 1. Release build: assets inside, static libraries, no dev shortcuts, no console window ---
EXTRA=()
# Reuse an already downloaded nlohmann_json (offline packaging) when the normal build has one.
if [ -d build/release/_deps/nlohmann_json-src ]; then
    EXTRA+=("-DFETCHCONTENT_SOURCE_DIR_NLOHMANN_JSON=$ROOT/build/release/_deps/nlohmann_json-src")
fi
cmake -S . -B "$BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ \
    -DELYMON_SINGLE_EXE=ON -DELYMON_BUILD_TESTS=ON -DELYMON_DEV_TOOLS=OFF -DELYMON_HIDE_CONSOLE=ON \
    -DELYMON_VERSION_SUFFIX="$SUFFIX" "${EXTRA[@]}"
cmake --build "$BUILD"

WORK="$ROOT/$BUILD/release-check"
rm -rf "$WORK"
mkdir -p "$WORK"

# --- 2. The whole test suite on the packed files, in empty folders, with only Windows on PATH ---
unset ELYMON_TEST_ONLY ELYMON_DUMP_SOUNDS  # left over in the shell, they would run a fraction of it
if [ "$TESTS" -eq 1 ]; then
    for part in 0 1 2 3 4 5 6 7; do
        dir="$WORK/part$part"
        mkdir -p "$dir"
        (cd "$dir" && TMP="$(cygpath -w "$dir")" TEMP="$(cygpath -w "$dir")" ELYMON_TEST_PART="$part/8" \
            PATH="/c/Windows/System32:/c/Windows" "$ROOT/$BUILD/elymon_tests.exe" > "$WORK/part$part.log" 2>&1) &
        if [ $((part % 4)) -eq 3 ]; then wait; fi  # four at a time: each takes up to 700 MB
    done
    if grep -h "FAIL" "$WORK"/part*.log >&2; then fail "tests failed"; fi
    [ "$(cat "$WORK"/part*.log | grep -c ' checks, 0 failures')" -eq 8 ] || fail "a test part did not finish (see $WORK)"
    echo "Tests        : $(cat "$WORK"/part*.log | awk '/ checks, 0 failures/ {n += $1} END {print n}') checks, 0 failures (files inside the exe)"
fi

# --- 3. The exe itself ---
EXE="$WORK/ELYMON.exe"
strip -s -o "$EXE" "$BUILD/ELYMON.exe"

IMPORTS="$(objdump -p "$EXE" | tr -d '\r' | sed -n 's/^[[:space:]]*DLL Name: //p' | sort -fu)"
[ -n "$IMPORTS" ] || fail "cannot read the DLL list of the exe"
for dll in $IMPORTS; do
    case "${dll,,}" in
        kernel32.dll | user32.dll | gdi32.dll | shell32.dll | winmm.dll | opengl32.dll | api-ms-win-crt-*) ;;
        *) fail "the exe needs $dll, which is not part of every Windows 10/11" ;;
    esac
done

# The bundle in the exe = the files in the project now, all of them.
PACKED="$("$BUILD/pack_assets.exe" "$ROOT" "$WORK/assets.bin" | tr -d '\r' | sed -n 's/^pack_assets: \([0-9]*\) files.*/\1/p')"
SOURCES="$( (find data -type f -name '*.json'; find assets -type f ! -name '.gitkeep') | wc -l)"
[ "$PACKED" -eq "$SOURCES" ] || fail "$PACKED files packed, $SOURCES in data/ and assets/"
objcopy -O binary --only-section=.rsrc "$EXE" "$WORK/rsrc.bin"
OFFSET="$(LC_ALL=C grep -obUaP 'ELYM\x01\x00\x00\x00' "$WORK/rsrc.bin" | head -n 1 | cut -d: -f1 || true)"
[ -n "$OFFSET" ] || fail "no asset bundle in the exe"
cmp -n "$(stat -c %s "$WORK/assets.bin")" -i "$OFFSET:0" "$WORK/rsrc.bin" "$WORK/assets.bin" || fail "the exe carries old assets"
LC_ALL=C grep -qUaP 'G\x00L\x00F\x00W\x00_\x00I\x00C\x00O\x00N\x00' "$WORK/rsrc.bin" || fail "no icon in the exe"
# Properties > Details (UTF-16, so without its zero bytes).
tr -d '\000' < "$WORK/rsrc.bin" | LC_ALL=C grep -qaF "FileVersion${LABEL#v}" || fail "the exe does not say it is version ${LABEL#v}"
if LC_ALL=C grep -qUaiP '[\\/]Users[\\/]' "$EXE"; then fail "the exe contains a path of this computer"; fi

# --- 4. dist/ ---
rm -rf "$STAGE"
mkdir -p "$STAGE"
cp "$EXE" "$FINAL"

if [ "$TESTS" -eq 0 ]; then echo "Tests        : SKIPPED - do not publish this file"; fi
echo "Windows DLLs : $(echo $IMPORTS)"
echo "Packed files : $PACKED"
echo "Release      : $FINAL ($(du -h "$FINAL" | cut -f1))"
echo "SHA-256      : $(sha256sum "$FINAL" | cut -d' ' -f1)"
