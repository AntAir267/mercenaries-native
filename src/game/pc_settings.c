/*
 * pc_settings.c - the port's settings as a page of the game's own OPTIONS, from the main menu and from
 * pause (DESIGN.md, "PC settings page").
 *
 * The page is one more screen like GAME: the same object layout and the same functions (GAME's vtable),
 * filled with the game's own labels and radios, so the game draws it, moves the focus and plays the
 * sounds. The values are AntBox's (xbox_settings_rows.h). As on AUDIO, a change applies as you move,
 * A keeps the changes and B puts back what the page opened with.
 *
 * Without AntBox's rows every entry here does nothing and OPTIONS is the game's own.
 */
#include "pc_settings.h"

#if defined(XBOXRECOMP_HAVE_OVERLAY) && defined(__has_include)
#if __has_include("overlay/xbox_settings_rows.h")
#define MERC_PCS 1
#endif
#endif

#if !defined(MERC_PCS)

void merc_pcs_built(uint32_t fe, uint32_t mode) { (void)fe; (void)mode; }
void merc_pcs_freed(uint32_t fe) { (void)fe; }
void merc_pcs_list_built(uint32_t s) { (void)s; }
void merc_pcs_list_chosen(uint32_t s) { (void)s; }
int  merc_pcs_is_page(uint32_t s) { (void)s; return 0; }
void merc_pcs_enter(uint32_t s) { (void)s; }
void merc_pcs_input(uint32_t s, uint32_t b, uint32_t k) { (void)s; (void)b; (void)k; }
const char *merc_pcs_text(uint32_t h) { (void)h; return 0; }

#else

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "recomp_types.h"
#include "overlay/xbox_settings_rows.h"

extern void sub_001F71E0(void);     /* heap_alloc(size, kind, where), cdecl */
extern void sub_001F6B60(void);     /* heap free, cdecl */
extern void sub_000D41B0(void);     /* list screen: append an item */
extern void sub_000D3E60(void);     /* front end: make this screen current */
extern void sub_000D9250(void);     /* page: delete its items */
extern void sub_000D96D0(void);     /* page: add an item at the end */
extern void sub_000D9860(void);     /* Label constructor(id, type, 0, width, x, y) */
extern void sub_000D99F0(void);     /* Radio constructor, the same arguments */
extern void sub_000D9A50(void);     /* Radio: add a value at the end */
extern void sub_000D4840(void);     /* Label: set its text (copied) */

#define VT_GAME_PAGE  0x002F53A8u   /* the GAME page's functions */
#define VT_LIST_ITEM  0x002E9028u
#define TYPE_LABEL    0xF69717FDu   /* the game's hashes of "Label" and "Radio" */
#define TYPE_RADIO    0xAE401EB4u
#define SOUND_CHOOSE  0x82A09C0Fu   /* as GAME's and AUDIO's rows */
#define PAGE_SIZE_    0x7Cu
#define FE_CURRENT    0x3EB8u       /* front end: the current screen */
#define ID_BASE       0x7C5E0000u   /* our items' ids and value texts: + row << 8 | value */

#define MAXV 16

static const struct { const char *key, *label; } k_rows[] = {
    { "graphics.render_scale", "RESOLUTION" },
    { "display.aspect",        "ASPECT RATIO" },
    { "display.frame_pacing",  "FRAME PACING" },
    { "graphics.aa",           "ANTI-ALIASING" },
    { "graphics.aniso",        "TEXTURE FILTER" },
};
#define ROWS ((int)(sizeof k_rows / sizeof k_rows[0]))

static struct { uint32_t fe, page; } s_pages[2];
static struct {
    xs_id id;
    int n;                          /* values; 0: not offered here */
    double v[MAXV];
    char text[MAXV][48];
    uint32_t radio;
} s_row[ROWS];
static uint32_t s_open, s_hint, s_note;     /* the page that is built, and its two help labels */
static int s_hint_row, s_note_kind;
static xbox_settings_edit s_edit;

