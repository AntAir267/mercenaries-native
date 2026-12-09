#!/usr/bin/env bash
# Mercenaries - bring-up boot: run headless for SECS seconds, Start pressed every
# 3 s from 10 s on, frame dumps every FLIPS flips, then a short summary of what
# the log shows (crash, unresolved calls, stubs reached, panics, flips, files
# opened). Not a pass/fail check yet: the check comes once the game reaches a
# fixed point (DESIGN.md, "Tiers").
#
# Usage: tools/boot.sh NAME [SECS] [BIN]     (default 90 s, bin/merc)
#   MERC_GAME_DIR   the game files (default ~/.local/share/mercenaries-native/game)
#   FLIPS           frame-dump interval in flips (default 300)
#   EXTRA env vars pass through (RECOMP_*).
# Output: work/runs/NAME/{run.log,summary.txt,fb/}
set -uo pipefail
MERC="$(cd "$(dirname "$0")/.." && pwd)"
NAME="${1:?usage: tools/boot.sh NAME [SECS] [BIN]}"
SECS="${2:-90}"
BIN="${3:-$MERC/bin/merc}"
GAME="${MERC_GAME_DIR:-$HOME/.local/share/mercenaries-native/game}"
OUT="$MERC/work/runs/$NAME"
rm -rf "$OUT"; mkdir -p "$OUT/fb" "$OUT/saves"
S=""
for ((t = 10000; t < SECS * 1000; t += 3000)); do S="$S${S:+,}$t:start:200"; done
RECOMP_PAD_SCRIPT="${RECOMP_PAD_SCRIPT:-$S}" \
RECOMP_DEBUG="${RECOMP_DEBUG:-fb_dump=$OUT/fb/f,fb_dump_flips=${FLIPS:-300}}" \
RECOMP_HANG_WATCHDOG="${RECOMP_HANG_WATCHDOG:-20}" \
    timeout -s INT "$SECS" "$BIN" --headless --game-dir "$GAME" --save-dir "$OUT/saves" \
    > "$OUT/run.log" 2>&1
rc=$?
L="$OUT/run.log"
{
    echo "merc boot $NAME $(date -Is) $BIN exit=$rc (124/130 = ran to the ${SECS} s timeout)"
    grep -m1 -A3 '\[CRASH\] signal' "$L"
    grep -o 'Failed to resolve VA 0x[0-9A-F]*' "$L" | sort | uniq -c | head
    grep -o '^\[STUB\][^,]*' "$L" | sort | uniq -c | head -20
    grep -m3 -i 'panic\|assert' "$L"
    echo "flips logged: $(grep -c '\[GPU\] flip' "$L"); frame dumps: $(ls "$OUT/fb" | wc -l)"
    echo "last [HANG] line: $(grep '^\[HANG\]' "$L" | tail -1)"
    echo "files opened (first 15):"
    grep -o -E '[A-Za-z]:\\\\[^ "]+|[dD]:\\[^ "]+' "$L" | awk '!seen[$0]++' | head -15
    echo "last 15 lines:"
    tail -15 "$L"
} > "$OUT/summary.txt" 2>&1
cat "$OUT/summary.txt"
