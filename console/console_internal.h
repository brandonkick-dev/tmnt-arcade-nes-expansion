/**
 *    Name:        console_internal.h
 *    Description: what the console version's files share among themselves
 *    Version:     0.1.0
 *    Created:     04-11-2026
 *    Modified:    04-11-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 */
#ifndef TMNT_CONSOLE_INTERNAL_H
#define TMNT_CONSOLE_INTERNAL_H

#include "console.h"
#include "entities/hitbox.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The game's states (game_state) and the attract mode's steps (game_step) the console shows */
#define GAME_STATE_ATTRACT      1u
#define GAME_STATE_GAME         2u
#define ATTRACT_COIN_SCREEN     1u    /* the turtle choice: the coin's screen, the four turtles' pictures */
#define ATTRACT_TITLE          3u    /* the menu's screen: the title's logo */
#define ATTRACT_BEST_PLAYERS    6u    /* OPTIONS: BEST 10 PLAYERS' picture */
#define ATTRACT_CONSOLE_STEP    9u    /* none of the attract's: run_attract runs no step (the presentation) */

/* The console's pages */
enum
{
	PAGE_PRESENTATION,     /* the Konami presentation, at power-on */
	PAGE_ATTRACT,          /* the game's own attract mode, as the cabinet plays it (its story, the title, its demos,
	                          the turtles' profiles, the best players): after the presentation untouched, and after a
	                          while on the menu with nothing pressed (players' issue 20); a key or button, the menu */
	PAGE_MENU,             /* the title's logo and the menu: ARCADE, SPLINTER WAY, LAN, OPTIONS, EXIT, and last
	                          SNOWY CENTRAL PARK (custom stage 101, not in a LAN game) */
	PAGE_SPLINTER_WAY,     /* Splinter Way's modes: NORMAL, BOSS RUSH, RONIN, BACK */
	PAGE_LEVEL_SELECT,     /* the Konami code's level select (guideline 8; the menu's KONAMI CODE while it is tried):
	                          the area to start in, infinite lives */
	PAGE_OPTIONS,          /* over BEST 10 PLAYERS' picture: the DIP switches, the region, the volume, its pages */
	PAGE_VIDEO,            /* OPTIONS > VIDEO: the window's size, full screen, the pixels, WIDE */
	PAGE_SOUND_TEST,       /* OPTIONS > SOUND TEST: the songs by name, the effects, the voices */
	PAGE_CONTROLS,         /* OPTIONS > CONTROLS: each player's keys and game controller buttons */
	PAGE_LAN,              /* the menu's LAN (guideline 20, lan.c): HOST, JOIN, NAME, CONTINUES, BACK, over the same
	                          picture */
	PAGE_LAN_NAME,         /* LAN > NAME: the name written letter by letter */
	PAGE_LAN_ROOMS,        /* LAN > JOIN: the rooms found */
	PAGE_LAN_ROOM,         /* the room hosted or joined: its devices, the host's START */
	PAGE_CHOICE,           /* the coin's screen: the turtle chosen */
	PAGE_STARTING,         /* the chosen turtle's coin and attack going in */
	PAGE_GAME              /* the game's own, from its start to the attract mode */
};

/* OPTIONS and its pages, over the same picture */
#define OPTIONS_PAGE(page) ((page) >= PAGE_OPTIONS && (page) <= PAGE_LAN_ROOM)    /* (and LAN's, over it too) */

/* The games the menus start */
enum
{
	MODE_ARCADE,           /* the arcade game at home: the DIP switches' lives, continues while START is pressed */
	MODE_SPLINTER_WAY      /* Splinter Way's NORMAL: 5 lives and 3 continues */
};

#define SPLINTER_WAY_LIVES      0x05u    /* BCD, as lives_per_credit */
#define SPLINTER_WAY_CONTINUES  3
#define BOSS_RUSH_CONTINUES     0        /* BOSS RUSH's: its 5 lives alone (issue 5: "far too easy") */

