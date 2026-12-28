/*
 * pad.c: controllers (libpad). The driver filled the buffers given to
 * PadInitMtap at each vertical blank; here keyboard, mouse and XInput state is
 * written there in the same format. A multitap is in the first socket, with
 * a digital pad for each player: bytes 0 and 1 are its status and id, then for
 * each pad there are 8: status, id, and the active-low button bits.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <xinput.h>
#include <stdlib.h>
#include <string.h>

#include "binds.h"
#include "libpad.h"
#include "psx_internal.h"
#include "psxpc.h"

/* PS1 button bits, as read from buffer bytes 2-3 (active low). */
enum
{
    PAD_SELECT = 0x0001,
    PAD_L3 = 0x0002,
    PAD_R3 = 0x0004,
    PAD_START = 0x0008,
    PAD_UP = 0x0010,
    PAD_RIGHT = 0x0020,
    PAD_DOWN = 0x0040,
    PAD_LEFT = 0x0080,
    PAD_L2 = 0x0100,
    PAD_R2 = 0x0200,
    PAD_L1 = 0x0400,
    PAD_R1 = 0x0800,
    PAD_TRIANGLE = 0x1000,
    PAD_CIRCLE = 0x2000,
    PAD_CROSS = 0x4000,
    PAD_SQUARE = 0x8000,
};

static u_char *pad_buf[2];
static int pad_started;

/* ---- keys, mouse buttons and controller buttons -------------------------------- */

/* Every input has a number: keys and the mouse as in binds.h, then each
 * controller's. binds[] says what they do (binds.c reads it from
 * luvshack.ini). */
#define PADS         4
#define PAD_INPUT(c) (KEY_INPUTS + (c) * JOY_INPUTS)
#define INPUTS       PAD_INPUT(PADS)
#define QUICK_BLANKS 5 /* a quick click lasts long enough for the game to see it */

static struct
{
    unsigned short input;
    unsigned char player, action;
} binds[2 * PLAYERS * ACTIONS * SLOTS];
static volatile int num_binds;
static Binds setup;
static volatile LONG held[INPUTS];
static volatile LONG quick[INPUTS]; /* blanks it still counts as held */
static int has_keys[PLAYERS];       /* a player with any key or mouse button */
static int connected[PADS];

static const unsigned button_bits[ACTIONS] = {
    PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT, PAD_SQUARE, PAD_CROSS, PAD_CIRCLE,
    PAD_TRIANGLE, PAD_L1, PAD_R1, PAD_L2, PAD_R2, PAD_START, PAD_SELECT};

static void load_binds(void)
{
    int d, p, a, s, n = 0;

    if (num_binds != 0)
    {
        return;
    }
    binds_load(&setup, psx_ini_path());
    for (d = 0; d < 2; d++)
    {
        for (p = 0; p < PLAYERS; p++)
        {
            for (a = 0; a < ACTIONS; a++)
            {
                for (s = 0; s < SLOTS; s++)
                {
                    int in = setup.in[d][p][a][s];

                    if (in == 0 || (d == DEV_JOY && setup.controller[p] == 0))
                    {
                        continue;
                    }
                    has_keys[p] |= d == DEV_KEYS;
                    binds[n].input = (unsigned short)(d == DEV_KEYS ? in : PAD_INPUT(setup.controller[p] - 1) + in);
                    binds[n].player = (unsigned char)p;
                    binds[n].action = (unsigned char)a;
                    n++;
                }
            }
        }
    }
    num_binds = n;
}

/* button: Windows' code for it, VK_LBUTTON and so on */
void psx_pad_mouse(int button, int down)
{
    held[button] = down;
    if (down)
    {
        quick[button] = QUICK_BLANKS;
    }
}

/* notches: away from the player is positive */
void psx_pad_wheel(int notches)
{
    quick[notches > 0 ? KEY_WHEEL_UP : KEY_WHEEL_DOWN] = QUICK_BLANKS;
}

/* Lets go of every key, when the window loses the keyboard. */
void psx_pad_release(void)
{
    int i;

    for (i = 0; i < KEY_INPUTS; i++)
    {
        held[i] = 0;
    }
}

/* platform.c passes left and right Shift and Ctrl apart */
void psx_pad_key(int vk, int down)
{
    if (vk > 0 && vk <= 255)
    {
        held[vk] = down;
    }
}

/* What the players' controllers do since the last blank. */
static void read_controllers(void)
{
    static int absent[PADS]; /* asking for a missing controller is slow: not at every blank */
    int c, i, p;

    for (c = 0; c < PADS; c++)
    {
        XINPUT_STATE s;
        unsigned now = 0;
        int used = 0;

        for (p = 0; p < PLAYERS; p++)
        {
            used |= setup.controller[p] == c + 1;
        }
        if (!used || (absent[c] > 0 && --absent[c] > 0))
        {
            continue;
        }
        connected[c] = XInputGetState(c, &s) == ERROR_SUCCESS;
        if (connected[c])
        {
            now = binds_joystick(&s);
        }
        else
        {
            absent[c] = 120;
        }
        for (i = 1; i < JOY_INPUTS; i++)
        {
            held[PAD_INPUT(c) + i] = now >> i & 1;
        }
    }
}

