/* PC replacement for the PsyQ <libpad.h> (port/src/psx/pad.c). */
#ifndef PSX_LIBPAD_H
#define PSX_LIBPAD_H
#include <sys/types.h>
#include "psxapi.h"

PSX_DECLS_BEGIN

PSXAPI void PadInitMtap(unsigned char *pad1, unsigned char *pad2);
PSXAPI void PadStartCom(void);
PSXAPI void PadStopCom(void);

PSX_DECLS_END
#endif
