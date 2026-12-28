/*
 * wide.c: Hor+, the minigames whose world goes on past the PS1's screen, and
 * their scenery (port/include/game_pc.h).
 *
 * The scenery is a few pieces that go around: one that leaves at the left
 * comes back at the right, so a wider view would see the gap. The nodes of
 * such pieces are noted here with how far around is, and are drawn again that
 * far to both sides (decomp: node.c).
 */
#include <math.h>
#include <stddef.h>

#include "psxpc.h"

enum
{
    STAMPEDE = 1,
    PARACHUTE = 9,
    PIZZA_PATROL = 17
};

#define SHORE     72 /* how far the shore that Parachute ends at goes on past the edge */
#define MAX_NODES 128

static struct
{
    void *node;
    int period;
} repeats[MAX_NODES];
static int repeat_count;

int pc_side;
int pc_next_side;

void pc_wide_minigame(int id)
{
    int side = 0;

    repeat_count = 0;
    if (id == STAMPEDE || id == PARACHUTE || id == PIZZA_PATROL)
    {
        side = (psx_wide_width() - 320) / 2;
    }
    if (id == PARACHUTE && side > SHORE)
    {
        side = SHORE;
    }
    pc_next_side = side;
}

void pc_repeat(void *node, float period)
{
    int i;

    if (pc_next_side == 0)
    {
        return;
    }
    for (i = 0; i < repeat_count; i++)
    {
        if (repeats[i].node == node)
        {
            return;
        }
    }
    if (repeat_count < MAX_NODES)
    {
        repeats[repeat_count].node = node;
        repeats[repeat_count].period = (int)(period + 0.5f);
        repeat_count++;
    }
}

int pc_period(void *node)
{
    int i;

    if (pc_side != 0)
    {
        for (i = 0; i < repeat_count; i++)
        {
            if (repeats[i].node == node)
            {
                return repeats[i].period;
            }
        }
    }
    return 0;
}

/* The game's conversion rounds to 0: neighbours on both sides of the PS1's
 * edge would be a pixel apart. So would they where a sum falls just short of
 * a whole pixel. */
int pc_pixel(float x)
{
    return pc_side != 0 ? (int)floorf(x + 0.01f) : (int)x;
}

/* The narrowest of their screens is 316 wide, and starts at the left. */
float pc_margin(void)
{
    return pc_next_side != 0 ? (pc_next_side + 4) / 316.0f : 0.0f;
}
