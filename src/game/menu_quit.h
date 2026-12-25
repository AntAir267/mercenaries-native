/* menu_quit.h - QUIT GAME, the main menu's last row (menu_quit.c), called by the wrappers in recomp_hooks.c.
 * `screen` is the main menu's list, a guest address. */
#ifndef MERC_MENU_QUIT_H
#define MERC_MENU_QUIT_H

#include <stdint.h>

void merc_quit_built(uint32_t screen);                                  /* after the list is built */
int  merc_quit_before(uint32_t screen, uint32_t button, uint32_t kind); /* before its input; 1: the press is taken */
void merc_quit_after(uint32_t screen);                                  /* after its input */
void merc_quit_update(uint32_t screen);                                 /* every frame the list is up */
const char *merc_quit_text(uint32_t hash);                              /* our words, or NULL for the game's */

#define MERC_QUIT_ROW 0xC89D4055u   /* the game's hash of "port.quitgame.title" */

#endif
