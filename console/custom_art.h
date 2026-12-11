#ifndef TMNT_CONSOLE_CUSTOM_ART_H
#define TMNT_CONSOLE_CUSTOM_ART_H

/* The custom stage's art (Bolt 02, SPIKE_02_ART.md): Tora's 8 poses and the Snow Park's sky and ground, swapped into
   the sprite and tile memories over graphics only the host area (the street) and Bebop use, and put back on stop.
   The art is generated at build time (CMake: build/gen/tora_art.h, snow_art.h). */

/* Save the 128 sprite cells (0x3240-0x32BF) and 32 tiles (0x4000-0x401F) it overwrites, then overwrite them. Saved
   once: loading again while loaded (a RESTART) only overwrites again */
void custom_art_load(void);

/* Copy the saved graphics back. Safe to call twice, and with nothing loaded */
void custom_art_restore(void);

/* Tora's and the background's palettes, into the board's palette RAM (entries 384-399 and 752-767). The game rewrites
   palettes during its frame, so this goes after its logic: at the end of draw_sprites. Only while the art is loaded */
void custom_art_palettes(void);

#endif /* TMNT_CONSOLE_CUSTOM_ART_H */
