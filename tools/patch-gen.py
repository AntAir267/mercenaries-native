#!/usr/bin/env python3
"""Small insertions in the generated C, for a fix that must sit inside a game function (regen.sh runs it).

Usage: patch-gen.py GENDIR. Each entry: the function, the block it goes at the start of, the C. A block
that is not there exactly once is an error: the code has changed and the fix must be looked at again.
"""
import pathlib, re, sys

PATCHES = [
    # Traffic: the list of near civilian paths has room for 30 (game_fixes.c, merc_path_list_full).
    ("sub_0016A800", "loc_0016ABCB",
     "    if (MEM32(esi + 0x22CA4) >= 30u) { extern void merc_path_list_full(void); "
     "merc_path_list_full(); goto loc_0016ABDF; } /* patch-gen */\n"),
]

gen = pathlib.Path(sys.argv[1])
for func, block, code in PATCHES:
    done = 0
    for f in sorted(gen.glob("recomp_*.c")):
        s = f.read_text()
        m = re.search(r"^void %s(_gen)?\(void\)\n\{\n.*?^\}" % func, s, re.M | re.S)
        if not m:
            continue
        body, label = m[0], f"{block}: ;\n"
        if code in body:
            done += 1
            continue
        if body.count(label) != 1:
            sys.exit(f"patch-gen: {func}: {body.count(label)} blocks {block}, want 1")
        f.write_text(s[:m.start()] + body.replace(label, label + code) + s[m.end():])
        done += 1
    if done != 1:
        sys.exit(f"patch-gen: {func} found {done} times, want 1")
    print(f"patch-gen: {func} at {block}")