typedef struct
{
	uint32_t pressed;          /* the actions pressed since the game's last frame */
	int page;
	int choice;                /* the line chosen on the page */
	int mode;                  /* MODE_*: the game being started or played */
	int turtle;                /* the turtle chosen: 0 Leonardo, 1 Michelangelo, 2 Donatello, 3 Raphael */
	int chooser;               /* the player who chose it */
	bool powered_on;           /* the presentation is over */
	bool quit;
	bool restarting;           /* the pause's RESTART: the same game again, its turtle picked at once */
	int page_frames;           /* the game's frames on the page */
	int idle_frames;           /* the frames on the menu with nothing pressed (the attract mode at MENU_IDLE_FRAMES) */
	bool attract_leaving;      /* the attract mode closing for the menu: its screen being cleared (menu.c) */
	int last_presser;          /* the last player who pressed a button or START (the one who confirms) */
	bool player_coined[CONSOLE_PLAYERS];         /* each player's coin since the game's last frame (COINS: the turtle
	                                                choice's pick, console_coin) */
	uint32_t player_pressed[CONSOLE_PLAYERS];    /* each player's actions since the game's last frame, out of a
	                                                game: his stick, buttons and START (the port's fixed keys go
	                                                with player 1's) */
	bool level_select;         /* the game being started or played is LEVEL SELECT's (or SNOWY CENTRAL PARK's, in area 2): */
	int level_area;            /* its area (0-9, the game's), */
	bool infinite_lives;       /* its lives kept up, */
	bool infinite_health;      /* its turtles' health kept full (Sebas: "que no pueda tener dano ninguna tortuga"), */
	bool original_turtles;     /* every turtle in a red bandana (guideline 18), */
	bool same_turtle;          /* every player the turtle the first one picks (guideline 8), */
	bool ronin;                /* Splinter Way's RONIN (guideline 7): one player, the enemies of four (modes.c) */
	bool boss_rush;            /* Splinter Way's BOSS RUSH (guideline 6): the bosses one after another (modes.c), */
	bool rush_crossing;        /* and an area being crossed to its boss */
	bool level_pending;        /* and its area not yet set in the game started */
	int choice_turtle[CONSOLE_PLAYERS];    /* the turtle choice: each player's turtle there (-1: not in it), */
	bool choice_picked[CONSOLE_PLAYERS];   /* and whether he picked it (kept for the pause's RESTART) */
	int turtle_change[CONSOLE_PLAYERS];    /* a continue's turtle change: the turtle each player has on it, plus 1
	                                          (0: none; console.c's start_pressed, turtle_change_frame) */
} console_state;

extern console_state console;

/* "Everyone the same turtle" (guideline 8): the turtle every player plays in the game (0 Leonardo ... 3 Raphael), each
   on his own slot, or -1 (each his own); a turtle object's kind stays its player's, and the turtle's own tables are
   taken by TURTLE_KIND (same_turtle.c, wide_turtles.c) */
extern int console_same_turtle;
#define TURTLE_KIND(object) (console_same_turtle >= 0 ? (uint8_t)console_same_turtle : OBJECT(object)->kind)

/* Each player's slot (0-3, the cabinet's: its turtle), -1 for none; and the coins put in on each slot this game */
extern int console_slot_of[CONSOLE_PLAYERS];
extern int console_coins_put[CONSOLE_PLAYERS];

/* A player starts on 'slot' (with a coin when he has no lives): the coin's and attack's frames on the board */
void console_join(int slot);

/* The DIP switches of the settings onto the board and into the copies the boot made of them (reset: their
   reading in the boot's own place); and the lives a coin gives by the mode */
void console_apply_dip_switches(void);
void console_set_mode_lives(int mode);

/* The slips of the arcade game's own data put right in the data loaded, once, before the program runs
   (corrections.c) */
void console_correct_data(void);

/* The presentation (presentation.c): its frame in the attract mode, with the actions pressed: true while it
   lasts; its picture over the frame */
bool presentation_frame(uint32_t pressed);
bool presentation_skipped(void);    /* (a key or button cut it short: the menu after it, not the attract mode) */
void presentation_overlay(console_picture *frame);

/* The menus (menu.c): their frame in the attract mode (the page's own, then the attract's step), with the actions
   pressed (any player's) and each player's own; their picture */
void menu_frame(uint32_t pressed, const uint32_t player_pressed[CONSOLE_PLAYERS]);
void menu_overlay(console_picture *frame);
/* The attract mode (menu.c): opened, after the presentation (from the story) or from the menu (from its title); its
   frame, before the attract's step, with the actions pressed: any of them opens the menu */
void console_attract_open(bool after_presentation);
void console_attract_frame(uint32_t pressed, const uint32_t player_pressed[CONSOLE_PLAYERS]);
void turtle_change_overlay(console_picture *frame);    /* (a continue's turtle change, over the game: menu.c) */

