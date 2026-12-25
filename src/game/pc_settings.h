/* pc_settings.h - OPTIONS > PC SETTINGS (pc_settings.c), called by the wrappers in recomp_hooks.c.
 * `fe` is a front-end object, `screen` one of its screens; all are guest addresses. */
#ifndef MERC_PC_SETTINGS_H
#define MERC_PC_SETTINGS_H

#include <stdint.h>

void     merc_pcs_built(uint32_t fe, uint32_t mode);        /* after the screens are built */
void     merc_pcs_freed(uint32_t fe);                       /* after they are freed */
void     merc_pcs_list_built(uint32_t screen);              /* after the OPTIONS list is built */
void     merc_pcs_list_chosen(uint32_t screen);             /* after OPTIONS took A, with our row on it */
int      merc_pcs_is_page(uint32_t screen);
void     merc_pcs_enter(uint32_t screen);                   /* before the game's own enter */
void     merc_pcs_input(uint32_t screen, uint32_t button, uint32_t kind);   /* after the game's own input */
const char *merc_pcs_text(uint32_t hash);                   /* our words, or NULL for the game's */

#define MERC_PCS_ROW 0xD2C5D330u    /* the game's hash of "port.pcsettings.title": the row, and its words */

#endif
