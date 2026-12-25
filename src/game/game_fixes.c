/*
 * game_fixes.c - bugs worked around in the port (DESIGN.md, "Game fixes").
 *
 * Found by KraftMacAndChee's Mercenaries Recompiled
 * (https://github.com/KraftMacAndChee/Mercenaries-Recompiled, MIT); read again in this game's code
 * and written anew here.
 */
#include "game_fixes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recomp_types.h"

extern void sub_00113A50(void);     /* script: call a function by name; ret 4 */

#define XACT_MANAGER   0x0085C600u
#define WRAPPER_INDEX  (XACT_MANAGER + 0x91ECu)     /* 128 x {handle, wrapper} */

int merc_fix_on(void)
{
    static int on = -1;

    if (on < 0) {
        const char *v = getenv("MERC_RETAIL");
        on = !(v && *v == '1');
    }
    return on;
}

/* One line for the first of its kind, then at every tenfold. */
static int tell(unsigned *n)
{
    unsigned k = ++*n;

    while (k % 10 == 0)
        k /= 10;
    return k == 1;
}

/* Short streamed sounds. XACT asks for a sound's two buffers in a row; one that fits in the first
 * leaves the second empty, and XACT then drops the sound if no read is pending. On the console the
 * first read still was. Here it is done already, and its data was never played. */
int merc_stream_unplayed(uint32_t stream)
{
    static unsigned n;
    uint32_t slot, i;

    for (i = 0; stream && i < 2; i++) {
        slot = stream + 0x10 + i * 0x20;
        if (MEM32(slot + 8) == 0xAAAAu && MEM32(slot + 4) && !(MEM32(slot + 0xC) & 0x80000000u)) {
            if (tell(&n))
                fprintf(stderr, "[FIX] short sound %s (%u so far)\n", merc_fix_on() ? "kept" : "dropped", n);
            return merc_fix_on();
        }
    }
    return 0;
}

/* A cue made ready and freed before it was played: the game's own record of it must forget it, or
 * its Play uses freed memory. With none, Play makes a new cue. States 1-3 are "ready". */
void merc_cue_freed(uint32_t cue)
{
    static unsigned n;
    uint32_t i, w;

    if (!merc_fix_on() || !cue)
        return;
    for (i = 0; i < 128; i++) {
        if (!MEM32(WRAPPER_INDEX + i * 8) || !(w = MEM32(WRAPPER_INDEX + i * 8 + 4)))
            continue;
        if (MEM32(w + 8) == cue && MEM32(w + 4) == MEM32(WRAPPER_INDEX + i * 8)
            && MEM32(w) >= 1 && MEM32(w) <= 3) {
            MEM32(w + 8) = 0;
            if (tell(&n))
                fprintf(stderr, "[FIX] a ready cue was freed unplayed (%u so far)\n", n);
        }
    }
}

/* World streaming holds the next read back while finished ones fill 500 KB. With the disc idle those
 * may be waiting for that very read, for ever. Then one read may go over. */
int merc_stream_idle(uint32_t q)
{
    static unsigned n;
    uint32_t head, item, size;

    if (!merc_fix_on() || !q || (!MEM8(q) && MEM32(q + 8) == MEM32(q + 4)))
        return 0;
    head = MEM32(q + 4);
    if (head >= 64 || !(item = MEM32(q + 0xC + head * 4)) || !MEM32(q + 0x3B0))
        return 0;
    size = (MEM32(item + 0x24) - MEM32(item + 0x20) + 1) * 0x800;
    if (MEM32(q + 0x3B4) + size < 0x7D000u || MEM32(q + 0x3B4) >= 0x7D000u)
        return 0;                       /* it goes anyway, or one went over already */
    if (MEM32(q + 0x218) || MEM8(q + 0x10C) || MEM32(q + 0x110) != MEM32(q + 0x114))
        return 0;                       /* a read is under way or queued */
    if (tell(&n))
        fprintf(stderr, "[FIX] streaming: a read of %u goes over the budget, the disc was idle (%u so far)\n", size, n);
    return 1;
}

/* A voice line that can't start runs its script's callback at once, before the script that asked for
 * it has defined that function: it is skipped and the script waits for ever. It runs when the script
 * call is over instead. */
static struct { uint32_t script, vm; char name[104]; } s_wait[16];
static int s_waiting, s_depth, s_draining;

int merc_voice_defer(uint32_t script, uint32_t name)
{
    static unsigned n;
    int i;

    if (!merc_fix_on() || !s_depth || !script || !name || s_waiting == 16)
        return 0;
    for (i = 0; i < 104 && MEM8(name + i); i++)
        s_wait[s_waiting].name[i] = (char)MEM8(name + i);
    if (i == 0 || i == 104)
        return 0;
    s_wait[s_waiting].name[i] = 0;
    s_wait[s_waiting].script = script;
    s_wait[s_waiting++].vm = MEM32(script + 0x1C);
    if (tell(&n))
        fprintf(stderr, "[FIX] a voice line didn't start, its callback waits for the script (%u so far)\n", n);
    return 1;
}

void merc_voice_begin(void)
{
    s_depth++;
}

void merc_voice_end(void)
{
    if (--s_depth > 0 || s_draining)
        return;
    s_draining = 1;
    while (s_waiting) {
        uint32_t sp0 = g_esp, script = s_wait[0].script, vm = s_wait[0].vm, text;
        size_t len = strlen(s_wait[0].name) + 1;

        g_esp = (g_esp - 112) & ~15u;
        text = g_esp;
        memcpy((void *)XBOX_PTR(text), s_wait[0].name, len);
        memmove(s_wait, s_wait + 1, (size_t)--s_waiting * sizeof s_wait[0]);    /* the call may add more */
        if (MEM32(script + 0x1C) == vm) {
            PUSH32(g_esp, text);
            PUSH32(g_esp, 0x0011EB66u);
            g_ecx = script;
            RECOMP_ABI_CALL_RAW(0x00113A50u, sub_00113A50);
        }
        g_esp = sp0;
    }
    s_draining = 0;
}

void merc_voice_cancel(uint32_t script)
{
    int i, n = 0;

    for (i = 0; i < s_waiting; i++)
        if (s_wait[i].script != script)
            s_wait[n++] = s_wait[i];
    s_waiting = n;
}

/* Traffic keeps the civilian paths near the player in a list with room for 30, and the game stops
 * at 80. tools/patch-gen.py puts the check in front of the store. */
void merc_path_list_full(void)
{
    static unsigned n;

    if (tell(&n))
        fprintf(stderr, "[FIX] more than 30 civilian paths near the player (%u left out so far)\n", n);
}
