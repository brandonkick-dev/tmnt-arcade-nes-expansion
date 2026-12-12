#ifndef TMNT_CONSOLE_CUSTOM_ART_H
#define TMNT_CONSOLE_CUSTOM_ART_H

#include <stdint.h>

/* The custom stages' art (Bolt 02, SPIKE_02_ART.md; Bolt 03: the active stage's custom_art_set, console_internal.h, from
   custom_stages.c): sprite poses and background tiles swapped into the sprite and tile memories over graphics only the
   host area and its bosses use, and put back on stop. Stage 101: Tora's 8 poses and the Snow Park's sky and ground,
   generated at build time (CMake: build/gen/tora_art.h, snow_art.h). */

/* Save the sprite cells and tiles the active set overwrites (stage 101: 0x3240-0x32BF and 0x4000-0x401F), then overwrite them. Saved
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
