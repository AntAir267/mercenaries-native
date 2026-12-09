/**
 * Hooks on Mercenaries' own functions: the generated body runs as sub_X_gen,
 * and calls, tail jumps and the dispatch entry reach the sub_X defined here
 * first. Found by the lifter's --exclude-manual scan of this file (regen.sh),
 * so a change to the set of wrapped functions needs a regeneration.
 *
 * Upstream's title fixes (KraftMacAndChee/Mercenaries-Recompiled,
 * ports/mercenaries/src/recomp_manual.c and Patch-Generated.py) move here
 * one by one as bring-up shows each is needed (DESIGN.md).
 */

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "recomp_types.h"

/* ── USB transfer-descriptor walk, 0x002DB779 (XPP) — debug only ──────────
 *
 * With one emulated pad the title loops inside this function and frames stop
 * (DESIGN.md, bring-up 3); AntBox's maintainers asked for the EDs and TDs it walks.
 * On entry edx (kept in ebx) points at the structure it walks, ecx at the
 * host-controller object (it reads byte ecx+0x45C), [esp+4] is its stack
 * argument [verified: disassembly 0x002DB779..0x002DB7CE; what each structure
 * is, is a guess].
 *
 * With MERC_TDDUMP=1 every call's three pointers go into a small ring; a
 * watcher thread prints the ring, with the memory they point at read again
 * then, once calls have stopped for 3 s (the hang), and once more 10 s later.
 * Without MERC_TDDUMP this only calls the game's own code. */
extern void sub_002DB779_gen(void);

#define TD_RING 8

static struct { uint32_t ecx, edx, arg, call; } td_ring[TD_RING];
static volatile uint32_t td_calls;
static int td_on = -1;

static uint32_t td_ram(uint32_t va)
{
    /* Guest RAM, and AntBox's contiguous window at 0x80000000 (64 MB). The
     * window is its own storage, not a view of RAM, so its addresses are read
     * as they are, the way the game reads them; folding them onto RAM read
     * the wrong memory (found by AntBox's maintainers, 2026-12-07). Anything else is not
     * followed. */
    if (va >= 0x80000000u && va < 0x84000000u)
        return va;
    return (va >= 0x1000u && va < 0x08000000u) ? va : 0u;
}

static void td_hex(const char *what, uint32_t va, unsigned bytes)
{
    uint32_t a = td_ram(va);
    unsigned i;

    fprintf(stderr, "[TDDUMP]   %s @%08X:", what, va);
    if (!a) {
        fprintf(stderr, " (not RAM)\n");
        return;
    }
    for (i = 0; i < bytes; i += 4)
        fprintf(stderr, "%s%08X", (i % 32) ? " " : "\n[TDDUMP]     ", MEM32(a + i));
    fprintf(stderr, "\n");
}

static void td_block(const char *what, uint32_t va)
{
    uint32_t a = td_ram(va), i;

    td_hex(what, va, 0x40);
    if (!a)
        return;
    /* One level down: every word in the block that points into RAM. */
    for (i = 0; i < 0x40; i += 4) {
        uint32_t p = MEM32(a + i);
        char name[48];
        if (td_ram(p) && p != va) {
            snprintf(name, sizeof name, "%s+%02X ->", what, i);
            td_hex(name, p, 0x20);
        }
    }
}

static void td_print(const char *why)
{
    uint32_t n = td_calls, k;

    fprintf(stderr, "[TDDUMP] %s: %u calls; the last %u, oldest first\n",
            why, n, n < TD_RING ? n : TD_RING);
    for (k = n < TD_RING ? 0 : n - TD_RING; k < n; k++) {
        const typeof(td_ring[0]) *r = &td_ring[k % TD_RING];
        fprintf(stderr, "[TDDUMP] call #%u ecx=%08X edx=%08X arg=%08X\n",
                r->call, r->ecx, r->edx, r->arg);
        td_block("edx", r->edx);
        td_block("arg", r->arg);
        td_hex("ecx+440", r->ecx + 0x440u, 0x40);
    }
}

static void *td_watch(void *unused)
{
    uint32_t seen = 0;
    int idle = 0, printed = 0;

    (void)unused;
    for (;;) {
        sleep(1);
        if (td_calls != seen) {
            seen = td_calls;
            idle = 0;
            continue;
        }
        if (seen && ++idle == 3 && printed == 0) {
            td_print("no call for 3 s");
            printed = 1;
        } else if (printed == 1 && idle == 13) {
            td_print("still none, 10 s later");
            printed = 2;
        }
    }
    return NULL;
}

void sub_002DB779(void)
{
    if (td_on < 0) {
        const char *v = getenv("MERC_TDDUMP");
        td_on = v && *v && strcmp(v, "0");
        if (td_on) {
            pthread_t t;
            pthread_create(&t, NULL, td_watch, NULL);
            pthread_detach(t);
        }
    }
    if (td_on) {
        uint32_t n = td_calls;
        td_ring[n % TD_RING].ecx = g_ecx;
        td_ring[n % TD_RING].edx = g_edx;
        td_ring[n % TD_RING].arg = MEM32(g_esp + 4);
        td_ring[n % TD_RING].call = n + 1;
        td_calls = n + 1;
    }
    sub_002DB779_gen();
}
