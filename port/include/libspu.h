/*
 * PC replacement for the PsyQ <libspu.h> (only what the game calls),
 * implemented over the voice interface of spu.h.
 */
#ifndef PSX_LIBSPU_H
#define PSX_LIBSPU_H
#include <sys/types.h>
#include "psxapi.h"

PSX_DECLS_BEGIN

#define SPU_OFF        0
#define SPU_ON         1
#define SPU_OFF_ENV_ON 2 /* keyed off, dying away */
#define SPU_ON_ENV_OFF 3 /* keyed on, and it has ended */

#define SPU_VOICE_VOLL (1 << 0)
#define SPU_VOICE_VOLR (1 << 1)
#define SPU_VOICE_PITCH (1 << 4)
#define SPU_VOICE_WDSA (1 << 7) /* where it starts */
#define SPU_VOICE_ADSR 0xFF00   /* the envelope, a bit for each part */

#define SPU_COMMON_MVOLL (1 << 0)
#define SPU_COMMON_MVOLR (1 << 1)

typedef struct
{
    short left, right;
} SpuVolume;

typedef struct
{
    u_long voice; /* a bit for each voice */
    u_long mask;  /* the attributes to set */
    SpuVolume volume, volmode, volumex;
    u_short pitch, note, sample_note;
    short envx;
    u_long addr, loop_addr;
    long a_mode, s_mode, r_mode; /* 1: straight up, 3: straight down, others are curves */
    u_short ar, dr, sr, rr, sl;
    u_short adsr1, adsr2;
} SpuVoiceAttr;

typedef struct
{
    u_long mask;
    SpuVolume mvol, mvolmode, mvolx;
    long cd[3], ext[3];
} SpuCommonAttr;

/* Streaming: voices that go round in a buffer, filled half by half */
#define SPU_ST_NOT_AVAILABLE 0
#define SPU_ST_STOP          2
#define SPU_ST_IDLE          3
#define SPU_ST_PREPARE       4
#define SPU_ST_START         5
#define SPU_ST_PLAY          6
#define SPU_ST_FINAL         8

typedef struct
{
    u_char status;     /* the game sets SPU_ST_STOP for its last piece */
    long last_size;    /* of that piece */
    u_long buf_addr;   /* in sound RAM */
    u_long data_addr;  /* the next half's data */
} SpuStVoiceAttr;

typedef struct
{
    long size; /* of the buffers */
    long low_priority;
    SpuStVoiceAttr voice[24];
} SpuStEnv;

typedef long (*SpuStCallback)(u_long voices, long status);

PSXAPI void SpuInit(void);
PSXAPI void SpuQuit(void);
PSXAPI long SpuInitMalloc(long count, char *table);
PSXAPI long SpuMalloc(long size); /* -1: there is no room */
PSXAPI void SpuFree(u_long addr);
PSXAPI void SpuSetCommonAttr(SpuCommonAttr *attr);
PSXAPI void SpuSetVoiceAttr(SpuVoiceAttr *attr);
PSXAPI void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr);
PSXAPI void SpuSetKey(long on_off, u_long voices);
PSXAPI void SpuGetAllKeysStatus(char *status);
PSXAPI long SpuSetTransferMode(long mode);
PSXAPI u_long SpuSetTransferStartAddr(u_long addr);
PSXAPI u_long SpuWrite(u_char *data, u_long size);

PSXAPI SpuStEnv *SpuStInit(long mode);
PSXAPI long SpuStQuit(void);
PSXAPI long SpuStGetStatus(void);
PSXAPI long SpuStTransfer(long what, u_long voices);
PSXAPI SpuStCallback SpuStSetPreparationFinishedCallback(SpuStCallback func);
PSXAPI SpuStCallback SpuStSetTransferFinishedCallback(SpuStCallback func);
PSXAPI SpuStCallback SpuStSetStreamFinishedCallback(SpuStCallback func);

PSX_DECLS_END
#endif
