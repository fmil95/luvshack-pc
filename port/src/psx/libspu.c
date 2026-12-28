/*
 * libspu.c: native libspu over the voice interface of spu.h: voices, sound
 * RAM and SpuSt, which plays music from a buffer that the game fills again
 * half by half as it is played.
 */
#include <string.h>

#include "libspu.h"
#include "psx_internal.h"
#include "spu.h"

static volatile u_long keyed; /* voices that were keyed on, and not off since */

/* ---- sound RAM -------------------------------------------------------- */

static u_long transfer_addr;

void SpuInit(void)
{
    spu_init();
    keyed = 0;
}

void SpuQuit(void)
{
    SpuSetKey(SPU_OFF, 0xFFFFFF);
}

long SpuInitMalloc(long count, char *table)
{
    return count; /* spu.c has its own table */
}

long SpuMalloc(long size)
{
    uint32_t addr = size > 0 ? spu_alloc((uint32_t)size) : 0;

    if (addr == 0)
    {
        psx_log("sound: no room for %ld bytes\n", size);
        return -1;
    }
    return (long)addr;
}

void SpuFree(u_long addr)
{
    spu_free(addr);
}

long SpuSetTransferMode(long mode)
{
    return mode;
}

u_long SpuSetTransferStartAddr(u_long addr)
{
    transfer_addr = (addr + 7) & ~7u;
    return transfer_addr;
}

/* The size is rounded up to the 64 bytes that go at once, as there. */
u_long SpuWrite(u_char *data, u_long size)
{
    spu_upload(transfer_addr, data, size);
    return size;
}

/* ---- voices ------------------------------------------------------------- */

void SpuSetCommonAttr(SpuCommonAttr *attr)
{
    static short left = 0x3FFF, right = 0x3FFF;

    if (attr->mask & SPU_COMMON_MVOLL) left = attr->mvol.left;
    if (attr->mask & SPU_COMMON_MVOLR) right = attr->mvol.right;
    spu_set_master_volume(left, right);
}

void SpuSetVoiceAttr(SpuVoiceAttr *a)
{
    static short volume[SPU_VOICES][2];
    int v;

    for (v = 0; v < SPU_VOICES; v++)
    {
        if (!(a->voice >> v & 1))
        {
            continue;
        }
        if (a->mask & (SPU_VOICE_VOLL | SPU_VOICE_VOLR))
        {
            if (a->mask & SPU_VOICE_VOLL) volume[v][0] = a->volume.left;
            if (a->mask & SPU_VOICE_VOLR) volume[v][1] = a->volume.right;
            spu_voice_set_volume(v, volume[v][0], volume[v][1]);
        }
        if (a->mask & SPU_VOICE_PITCH)
        {
            spu_voice_set_pitch(v, a->pitch);
        }
        if (a->mask & SPU_VOICE_WDSA)
        {
            spu_voice_set_start(v, a->addr);
        }
        if (a->mask & SPU_VOICE_ADSR)
        { /* the game always sets all of it */
            int up = a->a_mode == 5, down = a->s_mode == 3 || a->s_mode == 7, curve = a->s_mode >= 5;

            spu_voice_set_adsr(v, (uint16_t)(up << 15 | (a->ar & 0x7F) << 8 | (a->dr & 15) << 4 | (a->sl & 15)),
                               (uint16_t)(curve << 15 | down << 14 | (a->sr & 0x7F) << 6 | (a->r_mode == 7) << 5 | (a->rr & 31)));
        }
    }
}

void SpuSetKey(long on_off, u_long voices)
{
    int v;

    for (v = 0; v < SPU_VOICES; v++)
    {
        if (!(voices >> v & 1))
        {
            continue;
        }
        if (on_off == SPU_ON)
        {
            keyed |= 1u << v;
            spu_voice_key_on(v);
        }
        else
        {
            keyed &= ~(1u << v);
            spu_voice_key_off(v);
        }
    }
}

void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr)
{
    SpuSetVoiceAttr(attr);
    SpuSetKey(SPU_ON, attr->voice);
}

void SpuGetAllKeysStatus(char *status)
{
    int v;

    for (v = 0; v < SPU_VOICES; v++)
    {
        int sounds = spu_voice_active(v);

        status[v] = (char)(keyed >> v & 1 ? (sounds ? SPU_ON : SPU_ON_ENV_OFF) : (sounds ? SPU_OFF_ENV_ON : SPU_OFF));
    }
}

/* ---- streaming ------------------------------------------------------------ */

/* Only the game's: one voice, 0. The voice goes round in the buffer. When it
 * has left a half, the interrupt puts the next piece there and tells the game
 * that its memory is free for the one after. */
static SpuStEnv env;
static SpuStCallback prepared_cb, transferred_cb, finished_cb;
static volatile int st_status = SPU_ST_NOT_AVAILABLE;
static volatile int st_prepared;   /* the first half is there: to be told */
static int st_half;                /* which one it plays */

