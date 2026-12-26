#!/usr/bin/env bash
# Mercenaries - the standard check (DESIGN.md, "Checks").
#
# Headless, 210 s, scripted pad: Start twice passes the title, A every 3 s from
# 18 s to 150 s takes the menus' defaults (NEW GAME onwards) into the first
# level, inside the transport plane; Y stands the mercenary up from the bench,
# then the left stick walks him forward (with a turn) and X is pressed once.
#
# A slow start can miss both timed Starts and sit at the title (1 of 4 T7 runs, 2026-12-21). So if the
# level hasn't begun to load by 36 s of pad time (30-33 s in a good run), Start is pressed every 4 s
# until it does (RECOMP_PAD_LIVE). A run on time never gets an extra press.
#
# PASS:
# - the run reaches the timeout (no exit, no crash);
# - no unresolved indirect call and no stubbed address reached;
# - no game panic;
# - the level loaded (CharStat.ini opened);
# - frames still flipping at the end: no [HANG] left standing (AntBox reports after 10 s without a
#   flip; a longer load that ends is only noted), and the last new picture at most 20 s old
#   (the run-check helper). A freeze in about the last 10 s of the run still passes;
# - the picture changes after Y: the last dump differs from the one at 150 s.
# Frame dumps every 500 flips (about 8 s) in work/check/fb; summary work/check/summary.txt.
#
# Usage: tools/check.sh [BIN [GAME]]   (default bin/merc, and MERC_GAME_DIR or ~/.local/share/mercenaries-native/game)
# The game's log is work/check/run.log. Without the run-check helper or ImageMagick's `compare`, plainer tests
# stand in: the flip count must rise, and the dumps must differ byte for byte.
#   MERC_CHECK_OUT  the output folder (default work/check); its old results are removed first
#   RECOMP_DEBUG    added to the check's own settings, e.g. crash_test=hang:195 to prove the hang test
#   MERC_SKIP_START  leave out the two timed Starts, to prove the extra ones work
# Run one copy at a time on a PC: the pad script is timed, and a starved run misses the menus.
# Release-move extras (tools/look.sh, tools/deck-frames.sh; .t7-needs "release-check"):
#   MERC_LOOK_REF   a reference picture: the dump before Y must stay within MERC_LOOK_MAX (20000)
#                   pixels of it (5% fuzz), else the run ends with exit 3 (DRIFT) if nothing
#                   else failed. Measured between GPUs, that dump differs by under 1,000 pixels.
#   MERC_LOOK_SAVE  copy the dump before Y there (to make a reference from a known-good run)
#   MERC_NO_DUMPS   no frame dumps (and no picture tests): a run for timing
#   MERC_FRAMETIME  write AntBox's per-flip frame-time CSV there (RECOMP_TRACE=frametime)
set -uo pipefail
MERC="$(cd "$(dirname "$0")/.." && pwd)"
BIN="${1:-$MERC/bin/merc}"
GAME="${2:-${MERC_GAME_DIR:-$HOME/.local/share/mercenaries-native/game}}"
OUT="${MERC_CHECK_OUT:-$MERC/work/check}"
RUN_CHECK=""; [[ -f "$MERC/tools/farm.env" ]] && . "$MERC/tools/farm.env"
rm -rf "$OUT/fb" "$OUT/saves" "$OUT/run.log" "$OUT/summary.txt"; mkdir -p "$OUT/fb" "$OUT/saves"
S="10000:start:200,13000:start:200,"
[[ -n "${MERC_SKIP_START:-}" ]] && S=""
S="${S}18000:a:200"
for ((t = 21000; t <= 150000; t += 3000)); do S="$S,$t:a:200"; done
S="$S,155000:y:200,158000:y:200,161000:y:200,166000:lup:8000,175000:lup+lleft:2000,178000:lup:8000,188000:x:200,192000:lup:6000"
DBG="fb_dump=$OUT/fb/f,fb_dump_flips=500"
[[ -n "${MERC_NO_DUMPS:-}" ]] && DBG=""
[[ -n "${RECOMP_DEBUG:-}" ]] && DBG="${DBG:+$DBG,}$RECOMP_DEBUG"
TRACE=()
[[ -n "${MERC_FRAMETIME:-}" ]] && TRACE=(RECOMP_TRACE="frametime=$MERC_FRAMETIME")
LIVE="$OUT/pad-live.txt"; : > "$LIVE"; : > "$OUT/run.log"
press_start_until_level() {   # the pad's own clock is the last "PAD: t=N ms" in the log
    local t
    while sleep 2; do
        grep -q -i 'CharStat.ini' "$OUT/run.log" && return
        t=$(grep -o 'PAD: t=[0-9]*' "$OUT/run.log" | tail -1); t=${t##*=}
        (( ${t:-0} >= 36000 && ${t:-0} < 120000 )) || continue
        echo "start:200" >> "$LIVE"; sleep 2
    done
}
press_start_until_level & watcher=$!
env "${TRACE[@]}" RECOMP_PAD_LIVE="$LIVE" RECOMP_PAD_SCRIPT="$S" RECOMP_DEBUG="$DBG" \
    RECOMP_HANG_WATCHDOG=10 \
    timeout -s INT 210 "$BIN" --headless --game-dir "$GAME" --save-dir "$OUT/saves" \
    > "$OUT/run.log" 2>&1
rc=$?
kill "$watcher" 2>/dev/null; wait "$watcher" 2>/dev/null
L="$OUT/run.log"
touch "$L"   # the real end of the run: a frozen game may have stopped logging too
fail=()
[[ $rc -eq 124 || $rc -eq 130 ]] || fail+=("exit $rc (expected the 210 s timeout)")
grep -q '\[CRASH\] signal' "$L" && fail+=("crash: $(grep -m1 -A1 '\[CRASH\] signal' "$L" | tail -1)")
grep -q 'Failed to resolve VA' "$L" && fail+=("unresolved calls: $(grep -o 'Failed to resolve VA 0x[0-9A-F]*' "$L" | sort -u | tr '\n' ' ')")
grep -q '^\[STUB\] unresolved' "$L" && fail+=("stubs reached: $(grep -o '^\[STUB\] unresolved 0x[0-9A-F]*' "$L" | sort -u | tr '\n' ' ')")
grep -q -i 'panic' "$L" && fail+=("game panic: $(grep -m1 -i 'panic' "$L")")
grep -q -i 'CharStat.ini' "$L" || fail+=("the level never loaded (no CharStat.ini)")
last_hang=$(grep '^\[HANG\]' "$L" | tail -1)
[[ -n "$last_hang" && "$last_hang" != *resumed* ]] && fail+=("flips stopped: $last_hang")
if [[ -n "${MERC_NO_DUMPS:-}" ]]; then frames=(--no-frames); else frames=(--dumps "$OUT/fb" --fresh 20); fi
if [[ -x "$RUN_CHECK" ]]; then
    hang=$("$RUN_CHECK" "$L" "${frames[@]}" --allow-resumed 2>&1) || fail+=("${hang:-run-check gave no answer}")
else
    # The last three flip counts the same: frozen, even too late for the watchdog.
    flips=$(grep -o '^\[FRAME\] flip [0-9]*' "$L" | grep -o '[0-9]*$' | tail -3)
    [[ -n "$flips" ]] || flips=$(grep -o ': frame at flip [0-9]*' "$L" | grep -o '[0-9]*$' | tail -3)
    (( $(wc -w <<< "$flips") == 3 && $(sort -u <<< "$flips" | wc -l) > 1 )) \
        || fail+=("no new frames at the end (flip counts: ${flips//$'\n'/ })")
    if [[ -z "${MERC_NO_DUMPS:-}" ]]; then
        same=$(ls "$OUT/fb"/*.bmp 2>/dev/null | tail -3 | xargs -r cksum | awk '{print $1 $2}' | uniq | wc -l)
        (( same > 1 )) || fail+=("the picture stopped changing: the last three dumps are the same or missing")
    fi
fi
# The dump just before Y (the line logging the 150 s pad step) against the last.
y_line=$(grep -n 'PAD: t=150[0-9][0-9][0-9] ms' "$L" | head -1 | cut -d: -f1)
before=""
if [[ -n "$y_line" ]]; then
    before=$(head -n "$y_line" "$L" | grep -o "$OUT/fb/f[0-9]*\.bmp" | tail -1)
fi
last=$(ls "$OUT/fb"/*.bmp 2>/dev/null | tail -1)
look=""
if [[ -n "${MERC_NO_DUMPS:-}" ]]; then
    :
elif command -v compare >/dev/null && [[ -n "$before" && -n "$last" && "$before" != "$last" ]]; then
    moved=$(compare -metric AE -fuzz 5% "$before" "$last" null: 2>&1 | cut -d' ' -f1)
    [[ "${moved%%.*}" =~ ^[0-9]+$ ]] && (( ${moved%%.*} < 20000 )) \
        && fail+=("the picture after Y hardly changed ($moved pixels between $(basename "$before") and $(basename "$last"))")
    [[ -n "${MERC_LOOK_SAVE:-}" ]] && cp "$before" "$MERC_LOOK_SAVE"
    if [[ -n "${MERC_LOOK_REF:-}" ]]; then
        if [[ ! -f "$MERC_LOOK_REF" ]]; then
            fail+=("look reference missing: $MERC_LOOK_REF")
        else
            drift=$(compare -metric AE -fuzz 5% "$before" "$MERC_LOOK_REF" null: 2>&1 | cut -d' ' -f1)
            [[ "${drift%%.*}" =~ ^[0-9]+$ ]] || fail+=("look compare failed: $drift")
            [[ "${drift%%.*}" =~ ^[0-9]+$ ]] && (( ${drift%%.*} > ${MERC_LOOK_MAX:-20000} )) \
                && look="LOOK DRIFT: $drift pixels differ from the reference (limit ${MERC_LOOK_MAX:-20000})"
        fi
    fi
elif [[ -n "$before" && -n "$last" && "$before" != "$last" ]]; then
    echo "note: no ImageMagick compare here, so the picture after Y is only checked for any change"
    cmp -s "$before" "$last" && fail+=("the picture after Y is the same ($(basename "$before") and $(basename "$last"))")
    [[ -z "${MERC_LOOK_REF:-}" ]] || fail+=("the look reference needs ImageMagick compare")
else
    fail+=("no dump before Y and after it to compare (before='${before##*/}' last='${last##*/}')")
fi
{
    echo "merc check $(date -Is) $BIN"
    echo "frame dumps $(ls "$OUT/fb" | wc -l); before Y ${before##*/}; last ${last##*/}; changed ${moved:-?} px"
    echo "${hang:-}"
    extra=$(wc -l < "$LIVE"); ((extra == 0)) || echo "note: slow start, $extra extra Start presses before the level loaded"
    [[ -n "${drift:-}" ]] && echo "look: $drift px from the reference"
    if ((${#fail[@]})); then printf 'FAIL: %s\n' "${fail[@]}"; elif [[ -n "$look" ]]; then echo "$look"; else echo PASS; fi
} | tee "$OUT/summary.txt"
((${#fail[@]} == 0)) || exit 1
[[ -z "$look" ]] || exit 3