/* A guest function: `ecx` is its object, the arguments go on the stack. */
static uint32_t guest(uint32_t va, void (*fn)(void), uint32_t ecx, int n, const uint32_t *arg)
{
    uint32_t sp0 = g_esp, r;

    while (n > 0)
        PUSH32(g_esp, arg[--n]);
    PUSH32(g_esp, 0x000DB2C5u);     /* a return address inside GAME's own enter */
    g_ecx = ecx;
    RECOMP_ABI_CALL_RAW(va, fn);
    r = g_eax;
    g_esp = sp0;
    return r;
}
#define GUEST(va, ecx, ...) \
    guest(0x##va##u, sub_##va, (ecx), (int)(sizeof((uint32_t[]){ __VA_ARGS__ }) / 4), (uint32_t[]){ __VA_ARGS__ })

static uint32_t heap(uint32_t size)
{
    uint32_t p = GUEST(001F71E0, 0, size, 0u, 0u), i;

    for (i = 0; p && i < size; i += 4)
        MEM32(p + i) = 0;
    return p;
}

static void label_text(uint32_t label, const char *s)
{
    uint32_t sp0 = g_esp, buf;
    size_t n = strlen(s);

    if (n > 120)
        n = 120;
    g_esp -= 128;
    buf = g_esp;
    memcpy((void *)XBOX_PTR(buf), s, n);
    MEM8(buf + (uint32_t)n) = 0;
    GUEST(000D4840, label, buf);
    g_esp = sp0;
}

static uint32_t add_label(uint32_t page, uint32_t id, uint32_t x, uint32_t y, uint32_t w, const char *s, int wrap)
{
    uint32_t p = heap(0x3C);

    if (!p)
        return 0;
    GUEST(000D9860, p, id, TYPE_LABEL, 0u, w, x, y);
    MEM32(p + 0x2C) = wrap ? 1u : 0u;
    label_text(p, s);
    GUEST(000D96D0, page, p);
    return p;
}

static uint32_t add_radio(uint32_t page, int row, uint32_t y)
{
    uint32_t p = heap(0x44), v;
    int i;

    if (!p)
        return 0;
    GUEST(000D99F0, p, ID_BASE + ((uint32_t)row << 8) + 0xFFu, TYPE_RADIO, 2u, 114u, 150u, y);     /* 100 wide in GAME; "LOW LATENCY" needs more */
    for (i = 0; i < s_row[row].n; i++) {
        if (!(v = heap(0x10)))
            break;
        MEM32(v) = ID_BASE + ((uint32_t)row << 8) + (uint32_t)i;
        GUEST(000D9A50, p, v);
    }
    GUEST(000D96D0, page, p);
    return p;
}

/* The game's text goes through a printf-style formatter: "%" is "%%". In capitals, as the game's own
 * values, except the x of a size: "1920x1440". */
static void menu_text(char *out, size_t n, const char *s, int upper)
{
    size_t k = 0;
    char last = 0;

    for (; *s && k + 2 < n; last = *s++) {
        int size_x = *s == 'x' && isdigit((unsigned char)last) && isdigit((unsigned char)s[1]);
        if (*s == '%')
            out[k++] = '%';
        out[k++] = upper && !size_x ? (char)toupper((unsigned char)*s) : *s;
    }
    out[k] = 0;
}

/* The value a row has now, in its radio (unless the radio lacks it). */
static void show_value(int row)
{
    double now = xbox_SettingValue(s_row[row].id);
    int i;

    for (i = 0; i < s_row[row].n; i++)
        if (s_row[row].v[i] == now)
            MEM32(s_row[row].radio + 0x2C) = (uint32_t)i;
}

static int focused(uint32_t page)
{
    uint32_t id = MEM32(page + 0x60);
    int i;

    for (i = 0; i < ROWS; i++)
        if (s_row[i].n && s_row[i].radio && id == ID_BASE + ((uint32_t)i << 8) + 0xFFu)
            return i;
    return -1;
}

static void show_help(uint32_t page)
{
    static const char *const notes[] = { " ", "Takes effect after a restart", "Set from outside the game" };
    char t[XS_BRIEF_MAX * 2 + 2];
    xbox_setting_row r;
    int row = focused(page), note = 0;

    if (row < 0)
        return;
    if (xbox_SettingRowInactive(s_row[row].id))
        note = 2;
    else if (xbox_SettingRowPending(s_row[row].id))
        note = 1;
    if (s_hint && row != s_hint_row) {
        xbox_SettingRow(s_row[row].id, &r);
        menu_text(t, sizeof t, r.brief && *r.brief ? r.brief : " ", 0);
        label_text(s_hint, t);
        s_hint_row = row;
    }
    if (s_note && note != s_note_kind) {
        label_text(s_note, notes[note]);
        s_note_kind = note;
    }
}

int merc_pcs_is_page(uint32_t screen)
{
    return screen && (screen == s_pages[0].page || screen == s_pages[1].page);
}

const char *merc_pcs_text(uint32_t hash)
{
    uint32_t k = hash - ID_BASE, row = k >> 8, v = k & 0xFFu;

    if (hash == MERC_PCS_ROW)
        return "PC SETTINGS";
    if (row < (uint32_t)ROWS && v < (uint32_t)s_row[row].n)
        return s_row[row].text[v];
    return NULL;
}

void merc_pcs_built(uint32_t fe, uint32_t mode)
{
    uint32_t p;
    int i;

    if (mode != 0 && mode != 1 && mode != 10)
        return;
    /* Built again without being freed: its heap may be gone, so the old page is only forgotten. */
    for (i = 0; i < 2; i++)
        if (s_pages[i].page && s_pages[i].fe == fe) {
            fprintf(stderr, "[PC SETTINGS] front end %08X built twice\n", fe);
            if (s_open == s_pages[i].page)
                s_open = s_hint = s_note = 0;
            s_pages[i].page = 0;
        }
    for (i = 0; i < 2 && s_pages[i].page; i++)
        ;
    if (i == 2 || !(p = heap(PAGE_SIZE_)))
        return;
    /* As 0x000DBB50 leaves GAME, with an empty list of items (+0x6C). */
    MEM32(p) = VT_GAME_PAGE;
    MEM32(p + 0x4C) = fe;
    MEM32(p + 0x54) = MERC_PCS_ROW;
    MEM32(p + 0x68) = 3;            /* A OK, B CANCEL */
    MEM32(p + 0x6C) = p + 0x6C;
    MEM32(p + 0x70) = p + 0x6C;
    s_pages[i].fe = fe;
    s_pages[i].page = p;
}

void merc_pcs_freed(uint32_t fe)
{
    uint32_t p;
    int i;

    for (i = 0; i < 2; i++) {
        if (!(p = s_pages[i].page) || s_pages[i].fe != fe)
            continue;
        s_pages[i].page = s_pages[i].fe = 0;
        if (MEM32(fe + FE_CURRENT) == p)
            MEM32(fe + FE_CURRENT) = 0;
        if (s_open == p)
            s_open = s_hint = s_note = 0;
        GUEST(000D9250, p, 0u);
        GUEST(001F6B60, 0, p);
    }
}

void merc_pcs_list_built(uint32_t screen)
{
    uint32_t p = heap(0x14);

    if (!p)
        return;
    MEM32(p) = VT_LIST_ITEM;
    MEM32(p + 4) = MERC_PCS_ROW;
    MEM32(p + 8) = 0xFFFFFFFFu;     /* no screen of the game's */
    MEM32(p + 16) = SOUND_CHOOSE;
    GUEST(000D41B0, screen, p);
}

void merc_pcs_list_chosen(uint32_t screen)
{
    uint32_t fe = MEM32(screen + 0x4C);
    int i;

    for (i = 0; i < 2; i++)
        if (s_pages[i].page && s_pages[i].fe == fe) {
            MEM32(s_pages[i].page + 0x64) = MEM32(fe + FE_CURRENT);     /* the way back */
            GUEST(000D3E60, fe, s_pages[i].page);
            return;
        }
}

/* The rows afresh each time the page opens: what is offered may change while running. */
void merc_pcs_enter(uint32_t page)
{
    xs_id ids[ROWS];
    uint32_t y = 40, first = 0;
    int i, j, n = 0;

    GUEST(000D9250, page, 0u);
    MEM32(page + 0x6C) = page + 0x6C;
    MEM32(page + 0x70) = page + 0x6C;
    MEM32(page + 0x78) = 0;
    s_open = page;
    s_hint_row = s_note_kind = -1;
    add_label(page, ID_BASE + 0xF000u, 0, 0, 170, "PC SETTINGS", 0);
    for (i = 0; i < ROWS; i++) {
        s_row[i].id = xbox_SettingFind(k_rows[i].key);
        s_row[i].n = 0;
        s_row[i].radio = 0;
        if (s_row[i].id == XS_COUNT || !xbox_SettingRowOffered(s_row[i].id))
            continue;
        s_row[i].n = xbox_SettingRowValues(s_row[i].id, s_row[i].v, MAXV);
        if (s_row[i].n > MAXV)
            s_row[i].n = MAXV;
        for (j = 0; j < s_row[i].n; j++) {
            char t[48];
            xbox_SettingRowValueText(s_row[i].id, s_row[i].v[j], t, sizeof t);
            if (!strncmp(t, "Match screen", 12))    /* "Match screen (1280x800)" is too wide here */
                strcpy(t, "Screen size");
            menu_text(s_row[i].text[j], sizeof s_row[i].text[j], t, 1);
        }
        if (s_row[i].n < 1)
            continue;
        add_label(page, ID_BASE + 0xF100u + (uint32_t)i, 5, y, 150, k_rows[i].label, 0);
        if (!(s_row[i].radio = add_radio(page, i, y))) {
            s_row[i].n = 0;
            continue;
        }
        show_value(i);
        if (!first)
            first = ID_BASE + ((uint32_t)i << 8) + 0xFFu;
        ids[n++] = s_row[i].id;
        y += 25;
        fprintf(stderr, "[PC SETTINGS] open %s = %g\n", k_rows[i].key, xbox_SettingValue(s_row[i].id));
    }
    MEM32(page + 0x60) = first;
    /* Two lines for the help and one for the note, always, so the panel keeps its size. */
    s_hint = add_label(page, ID_BASE + 0xF200u, 5, y + 10, 285, " ", 1);
    s_note = add_label(page, ID_BASE + 0xF201u, 5, y + 60, 285, " ", 0);
    show_help(page);
    xbox_SettingsEditBegin(&s_edit, ids, n);
}

void merc_pcs_input(uint32_t page, uint32_t button, uint32_t kind)
{
    int i, row;

    if (page != s_open || kind != 1)
        return;
    if (button == 4 || button == 5) {       /* B, A: the game has gone back to OPTIONS */
        if (button == 4)
            xbox_SettingsEditCancel(&s_edit);
        xbox_SettingsFlush();
        fprintf(stderr, "[PC SETTINGS] %s\n", button == 4 ? "cancel" : "keep");
        return;
    }
    if ((button == 2 || button == 3) && (row = focused(page)) >= 0) {
        uint32_t now = MEM32(s_row[row].radio + 0x2C);
        if (now < (uint32_t)s_row[row].n && !xbox_SettingRowInactive(s_row[row].id)
            && xbox_SettingRowSet(s_row[row].id, s_row[row].v[now]))
            fprintf(stderr, "[PC SETTINGS] set %s = %g\n", k_rows[row].key, xbox_SettingValue(s_row[row].id));
    }
    for (i = 0; i < ROWS; i++)              /* what holds, whoever set it (the overlay, the environment) */
        if (s_row[i].radio)
            show_value(i);
    show_help(page);
}

#endif