#define BLOCK 16

/* A piece's blocks, with the flags that the buffer needs instead of the file's. */
static void put_piece(int half, uint32_t size, int last)
{
    static uint8_t piece[0x10000];
    uint32_t room = (uint32_t)env.size / 2, at = env.voice[0].buf_addr + half * room, i;
    const uint8_t *from = (const uint8_t *)env.voice[0].data_addr;

    room = room > sizeof(piece) ? sizeof(piece) : room;
    size = (size > room ? room : size) & ~(uint32_t)(BLOCK - 1);
    memcpy(piece, from, size);
    memset(piece + size, 0, room - size);
    for (i = 0; i < size; i += BLOCK)
    {
        piece[i + 1] = 0;
    }
    if (half == 0)
    {
        piece[1] = 4; /* it goes round to here */
    }
    if (last)
    { /* a silent end: the voice stops there */
        i = size < room ? size : room - BLOCK;
        piece[i + 1] |= 1;
    }
    else if (half == 1)
    {
        piece[room - BLOCK + 1] |= 3;
    }
    spu_upload(at, piece, room);
}

static void st_idle(void)
{
    st_status = SPU_ST_IDLE;
    st_prepared = 0;
}

int psx_spu_irq_pending(void)
{
    if (st_status == SPU_ST_PREPARE)
    {
        return st_prepared || env.voice[0].status == SPU_ST_STOP;
    }
    if (st_status == SPU_ST_START)
    {
        return 1;
    }
    if (st_status == SPU_ST_PLAY || st_status == SPU_ST_FINAL)
    {
        int second = spu_voice_address(0) >= env.voice[0].buf_addr + (uint32_t)env.size / 2;

        return !(keyed & 1) || !spu_voice_active(0) || (st_status == SPU_ST_PLAY && second != st_half);
    }
    return 0;
}

/* Tells the game that the memory of a piece is free. It may have said that there is no other. */
static void next_piece(int half)
{
    int last = env.voice[0].status == SPU_ST_STOP;

    put_piece(half, last ? (uint32_t)env.voice[0].last_size : (uint32_t)env.size / 2, last);
    st_status = last ? SPU_ST_FINAL : SPU_ST_PLAY;
    if (!last && transferred_cb != NULL)
    {
        transferred_cb(1, st_status);
    }
}

void psx_spu_irq(void)
{
    if (!psx_spu_irq_pending())
    {
        return;
    }
    switch (st_status)
    {
        case SPU_ST_PREPARE:
            if (env.voice[0].status == SPU_ST_STOP)
            { /* the game does not want it any more */
                st_idle();
                break;
            }
            st_prepared = 0;
            if (prepared_cb != NULL)
            {
                prepared_cb(1, SPU_ST_PREPARE);
            }
            break;
        case SPU_ST_START:
            next_piece(1);
            break;
        default:
            if (!(keyed & 1) || !spu_voice_active(0))
            {
                int ended = keyed & 1;

                st_idle();
                if (ended && finished_cb != NULL)
                {
                    finished_cb(1, SPU_ST_FINAL);
                }
                break;
            }
            st_half ^= 1;
            next_piece(!st_half);
            break;
    }
}

SpuStEnv *SpuStInit(long mode)
{
    memset(&env, 0, sizeof(env));
    st_idle();
    return &env;
}

long SpuStQuit(void)
{
    st_status = SPU_ST_NOT_AVAILABLE;
    st_prepared = 0;
    return SPU_ST_IDLE;
}

long SpuStGetStatus(void)
{
    psx_safe_point();
    return st_status;
}

long SpuStTransfer(long what, u_long voices)
{
    if (what == SPU_ST_PREPARE && st_status == SPU_ST_IDLE)
    {
        put_piece(0, (uint32_t)env.size / 2, 0);
        st_prepared = 1;
        st_status = SPU_ST_PREPARE;
    }
    else if (what == SPU_ST_START && st_status == SPU_ST_PREPARE)
    {
        st_half = 0;
        SpuSetKey(SPU_ON, 1);
        st_status = SPU_ST_START;
    }
    else
    {
        psx_log("sound: stream command %ld in state %d\n", what, st_status);
        return -1;
    }
    psx_irq_raise();
    return what;
}

SpuStCallback SpuStSetPreparationFinishedCallback(SpuStCallback func)
{
    SpuStCallback old = prepared_cb;

    prepared_cb = func;
    return old;
}

SpuStCallback SpuStSetTransferFinishedCallback(SpuStCallback func)
{
    SpuStCallback old = transferred_cb;

    transferred_cb = func;
    return old;
}

SpuStCallback SpuStSetStreamFinishedCallback(SpuStCallback func)
{
    SpuStCallback old = finished_cb;

    finished_cb = func;
    return old;
}
