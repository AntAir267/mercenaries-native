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

/* ── OPTIONS > PC SETTINGS (pc_settings.c) ────────────────────────────────
 *
 * The page is made beside the game's own screens and freed after them; OPTIONS
 * gets a row for it; the page runs GAME's functions, with ours beside them; and
 * its words answer for hashes the game's string table doesn't have. Each
 * wrapper hands back the registers as the game's function left them. */
#include "../menu_quit.h"
#include "../pc_settings.h"

extern void sub_000D4AE0_gen(void);
extern void sub_000D3BC0_gen(void);
extern void sub_000D60F0_gen(void);
extern void sub_000D8400_gen(void);
extern void sub_000DB2B0_gen(void);
extern void sub_000DBBB0_gen(void);
extern void sub_001211B0_gen(void);

#define PCS_KEEP_REGS(call) do { \
    uint32_t a_ = g_eax, c_ = g_ecx, d_ = g_edx, f_ = g_eflags; \
    call; \
    g_eax = a_; g_ecx = c_; g_edx = d_; g_eflags = f_; \
} while (0)

void sub_000D4AE0(void)     /* the front end builds its screens (mode) */
{
    uint32_t fe = g_ecx, mode = MEM32(g_esp + 4);
    sub_000D4AE0_gen();
    PCS_KEEP_REGS(merc_pcs_built(fe, mode));
}

void sub_000D3BC0(void)     /* and frees them */
{
    uint32_t fe = g_ecx;
    sub_000D3BC0_gen();
    PCS_KEEP_REGS(merc_pcs_freed(fe));
}

void sub_000D60F0(void)     /* OPTIONS: its list is built */
{
    uint32_t screen = g_ecx;
    sub_000D60F0_gen();
    PCS_KEEP_REGS(merc_pcs_list_built(screen));
}

void sub_000D8400(void)     /* OPTIONS: input (button, kind) */
{
    uint32_t screen = g_ecx, button = MEM32(g_esp + 4), kind = MEM32(g_esp + 8);
    int ours = button == 5 && kind == 1 && MEM32(screen + 0x60) == 0;

    if (ours)
        MEM32(screen + 0x6C) = 0;       /* the row chosen, as the game notes it */
    sub_000D8400_gen();
    if (ours && MEM32(screen + 0x6C) == MERC_PCS_ROW
        && MEM32(MEM32(screen + 0x4C) + 0x3EB8) == screen)
        PCS_KEEP_REGS(merc_pcs_list_chosen(screen));
}

void sub_000DB2B0(void)     /* GAME: enter */
{
    if (merc_pcs_is_page(g_ecx))
        PCS_KEEP_REGS(merc_pcs_enter(g_ecx));
    sub_000DB2B0_gen();
}

void sub_000DBBB0(void)     /* GAME: input (button, kind) */
{
    uint32_t screen = g_ecx, button = MEM32(g_esp + 4), kind = MEM32(g_esp + 8);
    sub_000DBBB0_gen();
    if (merc_pcs_is_page(screen))
        PCS_KEEP_REGS(merc_pcs_input(screen, button, kind));
}

void sub_001211B0(void)     /* the string table: (hash, buffer, size), ret 12; al = found */
{
    const char *s = merc_pcs_text(MEM32(g_esp + 4));
    uint32_t buf, n, i;

    if (!s)
        s = merc_quit_text(MEM32(g_esp + 4));
    if (!s) {
        sub_001211B0_gen();
        return;
    }
    buf = MEM32(g_esp + 8);
    n = MEM32(g_esp + 12);
    for (i = 0; i + 1 < n && s[i]; i++)
        MEM8(buf + i) = (uint8_t)s[i];
    if (n)
        MEM8(buf + i) = 0;
    g_eax = 1;
    g_esp += 16;
}

/* ── The main menu's QUIT GAME (menu_quit.c) ─────────────────────────────── */
extern void sub_000D5750_gen(void);
extern void sub_000D58B0_gen(void);
extern void sub_000D8030_gen(void);

void sub_000D5750(void)     /* the main menu: its list is built */
{
    uint32_t screen = g_ecx;
    sub_000D5750_gen();
    PCS_KEEP_REGS(merc_quit_built(screen));
}

void sub_000D58B0(void)     /* the main menu: every frame */
{
    uint32_t screen = g_ecx;
    sub_000D58B0_gen();
    PCS_KEEP_REGS(merc_quit_update(screen));
}

