/* Copyright 2026 Joey Qytyku
/* SPDX-License-Identifier: ISC */

#ifndef _STDIO_H
#define _STDIO_H

#include <_port.h>

#ifndef __VA_LIST_DEFINED
typedef char *va_list;
#endif

#define BUFSIZ 1024U
#define EOF (-1)

/* Full buffering */
#define _IOFBF 0

/* Line buffering means the input buffer is flushed on newline.
   OS/90 supports this. */
#define _IOLBF 1

/* No buffering */
#define _IONBF 2

/* OS/90 supports LFN and comes with a compliant FAT driver. */
#define FILENAME_MAX 255U

/* DOS can open no more than 251 files in practice. */
#define FOPEN_MAX 251U

/* OS/90 has no orientation indicator. */
typedef struct {
    unsigned long   __fpos;
    unsigned        __eof:1;
    unsigned        __enbuff:1;
    unsigned        __iobuff:2;
    char*           __buf;
    char            __pushback;
    unsigned short  __dos_handle;
    unsigned long (*__op)(unsigned, ...);
} __FILE;

typedef __FILE *__FILE;

#ifndef _SIZE_T_DEFINED
    #define _SIZE_T_DEFINED 1
    typedef unsigned long size_t;
#endif

int getc(FILE*);

int printf(const char*, ...);
int vprintf(const char*, va_list);
int sprintf(const char* __restrict__ __f, char* __restrict__ __b, ...);

int snprintf(const char*__restrict__ _F, size_t _N, char*__restrict__  _B, ...);
int vsprintf(const char* __restrict__ _F, char* __restrict__ _B, va_list _V);
int vsnprintf(const char* __restrict__ _F, size_t _N, char* __restrict__ _B,
                va_list _V);
size_t
__bprintf(
    void (*)(char*, const char*, size_t),
    char* __restrict__,
    size_t,
    const char* __restrict__ const,
    va_list
);

#endif /*_STDIO_H*/