/* Splinter Way's modes (modes.c), at each frame before the game's: RONIN's other boxes kept clear; BOSS RUSH's
   crossing (its turtles' controls), its spawn lists' Foot soldiers passed (spawn_enemies), its picture */
void ronin_frame(void);
void boss_rush_start(void);
void boss_rush_frame(void);
bool boss_rush_crossing(void);
void boss_rush_spawns(void);
void boss_rush_overlay(console_picture *frame);

/* WIDE's room for the turtles (wide.c): its sides, as far as the scroll's segment lets the picture go */
void console_wide_turtle_room(int *left, int *right);

/* WIDE on the menus' screens (wide.c), at each of their frames: OPTIONS' background past the board's 320 */
void console_wide_menus(void);

/* WIDE in an area's exit's picture (wide.c): its sides painted with its background's colour */
void wide_picture_sides(console_picture *frame);

/* The LAN game's rooms (lan.c), for the menu's LAN pages: HOST, JOIN (the rooms found, one joined), the room's list
   and the host's START (two devices or more), what went wrong last (until a line is moved to), and the datagrams at
   each frame of those pages */
bool console_lan_host(void);
void console_lan_search(void);
void console_lan_leave(void);
void console_lan_name_changed(void);
bool console_lan_searching(void);
bool console_lan_in_room(void);
bool console_lan_joining(void);
bool console_lan_hosting(void);
int console_lan_room_count(void);
void console_lan_room_text(int index, char *text, size_t size);
bool console_lan_join(int index);
int console_lan_member_count(void);
void console_lan_member_text(int index, char *text, size_t size);
bool console_lan_can_start(void);
void console_lan_start(void);
const char *console_lan_problem(void);
void console_lan_problem_seen(void);
void console_lan_update(void);
void console_lan_game_over(void);
const char *console_lan_waiting(void);    /* (a LAN game held: the device it waits for) */
bool console_lan_free_play(void);    /* (a LAN game's FREE PLAY, its host's: no end to its players' continues) */

/* The console as at power-on (console.c and each file's own state: menu.c, wide.c, wide_turtles.c, modes.c, draw.c),
   for a LAN game's start on every device alike; with 'lan_game' Splinter Way's turtle choice open (menu.c) */
void console_power_on(bool lan_game);
void menu_power_on(bool lan_game);
void wide_power_on(void);
void wide_turtles_power_on(void);
void modes_power_on(void);
void draw_power_on(void);

/* The custom stages' table (custom_stages.c, Bolt 03: SPIKE_03_GLUE.md). Each stage is one entry of operations; the glue,
   boss, art and map files ask for the active stage's and call them, so a second stage adds an entry and no branch.
   Positions are 24.8 fixed point (int32_t here: no custom/ header is needed) */
typedef struct
{
	unsigned first_sprite_code, poses;       /* pose p: sprite cells first + p * 16 (the size 4x4's code) */
	const uint16_t *const *pose_frames;      /* each pose: 16 indexes into sprite_cells (the atlas's frame) */
	const uint8_t (*sprite_cells)[128];
	const uint16_t *sprite_palette;
	unsigned sprite_palette_first;
	unsigned first_tile_code, tile_kinds;    /* kind k (a map's block k): tiles first + k * 16 + ty * 4 + tx */
	const uint16_t *tile_frame;              /* the sheet's: 4 indexes into tile_cells (2x2 cells) a kind, in order */
	const uint8_t (*tile_cells)[128];
	const uint16_t *tile_palette;
	unsigned tile_palette_first;
} custom_art_set;

typedef struct    /* a stage's maps over areas 0 and 1 (custom/stages/stage_map.h) */
{
	unsigned blocks;                         /* how many the blocks are */
	void (*build_blocks)(uint8_t *blocks);
	void (*build_corridor)(uint8_t *map);    /* area 0's */
	void (*build_room)(uint8_t *map);        /* area 1's */
} custom_map_def;

typedef struct
{
	void (*reset)(void);                     /* as the area starts */
	void (*update)(bool ready);              /* each spawn_enemies frame of the play */
	void (*hits)(void);                      /* before draw_sprites */
	void (*draw)(void);                      /* the end of draw_sprites */
	void (*describe)(char *text, size_t size);
	void (*leave)(void);                     /* between frames: the game ends once the boss's area has */
} custom_boss_ops;

