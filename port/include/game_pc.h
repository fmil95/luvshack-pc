/*
 * game_pc.h: forced into every game source of the PC build (CMakeLists.txt).
 *
 * What the game's code takes from the PS1 itself: its fast memory, the memory
 * after the program, and the place that an overlay is loaded at. Here every
 * overlay is linked in, and overlays.c picks the running one.
 */
#ifndef GAME_PC_H
#define GAME_PC_H

#define INCLUDE_ASM_H /* the decomp's own include_asm.h stays out: every function is in C */
#define INCLUDE_ASM(folder, name)
#define INCLUDE_RODATA(folder, name)

/* In gcc's C, a function that is only inline is still there for the other files. */
#define inline
#define __attribute__(x)

/* called without a prototype, and what they return is not a whole register's */
unsigned short func_8004608C(void);
short func_8006936C(short port, short stick);
short func_800693BC(short port, short stick);

/* names of the C runtime's that the game declares in its own way */
#define memset  psx_memset
#define sprintf psx_sprintf

#define PC_HEAP_SIZE 0x400000 /* the PS1 had some 0xEC000 */

extern __declspec(align(16)) unsigned char pc_heap[PC_HEAP_SIZE];
extern __declspec(align(16)) unsigned char pc_scratch[0x400];

/* Makes an overlay ("OVERLAY\\BEES.OVL"), whose file was just read to
 * D_8004644C, the running one, with its data as on the disc. */
void pc_load_overlay(const char *path);

/* Hor+: three minigames show more of their world at the sides (wide.c); the
 * rest of the game is pictures as wide as the PS1's screen, and stays so. */
extern int pc_side;      /* pixels past each edge in the picture being made, 0 if not wide */
extern int pc_next_side; /* the same for the next picture */
void pc_wide_minigame(int id);          /* the minigame that starts; -1 at its end */
void pc_repeat(void *node, float period); /* scenery that comes again every `period` pixels */
int pc_period(void *node);              /* its period, 0 if it has none */
int pc_pixel(float x);  /* the pixel of a position: in a wide picture also one left of 0 is rounded down */
float pc_margin(void);  /* how far past the PS1's edge the wide picture's is, in its widths */
extern __declspec(dllimport) int psx_wide_width(void);
extern __declspec(dllimport) void psx_wide_buffer(int i, int *x, int *y);

extern int pc_hide_loading; /* hide_loading=1: no CD-ROM in the corner while the game loads (main.c) */

/* Enter or Space skips the logos at the start, with a fade (logos.c) */
void pc_screen_starts(int screen);
void pc_screen_picture(void);
int pc_logo_skipped(void); /* it is dark: the logo's screen can end */

/* How one item of a list names the next: words from here (libgpu.h) */
extern __declspec(dllimport) unsigned char *psx_prim_base;
#define PC_LINK(item) ((unsigned int)((unsigned char *)(item) - psx_prim_base) >> 2)

#endif
