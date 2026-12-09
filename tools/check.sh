#!/usr/bin/env bash
# Mercenaries - the standard check (DESIGN.md, "Checks").
#
# Headless, 210 s, scripted pad: Start twice passes the title, A every 3 s from
# 18 s to 150 s takes the menus' defaults (NEW GAME onwards) into the first
# level, inside the transport plane; Y stands the mercenary up from the bench,
# then the left stick walks him forward (with a turn) and X is pressed once.
#
# PASS:
# - the run reaches the timeout (no exit, no crash);
# - no unresolved indirect call and no stubbed address reached;
# - no game panic;
# - the level loaded (CharStat.ini opened);
# - frames still flipping at the end (no [HANG] left standing);
# - the picture changes after Y: the last dump differs from the one at 150 s.
# Frame dumps every 500 flips in work/check/fb; summary work/check/summary.txt.
#
# Usage: tools/check.sh [BIN]   (default bin/merc)
#   MERC_GAME_DIR   the game files (default ~/.local/share/mercenaries-native/game)
set -uo pipefail
MERC="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${1:-$MERC/bin/merc}"
GAME="${MERC_GAME_DIR:-$HOME/.local/share/mercenaries-native/game}"
OUT="$MERC/work/check"
rm -rf "$OUT"; mkdir -p "$OUT/fb" "$OUT/saves"
S="10000:start:200,13000:start:200"
for ((t = 18000; t <= 150000; t += 3000)); do S="$S,$t:a:200"; done
S="$S,155000:y:200,158000:y:200,161000:y:200,166000:lup:8000,175000:lup+lleft:2000,178000:lup:8000,188000:x:200,192000:lup:6000"
RECOMP_PAD_SCRIPT="$S" RECOMP_DEBUG="fb_dump=$OUT/fb/f,fb_dump_flips=500" \
    RECOMP_HANG_WATCHDOG=30 \
    timeout -s INT 210 "$BIN" --headless --game-dir "$GAME" --save-dir "$OUT/saves" \
    > "$OUT/run.log" 2>&1
rc=$?
L="$OUT/run.log"
fail=()
[[ $rc -eq 124 || $rc -eq 130 ]] || fail+=("exit $rc (expected the 210 s timeout)")
grep -q '\[CRASH\] signal' "$L" && fail+=("crash: $(grep -m1 -A1 '\[CRASH\] signal' "$L" | tail -1)")
grep -q 'Failed to resolve VA' "$L" && fail+=("unresolved calls: $(grep -o 'Failed to resolve VA 0x[0-9A-F]*' "$L" | sort -u | tr '\n' ' ')")
grep -q '^\[STUB\] unresolved' "$L" && fail+=("stubs reached: $(grep -o '^\[STUB\] unresolved 0x[0-9A-F]*' "$L" | sort -u | tr '\n' ' ')")
grep -q -i 'panic' "$L" && fail+=("game panic: $(grep -m1 -i 'panic' "$L")")
grep -q -i 'CharStat.ini' "$L" || fail+=("the level never loaded (no CharStat.ini)")
last_hang=$(grep '^\[HANG\]' "$L" | tail -1)
[[ -n "$last_hang" && "$last_hang" != *resumed* ]] && fail+=("flips stopped: $last_hang")
# The dump just before Y (the line logging the 150 s pad step) against the last.
y_line=$(grep -n 'PAD: t=150[0-9][0-9][0-9] ms' "$L" | head -1 | cut -d: -f1)
before=""
if [[ -n "$y_line" ]]; then
    before=$(head -n "$y_line" "$L" | grep -o "$OUT/fb/f[0-9]*\.bmp" | tail -1)
fi
last=$(ls "$OUT/fb"/*.bmp 2>/dev/null | tail -1)
if command -v compare >/dev/null && [[ -n "$before" && -n "$last" && "$before" != "$last" ]]; then
    moved=$(compare -metric AE -fuzz 5% "$before" "$last" null: 2>&1 | cut -d' ' -f1)
    [[ "${moved%%.*}" =~ ^[0-9]+$ ]] && (( ${moved%%.*} < 20000 )) \
        && fail+=("the picture after Y hardly changed ($moved pixels between $(basename "$before") and $(basename "$last"))")
elif command -v compare >/dev/null; then
    fail+=("no dump before Y and after it to compare (before='${before##*/}' last='${last##*/}')")
fi
{
    echo "merc check $(date -Is) $BIN"
    echo "frame dumps $(ls "$OUT/fb" | wc -l); before Y ${before##*/}; last ${last##*/}; changed ${moved:-?} px"
    if ((${#fail[@]})); then printf 'FAIL: %s\n' "${fail[@]}"; else echo PASS; fi
} | tee "$OUT/summary.txt"
((${#fail[@]} == 0))
