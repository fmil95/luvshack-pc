/*
 * PC replacement for the PsyQ <libapi.h>: BIOS services (events, root
 * counters, critical sections).
 */
#ifndef PSX_LIBAPI_H
#define PSX_LIBAPI_H

#include <sys/types.h>
#include "kernel.h"
#include "psxapi.h"

PSX_DECLS_BEGIN

PSXAPI long SetRCnt(unsigned long spec, unsigned short target, long mode);
PSXAPI long GetRCnt(unsigned long spec);
PSXAPI long GetSr(void);
PSXAPI long StartRCnt(unsigned long spec);
PSXAPI long StopRCnt(unsigned long spec);
PSXAPI long ResetRCnt(unsigned long spec);

PSXAPI long OpenEvent(unsigned long desc, long spec, long mode, long (*func)());
PSXAPI long CloseEvent(long event);
PSXAPI long WaitEvent(long event);
PSXAPI long TestEvent(long event);
PSXAPI long EnableEvent(long event);
PSXAPI long DisableEvent(long event);
PSXAPI void DeliverEvent(unsigned long desc, unsigned long spec);
PSXAPI void UnDeliverEvent(unsigned long desc, unsigned long spec);

PSXAPI int EnterCriticalSection(void);
PSXAPI void ExitCriticalSection(void);
PSXAPI void FlushCache(void);
PSXAPI void InitHeap(unsigned long *head, unsigned long size);

PSX_DECLS_END

#endif /* PSX_LIBAPI_H */