void sub_000D8030(void)     /* the main menu: input (button, kind), ret 8 */
{
    uint32_t screen = g_ecx, button = MEM32(g_esp + 4), kind = MEM32(g_esp + 8);
    int taken;

    PCS_KEEP_REGS(taken = merc_quit_before(screen, button, kind));
    if (taken) {
        g_esp += 12;
        return;
    }
    sub_000D8030_gen();
    PCS_KEEP_REGS(merc_quit_after(screen));
}

/* ── Game fixes (game_fixes.c; DESIGN.md, "Game fixes") ──────────────────── */
#include "../game_fixes.h"

extern void sub_0027E013_gen(void);
extern void sub_00284650_gen(void);
extern void sub_00226C70_gen(void);
extern void sub_00222190_gen(void);
extern void sub_00113A50_gen(void);
extern void sub_001135E0_gen(void);
extern void sub_001138F0_gen(void);
extern void sub_0016A330_gen(void);
extern void sub_0027F3AA(void);     /* XACTEngineDoWork */

void sub_0027E013(void)     /* XACT: is a read of this stream pending? (stream), ret 4 */
{
    uint32_t from = MEM32(g_esp), stream = MEM32(g_esp + 4);
    sub_0027E013_gen();
    if (from == 0x00285CDFu && !g_eax && merc_stream_unplayed(stream))
        g_eax = 1;          /* asked at the end of the sound's data only, not when it is stopped */
}

void sub_00284650(void)     /* XACT: a cue's destructor */
{
    merc_cue_freed(g_ecx);
    sub_00284650_gen();
}

void sub_00226C70(void)     /* play a sound's cue (wrapper, out handle) */
{
    /* The game notes whether the cue is ready, then lets XACT work, which may free it. The work first. */
    if (merc_fix_on() && MEM32(g_ecx + 0x9A00) > 0x31u) {
        uint32_t self = g_ecx, sp0 = g_esp;
        PUSH32(g_esp, 0x00226CB2u);
        RECOMP_ABI_CALL_RAW(0x0027F3AAu, sub_0027F3AA);
        g_esp = sp0;
        g_ecx = self;
        MEM32(self + 0x9A00) = 0;
    }
    sub_00226C70_gen();
}

void sub_00222190(void)     /* world streaming: start the next read, if the budget allows */
{
    uint32_t q = g_ecx, held = 0;
    if (merc_stream_idle(q)) {
        held = MEM32(q + 0x3B0);
        MEM32(q + 0x3B0) = 0;           /* the game's own way past the budget: nothing held */
    }
    sub_00222190_gen();
    if (held)
        MEM32(q + 0x3B0) = MEM32(q + 0x3B0) + held;
}

void sub_00113A50(void)     /* script: call a function by name, ret 4 */
{
    uint32_t from = MEM32(g_esp);
    if ((from == 0x0011EB58u || from == 0x0011EB66u) && merc_voice_defer(g_ecx, MEM32(g_esp + 4))) {
        g_esp += 8;
        return;
    }
    sub_00113A50_gen();
}

void sub_001135E0(void)     /* script: a protected call */
{
    merc_voice_begin();
    sub_001135E0_gen();
    PCS_KEEP_REGS(merc_voice_end());
}

void sub_001138F0(void)     /* script: closed */
{
    merc_voice_cancel(g_ecx);
    sub_001138F0_gen();
}

void sub_0016A330(void)     /* traffic: the world goes */
{
    uint32_t t = g_ecx;
    sub_0016A330_gen();
    if (merc_fix_on())      /* what its paths wanted in all; the paths are gone, the sums stayed */
        MEM32(t + 0x22D40) = MEM32(t + 0x22D50) = 0;
}

/* ── XInputSetState, 0x002D551F: one rumble request at a time ────────────
 * The game's pad poll (0x0020F2B0) sends the same XINPUT_FEEDBACK on every
 * poll and never looks whether the last one is done. Its request block lives
 * in the feedback, so a second send puts a block on XPP's queue that is
 * already there; when polls come fast (a loading loop) XPP runs out of
 * descriptors and its queue walk (0x002DB779) never ends: the game freezes
 * (seen on a Steam Deck).
 * While the feedback's status is ERROR_IO_PENDING the call answers just that
 * and sends nothing; the next poll sends the newest values. */
extern void sub_002D551F_gen(void);

void sub_002D551F(void)     /* (handle, feedback), ret 8 */
{
    static int told;

    if (MEM32(MEM32(g_esp + 8)) == 0x3E5u) {
        if (!told) {
            told = 1;
            fprintf(stderr, "[PAD] a rumble request is still on its way: polls send no other until it is done\n");
        }
        g_eax = 0x3E5u;
        g_esp += 12;
        return;
    }
    sub_002D551F_gen();
}
