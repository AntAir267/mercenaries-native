/*
 * menu_quit.c - QUIT GAME, the last row of the main menu (DESIGN.md, "Quit on the main menu").
 *
 * The row is one more item of the game's own list, so the game draws it, moves onto it and plays the
 * sounds. A on it asks once more in the row itself; A again leaves as the overlay's Quit game does.
 * B, or another row, takes the question back. A quit asked for while the game has a save file
 * operation under way waits until that is done.
 */
#include "menu_quit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recomp_types.h"
#include "overlay/xbox_settings.h"
#include "platform/recomp_restart.h"

extern void sub_001F71E0(void);     /* heap_alloc(size, kind, where), cdecl */
extern void sub_000D41B0(void);     /* list screen: append an item */
extern void sub_000E0EB0(void);     /* front end canvas: is this event over? */
extern void sub_001FFA60(void);     /* play a sound (0, hash), cdecl */
extern int SDL_PushEvent(void *event);      /* declared here: no SDL headers in the game's part */

#define VT_LIST_ITEM  0x002E9028u
#define SOUND_CHOOSE  0x82A09C0Fu
#define SOUND_BACK    0x7778750Au
#define LIST_SHOWN    0x2C422E5Eu   /* the event a list waits for before it takes A */
#define SAVE_OP       0x004329C4u   /* the save manager's file operation, 0 = none (0x0018D2D0) */

static int s_armed, s_asked;        /* asked once more; to quit when no save is under way */

static uint32_t guest(uint32_t va, void (*fn)(void), uint32_t ecx, int n, const uint32_t *arg)
{
    uint32_t sp0 = g_esp, r;

    while (n > 0)
        PUSH32(g_esp, arg[--n]);
    PUSH32(g_esp, 0x000D8041u);     /* a return address inside the main menu's own input */
    g_ecx = ecx;
    RECOMP_ABI_CALL_RAW(va, fn);
    r = g_eax;
    g_esp = sp0;
    return r;
}
#define GUEST(va, ecx, ...) \
    guest(0x##va##u, sub_##va, (ecx), (int)(sizeof((uint32_t[]){ __VA_ARGS__ }) / 4), (uint32_t[]){ __VA_ARGS__ })

static int on_row(uint32_t screen)
{
    uint32_t n = MEM32(screen + 0x44), at = MEM32(screen + 0x48), item;

    return at < n && n <= 16 && (item = MEM32(screen + 4 + at * 4)) && MEM32(item + 4) == MERC_QUIT_ROW;
}

/* The game's end, as closing the window: settings written, then the window's own way out (pads
 * stopped, saves waited for, exit(0)). Headless there is no window to take it. */
static void quit_now(void)
{
    uint32_t ev[16];                /* SDL_Event is 56 bytes; SDL_QUIT is 0x100 */

    fprintf(stderr, "[QUIT] the main menu's QUIT GAME\n");
    xbox_SettingsFlush();
    recomp_quit_request("the main menu's QUIT GAME");
    if (!getenv("RECOMP_HEADLESS")) {
        memset(ev, 0, sizeof ev);
        ev[0] = 0x100u;
        if (SDL_PushEvent(ev) >= 0)
            return;
    }
    exit(0);
}

const char *merc_quit_text(uint32_t hash)
{
    return hash != MERC_QUIT_ROW ? NULL : s_armed ? "PRESS A AGAIN" : "QUIT GAME";
}

void merc_quit_built(uint32_t screen)
{
    uint32_t p = GUEST(001F71E0, 0, 0x14u, 0u, 0u);

    s_armed = s_asked = 0;
    if (!p)
        return;
    MEM32(p) = VT_LIST_ITEM;
    MEM32(p + 4) = MERC_QUIT_ROW;
    MEM32(p + 8) = 0xFFFFFFFFu;     /* no screen of the game's, as LOAD GAME */
    MEM32(p + 12) = 0;
    MEM32(p + 16) = SOUND_CHOOSE;
    GUEST(000D41B0, screen, p);
}

int merc_quit_before(uint32_t screen, uint32_t button, uint32_t kind)
{
    if (s_asked)
        return 1;                   /* leaving: nothing else starts */
    if (kind != 1 || !on_row(screen))
        return 0;
    if (button == 4 && s_armed) {
        s_armed = 0;
        MEM32(screen + 0x58) = GUEST(001FFA60, 0, 0u, SOUND_BACK);
        fprintf(stderr, "[QUIT] taken back\n");
        return 1;
    }
    if (button == 5 && (GUEST(000E0EB0, MEM32(screen + 0x4C) + 0x10, LIST_SHOWN) & 0xFFu)) {
        if (s_armed)
            s_asked = 1;            /* merc_quit_update does it */
        else
            fprintf(stderr, "[QUIT] asked once more\n");
        s_armed = 1;
    }
    return 0;                       /* the game plays its sound; the row opens nothing */
}

void merc_quit_after(uint32_t screen)
{
    if (s_armed && !s_asked && !on_row(screen)) {
        s_armed = 0;
        fprintf(stderr, "[QUIT] taken back\n");
    }
}

void merc_quit_update(uint32_t screen)
{
    static int told;

    (void)screen;
    if (!s_asked)
        return;
    if (MEM32(SAVE_OP)) {
        if (!told)
            fprintf(stderr, "[QUIT] waits for the save manager (operation %u)\n", MEM32(SAVE_OP));
        told = 1;
        return;
    }
    s_asked = 0;
    quit_now();
}
