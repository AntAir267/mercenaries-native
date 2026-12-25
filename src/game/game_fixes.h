/* game_fixes.h - bugs of the game (and one of the runtime's) worked around in the port (game_fixes.c;
 * DESIGN.md, "Game fixes"). Called by the wrappers in recomp_hooks.c. */
#ifndef MERC_GAME_FIXES_H
#define MERC_GAME_FIXES_H

#include <stdint.h>

int  merc_fix_on(void);                         /* 0 with MERC_RETAIL=1, for an A/B */
int  merc_stream_unplayed(uint32_t stream);     /* XACT: a slot was read and not yet played */
void merc_cue_freed(uint32_t cue);              /* XACT: this cue goes away */
int  merc_stream_idle(uint32_t q);              /* world streaming: only the budget holds the next read back */
int  merc_voice_defer(uint32_t script, uint32_t name);  /* a voice line didn't start: 1 = its callback waits */
void merc_voice_begin(void);                    /* a script call starts */
void merc_voice_end(void);                      /* and ends: the waiting callbacks run after the outermost */
void merc_voice_cancel(uint32_t script);        /* this script goes away */
void merc_path_list_full(void);                 /* from the generated C (tools/patch-gen.py) */

#endif
