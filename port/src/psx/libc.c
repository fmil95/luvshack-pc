/*
 * libc.c: the PsyQ C library functions the game calls. The game declares
 * some of them with its own types, so they are exported as psx_<name>
 * (port/include/game_pc.h renames the calls).
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "psx_internal.h"

PSXAPI void *psx_memset(void *p, int c, size_t n)
{
    return memset(p, c, n);
}

PSXAPI int psx_sprintf(char *buf, const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsprintf(buf, fmt, ap);
    va_end(ap);
    return n;
}
