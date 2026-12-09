#!/usr/bin/env bash
# Configure (first time, or after a pin move) and build the Linux binary into
# bin/, against the pinned AntBox copy named by ANTBOX_PIN
# (../antbox-pinned-<pin> when present, else ../antbox checked out at ANTBOX_PIN;
# XBOXRECOMP_DIR overrides).
# SDL2, glslang and the other development files come from /usr, or from an
# unpacked sysroot named by MERC_SYSROOT.
# Usage: ./build.sh [ninja args...]     JOBS=N sets the job count (default 6)
set -euo pipefail
MERC="$(cd "$(dirname "$0")" && pwd)"
PIN="$(cut -c1-8 "$MERC/ANTBOX_PIN")"
TK="${XBOXRECOMP_DIR:-$MERC/../antbox-pinned-$PIN}"
[[ -n "${XBOXRECOMP_DIR:-}" || -d "$TK" ]] || TK="$MERC/../antbox"
S="${MERC_SYSROOT:-/usr}"
[[ -d "$S" ]] || S=/usr
B="${MERC_BUILD_DIR:-$MERC/build/linux}"
# Reconfigure when the toolkit tree changed (a pin move), so the build never
# keeps the old runtime (Maximum Chase's lesson, ANTBOX.md).
if [[ -f "$B/CMakeCache.txt" ]] && ! grep -qx "XBOXRECOMP_DIR:PATH=$TK" "$B/CMakeCache.txt"; then
    rm -rf "$B"
fi
if [[ ! -f "$B/build.ninja" ]]; then
    SYS=()
    if [[ "$S" != /usr ]]; then
        SYS=(-DSDL2_DIR="$S/lib/x86_64-linux-gnu/cmake/SDL2"
             -Dglslang_DIR="$S/lib/x86_64-linux-gnu/cmake/glslang"
             -DCMAKE_PREFIX_PATH="$S"
             -DCMAKE_C_FLAGS="-isystem $S/include/x86_64-linux-gnu"
             -DCMAKE_CXX_FLAGS="-isystem $S/include/x86_64-linux-gnu")
    fi
    cmake -S "$MERC" -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
        -DXBOXRECOMP_DIR="$TK" -DMERC_BIN_DIR="${MERC_BIN_DIR:-$MERC/bin}" \
        -DCMAKE_C_COMPILER=clang-20 -DCMAKE_CXX_COMPILER=clang++-20 \
        -DCMAKE_EXE_LINKER_FLAGS=--ld-path=/usr/lib/llvm-20/bin/ld.lld \
        "${SYS[@]}"
fi
nice ninja -C "$B" -j"${JOBS:-6}" "$@"