/* The PS1 buttons that a player's inputs are. */
static unsigned bound_buttons(int player)
{
    unsigned bits = 0;
    int i;

    for (i = 0; i < num_binds; i++)
    {
        if (binds[i].player == player && (held[binds[i].input] || quick[binds[i].input] > 0))
        {
            bits |= button_bits[binds[i].action];
        }
    }
    /* a D-pad cannot be pressed on two sides */
    if ((bits & (PAD_LEFT | PAD_RIGHT)) == (PAD_LEFT | PAD_RIGHT))
    {
        bits &= ~(PAD_LEFT | PAD_RIGHT);
    }
    if ((bits & (PAD_UP | PAD_DOWN)) == (PAD_UP | PAD_DOWN))
    {
        bits &= ~(PAD_UP | PAD_DOWN);
    }
    return bits;
}

/* Scripted input for testing: LUVSHACK_INPUT="900+10=START,1500+5=CROSS"
 * holds START on pad 1 from vertical blank 900 for 10 blanks, and so on.
 * The other pads' are written 2START to 4START; a script with any plugs that pad in. */
static const struct
{
    const char *name;
    unsigned bit;
} button_names[] = {
    {"SELECT", PAD_SELECT}, {"START", PAD_START},       {"UP", PAD_UP},         {"RIGHT", PAD_RIGHT},
    {"DOWN", PAD_DOWN},     {"LEFT", PAD_LEFT},         {"L2", PAD_L2},         {"R2", PAD_R2},
    {"L1", PAD_L1},         {"R1", PAD_R1},             {"TRIANGLE", PAD_TRIANGLE}, {"CIRCLE", PAD_CIRCLE},
    {"CROSS", PAD_CROSS},   {"SQUARE", PAD_SQUARE},
};

static unsigned scripted_buttons(int port, int *plugged)
{
    static const char *script;
    static int loaded;
    const char *p;
    unsigned bits = 0;

    if (!loaded)
    {
        loaded = 1;
        script = getenv("LUVSHACK_INPUT");
    }
    for (p = script; p != NULL && *p != 0;)
    {
        char *end;
        unsigned long at = strtoul(p, &end, 10), len = 1;
        size_t n;
        int i, pad;

        if (*end == '+')
        {
            len = strtoul(end + 1, &end, 10);
        }
        if (*end != '=')
        {
            break;
        }
        p = end + 1;
        pad = 0;
        if (*p >= '2' && *p <= '4')
        {
            pad = *p - '1';
            p++;
        }
        if (pad == port)
        {
            *plugged = 1;
        }
        n = strcspn(p, ",");
        for (i = 0; i < (int)(sizeof(button_names) / sizeof(button_names[0])); i++)
        {
            if (pad == port && strlen(button_names[i].name) == n && _strnicmp(p, button_names[i].name, n) == 0 &&
                psx_vblank_count >= at && psx_vblank_count < at + len)
            {
                bits |= button_names[i].bit;
            }
        }
        p += n;
        if (*p == ',')
        {
            p++;
        }
    }
    return bits;
}

/* ---- the buffers ------------------------------------------------------------ */

/* Hardware thread, each vertical blank. Player 1 is always there; the others
 * are if they have keys, or their controller is on. */
void psx_pad_vblank(void)
{
    int p, i;
    u_char *b = pad_buf[0];

    if (!pad_started || b == NULL)
    {
        return;
    }
    read_controllers();
    b[0] = 0;
    b[1] = 0x80;
    for (p = 0; p < PLAYERS; p++)
    {
        u_char *pad = b + 2 + p * 8;
        int plugged = p == 0 || has_keys[p] || (setup.controller[p] != 0 && connected[setup.controller[p] - 1]);
        unsigned bits = scripted_buttons(p, &plugged) | bound_buttons(p);

        memset(pad, 0xFF, 8);
        if (plugged)
        {
            pad[0] = 0;
            pad[1] = 0x41;
            pad[2] = (u_char)~bits;
            pad[3] = (u_char)(~bits >> 8);
        }
    }
    if (pad_buf[1] != NULL)
    {
        pad_buf[1][0] = 0xFF; /* nothing in the second socket */
        pad_buf[1][1] = 0;
    }
    for (i = 0; i < INPUTS; i++)
    {
        if (quick[i] > 0)
        {
            quick[i]--;
        }
    }
}

void PadInitMtap(unsigned char *pad1, unsigned char *pad2)
{
    pad_buf[0] = pad1;
    pad_buf[1] = pad2;
    pad1[0] = pad2[0] = 0xFF;
    load_binds();
}

void PadStartCom(void)
{
    pad_started = 1;
}

void PadStopCom(void)
{
    pad_started = 0;
}
