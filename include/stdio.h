/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

#ifndef _STDIO_H
#define _STDIO_H

#include <_port.h>

#ifndef __VA_LIST_DEFINED
typedef char *va_list;
#endif

#ifndef _SIZE_T_DEFINED
    #define _SIZE_T_DEFINED 1
    typedef unsigned long size_t;
#endif

typedef __FILE *FILE;

#define BUFSIZ 1024U
#define EOF (-1)

/* Full buffering */
#define _IOFBF 0

/* FLAG: none of this really matters, it is just a hint.
    I can always use buffering anyway, and then flush immediately. */

/* Line buffering means the input buffer is flushed on newline.
   OS/90 supports this. */
#define _IOLBF 1

/* No buffering */
#define _IONBF 2

/* OS/90 supports LFN. */
#define FILENAME_MAX 255U

/* DOS can open no more than 251 files in practice. */
#define FOPEN_MAX 251U

/* OS/90 has no orientation indicator. */
struct __FILE {
/*  Position into the file. OS/90 does not support files larger than 4G. */
    unsigned long __fpos;

/*  EOF flag. If enabled, getchar returns EOF or -1. */
    unsigned short __eof:1;

/*  _IO?? is stored here. */
    unsigned short __buff_type:2;


    char* __buf;
    char __pushback;
    unsigned short  __dos_handle;
    unsigned short  __fncode;
};

int getc(FILE*);

int printf(const char* __restrict__, ...);
int vprintf(const char* __restrict__, va_list);
int sprintf(const char* __restrict__, char*, ...);

int snprintf(const char* __restrict__, size_t, char*__restrict__, ...);
int vsprintf(const char* __restrict__, char* __restrict__, va_list);
int vsnprintf(const char* __restrict__, size_t, char* __restrict__, va_list);

size_t __bprintf(
    void (*)(char*, const char*, size_t),
    char* __restrict__,
    size_t,
    const char* __restrict__ const,
    va_list
);

#endif /*_STDIO_H*/