typedef struct
{
	uint8_t custom_id;
	void (*reset)(void);                     /* the stage's state back to its start */
	unsigned (*wave_step)(int32_t camera);    /* the camera (from the origin): the enemies of the wave that starts now, else 0 */
	void (*enemy_defeated)(void);
	unsigned (*enemies_alive)(void);
	bool (*waves_done)(void);                /* every wave started */
	int32_t (*camera_limit)(void);           /* furthest the camera may scroll, from the origin */
	int32_t (*slide)(int32_t *speed, int32_t walked_dx);    /* NULL: no ice */
	void (*host_quiet)(void);                /* the host's own events switched off, each frame of the play */
	void (*frame)(int32_t camera);           /* each frame of the play: the stage's own events (NULL: none) */
	void (*palettes)(void);                  /* after the art's palettes, at the end of draw_sprites (NULL: none) */
	void (*describe)(char *text, size_t size);    /* NULL, or ', ...' for console_describe (the test's view) */
	const custom_art_set *art;
	const custom_map_def *map;
	const custom_boss_ops *boss;
	void (*area_start)(void);    /* as each of its areas starts, or NULL */
	bool drill;    /* over two areas: the apartment's drill lands and the boss takes its boss's place (else no drill) */
} custom_stage_ops;

const custom_stage_ops *custom_stage_on(void);                /* the active stage's, on one of its host stages in a game; else NULL */
const custom_stage_ops *custom_stage_ops_current(void);       /* the selected stage's (even off its host), or NULL */

/* The custom stage's glue (custom_glue.c: the waves and scroll lock), called from the overrides in
   wide.c (the area's start, the spawns) and wide_turtles.c (after the turtles' run); each does nothing with the stage off */
void custom_glue_area_start(void);
void custom_glue_spawn(void);
void custom_glue_after_turtles(void);
unsigned custom_glue_strays(void);    /* live objects that are neither turtles nor the waves' enemies (for the test) */

/* The custom stage is over (menu.c): stopped, its art restored, the level select's area as the player had it */
void console_custom_stage_over(void);
bool custom_glue_active(void);    /* the custom stage is on and its play is running */

/* The custom stage's boss, Tora (custom_boss.c): reset as the area starts, updated each spawn_enemies frame once
   'ready', drawn at the end of draw_sprites */
extern const custom_boss_ops tora_boss_ops;      /* Tora's (custom_boss.c), stage 101's boss */
extern const custom_boss_ops shogun_boss_ops;    /* Shogun's (custom_shogun.c), stage 102's */
void custom_boss_reset(void);
void custom_boss_update(bool ready);
void custom_boss_draw(void);
void custom_boss_hits(void);     /* the hits both ways, before draw_sprites */
void custom_boss_describe(char *text, size_t size);    /* ", tora ..." for console_describe, or "" */
void custom_boss_leave(void);    /* between frames: the game ended once the boss's area has */
/* What the custom bosses share (custom_boss.c; Tora's and Shogun's, Bolt 03). The arena: the screen's 320 pixels in the
   turtles' screen x (a picture's x less 96), less half a boss's width each side */
#define CUSTOM_ARENA_LEFT   ((96 + 32) << 8)
#define CUSTOM_ARENA_RIGHT  ((96 + 320 - 32) << 8)
#define CUSTOM_ARENA_FRONT  (16 << 8)    /* the end room's floor in depth (the objects' y), measured by walking a turtle */
#define CUSTOM_ARENA_BACK   (96 << 8)    /* to each side of area 1 */
#define CUSTOM_DEFEATED_FRAMES 120    /* a boss down this long, the area may end */
uint32_t custom_closest_live_turtle(int32_t x);    /* the nearest live turtle to x (24.8): its object, or 0 */
uint32_t custom_reference_turtle(int32_t x);       /* that, or turtle 0 however it is (a boss stays drawn meanwhile) */
void custom_screen_position(uint32_t turtle, int32_t x, int32_t y, int *screen_x, int *screen_y);
unsigned custom_put_picture(unsigned from, uint32_t turtle, int32_t x, int32_t y, int32_t height, uint8_t pose,
	unsigned first_cell, unsigned bank, bool flip);
bool custom_attack_turtles(hit_attack attack, bool flipped, int screen_x, int screen_y, int height, uint8_t reaction,
	uint8_t damage);    /* a boss's attack: the first turtle it reaches is hurt */
