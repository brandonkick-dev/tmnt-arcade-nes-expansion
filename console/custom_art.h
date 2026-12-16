#ifndef TMNT_CONSOLE_CUSTOM_ART_H
#define TMNT_CONSOLE_CUSTOM_ART_H

#include <stdint.h>

/* The custom stages' art (Bolt 02, SPIKE_02_ART.md; Bolt 03: the active stage's custom_art_set, console_internal.h, from
   custom_stages.c): the boss's poses and the background blocks' tiles swapped into the sprite and tile memories over
   graphics the stage does not otherwise draw, and put back on stop. Generated at build time (CMake: build/gen). */

/* Save the sprite cells and tiles the active set overwrites (the boss's cells; tiles from 0x0800), then overwrite them. Saved
   once: loading again while loaded (a RESTART) only overwrites again */
void custom_art_load(void);

/* Copy the saved graphics back. Safe to call twice, and with nothing loaded */
void custom_art_restore(void);

/* The set's sprite and background palettes, into the board's palette RAM (stage 101: entries 384-399 and 752-767). The game rewrites
   palettes during its frame, so this goes after its logic: at the end of draw_sprites. Only while the art is loaded */
void custom_art_palettes(void);

/* One colour of the board's palette RAM, as the art's palettes are written (for a stage's palettes hook) */
void custom_art_set_colour(unsigned entry, uint16_t colour);

#endif /* TMNT_CONSOLE_CUSTOM_ART_H */
