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

/* How one item of a list names the next: words from here (libgpu.h) */
extern __declspec(dllimport) unsigned char *psx_prim_base;
#define PC_LINK(item) ((unsigned int)((unsigned char *)(item) - psx_prim_base) >> 2)

#endif