void custom_turtles_hit_boss(int screen_x, int screen_y, int height, hit_body body, bool (*take_hit)(uint8_t damage));
/* A turtle hurt as a boss's or a hazard's hit does (check_attacks): its hit routine, the reaction, damage from its health */
void custom_hurt_turtle(uint32_t turtle, uint8_t reaction, uint8_t damage, bool thrown_right);
void custom_glue_ice(uint32_t object, int32_t walked_dx);    /* a turtle's ice slide, after its turtle_move */

/* The custom stage's map (custom_map.c: SNOWY CENTRAL PARK's background, installed over layer B as the area's layers
   start; any other area start takes it away), called from wide.c's start_area_layers */
void custom_map_install(void);
/* Layer B drawn again from the installed map (the game's drill leaves its picture in it) */
void custom_map_redraw(void);

/* The menu's LAN page again: console_back_to_lan_page as a LAN game ends for this device (console.c: after the game's
   game over), console_open_lan_page the page itself (menu.c) */
void console_back_to_lan_page(void);
void console_open_lan_page(void);

/* ---- drawing over the frame (draw.c) ---- */

/* The picture's first column and the one past its last, in the board's x (WIDE's sides past 0 and 319); the
   window's middle, where the centred lines go: the picture's (WIDE), or the board's without its first LEFT_STRIPE
   columns, which the window leaves out */
#define PICTURE_FIRST(picture)  (-(picture)->left)
#define PICTURE_END(picture)    (TMNT_VIDEO_WIDTH + (picture)->right)
int draw_centred_x(const console_picture *frame, int width);

/* Kenney Mini (font.bmp): loaded from 'folder'; its line's height */
bool draw_load_font(const char *folder);
bool draw_load_splash(const char *folder);    /* chevimanports.bmp */
void draw_splash(console_picture *frame, int brightness);    /* 0-256, in the window's middle on black */
#define FONT_HEIGHT 10         /* a capital's: the lit rows of the font's cells */

/* A line of text at x, y (its top), 'scale' times, in 0x00RRGGBB with a shadow under it; its width */
void draw_text(console_picture *frame, int x, int y, int scale, uint32_t colour, const char *text);
void draw_text_centred(console_picture *frame, int y, int scale, uint32_t colour, const char *text);
int draw_text_width(const char *text, int scale);

/* The game's own letters (the fixed layer's 8 x 8 font, as the game's texts write them: capitals, digits, , - . ? !
   and the apostrophe), 'scale' times, at x, y (the top left): in the game's colours for its texts (white over light
   blue: GAME_LETTERS_OWN) or in one colour, their shadow darker; their width */
#define LEFT_STRIPE             6      /* the columns the K052109's layers A and B show 6 pixels further */
#define GAME_LETTER             8
#define GAME_LETTERS_OWN        0xFFFFFFFFu
#define GAME_LETTERS_BANK       0      /* the fixed layer's palette the texts show with (graphics_subjects.txt) */
#define GAME_LETTERS_SHADOW_PEN 11     /* the letters' shadow under them */
void draw_game_letters(console_picture *frame, int x, int y, int scale, uint32_t colour, const char *text);
void draw_game_letters_centred(console_picture *frame, int y, int scale, uint32_t colour, const char *text);
int draw_game_letters_width(const char *text, int scale);

/* The signature's small letters (5 pixels high, the console's own: "@cheviman"), centred, in the game's colours */
void draw_small_letters_centred(console_picture *frame, int y, const char *text);
int draw_small_letters_width(const char *text);

/* A rectangle darkened ('keep': 0-256 of its light kept), or filled */
void draw_shade(console_picture *frame, int x, int y, int width, int height, int keep);
void draw_fill(console_picture *frame, int x, int y, int width, int height, uint32_t colour);

/* A text of the game's (game_texts' 'number') from the fixed layer's character set, 'scale' times, its top
   left cell at x, y, in the palette's 'bank' (its colours, palette RAM); left of 'lit_to' as it is, right of
   it darkened to 'dark' (0-256). Its size in pixels, unscaled */
void draw_game_text(console_picture *frame, uint32_t text_number, int x, int y, int scale, int bank, int lit_to,
	int dark);
void game_text_size(uint32_t text_number, int *width, int *height);

/* The sprites the frame shows (the K051960's list as the video drew it: console_keep_sprites at each frame)
   drawn again over what the console drew */
void draw_board_sprites(console_picture *frame);
void console_keep_sprites(void);

#endif
