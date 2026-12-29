/*
 * logos.c: Enter or Space skips the logo on the screen at the start of the
 * game (port/include/game_pc.h).
 *
 * The picture and the sound fade out first. The screen ends in the dark, as it
 * would have by itself, and the next one fades in.
 */
#include "psxpc.h"

enum
{
    LEGAL = 1,
    COMEDY = 3 /* the last one; the intro after it is skipped with Start, as on the PS1 */
};

#define FADE   20 /* pictures for all of it, a third of a second */
#define SETTLE 6  /* pictures that a screen takes to be there */

static int logo;     /* one is on */
static int skipping; /* and is fading out */
static int settle;
static int light = FADE;

void pc_screen_starts(int screen)
{
    logo = screen >= LEGAL && screen <= COMEDY;
    skipping = 0;
    settle = SETTLE;
    psx_skip_key(); /* one pressed before is not for this screen */
}

/* Each picture of a screen */
void pc_screen_picture(void)
{
    if (settle > 0)
    {
        settle--;
    }
    else if (logo && psx_skip_key())
    {
        skipping = 1;
    }
    if (skipping && light > 0)
    {
        light--;
    }
    else if (!skipping && settle == 0 && light < FADE)
    {
        light++;
    }
    psx_fade((float)light / FADE);
}

int pc_logo_skipped(void)
{
    return skipping && light == 0;
}
