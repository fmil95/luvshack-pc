/*
 * psxpc.h: services of the PC platform layer that have no PsyQ
 * equivalent. Only PLATFORM_PC code in the decomp includes it.
 */
#ifndef PSXPC_H
#define PSXPC_H

#include "psxapi.h"

PSX_DECLS_BEGIN

/* The host: runs `game` with interrupts, input, sound and the window. */
PSXAPI int psx_main(int argc, char **argv, void (*game)(void), void *image);

/* Writes to luvshack.log (and the debugger). */
PSXAPI void psx_log(const char *fmt, ...);
/* An error there is no going on from: shows it and quits. */
PSXAPI void psx_fatal(const char *fmt, ...);

/* Copies `size` bytes at `offset` of the disc file `name` (e.g.
 * "SLUS_009.97;1") into `dst`. Returns 0 if it cannot. */
PSXAPI int psx_read_disc_file(const char *name, unsigned int offset, void *dst, unsigned int size);

/* Hor+: how wide the picture is (320 when it is off), and where in VRAM
 * its buffer i (0 or 1) is. */
PSXAPI int psx_wide_width(void);
PSXAPI void psx_wide_buffer(int i, int *x, int *y);

/* The number after `key=` in luvshack.ini, or `fallback`. */
PSXAPI int psx_setting(const char *key, int fallback);

/* Whether Enter or Space was pressed since the last call. */
PSXAPI int psx_skip_key(void);
/* How much of the picture's light and of the sound gets out, 0 to 1. */
PSXAPI void psx_fade(float level);

PSX_DECLS_END

#endif /* PSXPC_H */
