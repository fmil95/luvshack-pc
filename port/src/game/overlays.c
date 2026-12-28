/*
 * overlays.c: the running overlay, the data that stays on the player's disc,
 * and the memory that the game had by address (port/include/game_pc.h).
 */
#include <stdlib.h>
#include <string.h>

#include "psxpc.h"

#define HEAP_SIZE    0x400000 /* game_pc.h's PC_HEAP_SIZE */
#define OVERLAY_SIZE 0x40000  /* the largest file has 0x30000 */

typedef void (*OverlayFn)(void);

/* An array that the decomp does not have the contents of */
typedef struct
{
    void *data;
    unsigned int offset; /* in the file */
    unsigned int size;
} DiscData;

typedef struct
{
    const char *name;
    const OverlayFn *calls;
    int *begin, *end; /* its variables */
    const DiscData *data;
    int data_count;
    unsigned char *clean; /* the variables' initial values */
} Overlay;

#include "overlay_table.inc"

__declspec(align(16)) unsigned char pc_heap[HEAP_SIZE];
__declspec(align(16)) unsigned char pc_scratch[0x400];

/* Overlays' files are read to here, as the game expects; only the data that
 * is not in the program is used. */
static unsigned char file[OVERLAY_SIZE];
void *D_8004644C = file;

/* what overlay_calls.asm jumps through */
OverlayFn pc_overlay_fn[OVERLAY_CALLS];

/* The game calls a function that the running overlay does not have. On the
 * PS1 that ran whatever code was at the address. */
static void missing(void)
{
    psx_log("overlay: call to a function the running overlay does not have\n");
}

/* On the PS1, loading an overlay brought all of its variables back. */
void pc_load_overlay(const char *path)
{
    const char *slash = strrchr(path, '\\');
    const char *name = slash != NULL ? slash + 1 : path;
    int i, k;

    for (i = 0; i < OVERLAYS; i++)
    {
        Overlay *o = &overlays[i];
        size_t size = (unsigned char *)o->end - (unsigned char *)o->begin;

        if (_stricmp(o->name, name) != 0)
        {
            continue;
        }
        if (o->clean == NULL)
        {
            o->clean = (unsigned char *)malloc(size);
            if (o->clean == NULL)
            {
                psx_fatal("Out of memory");
            }
            for (k = 0; k < o->data_count; k++)
            {
                memcpy(o->data[k].data, file + o->data[k].offset, o->data[k].size);
            }
            memcpy(o->clean, o->begin, size);
        }
        memcpy(o->begin, o->clean, size);
        for (k = 0; k < OVERLAY_CALLS; k++)
        {
            pc_overlay_fn[k] = o->calls[k] != NULL ? o->calls[k] : missing;
        }
        psx_log("overlay: %s\n", o->name);
        return;
    }
    psx_fatal("There is no overlay %s", path);
}

/* The same for the main program's, once at the start. */
void pc_read_program_data(void)
{
    int k;

    for (k = 0; k < sizeof(program_data) / sizeof(program_data[0]); k++)
    {
        const DiscData *d = &program_data[k];

        if (!psx_read_disc_file(PROGRAM_FILE, d->offset, d->data, d->size))
        {
            psx_fatal("%s is not on the disc: is it South Park: Chef's Luv Shack (USA), SLUS-00997?", PROGRAM_FILE);
        }
    }
}
