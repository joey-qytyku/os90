/*******************************************************************************
    Copyright (C) 2026, Joey Qytyku

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice,
    this list of conditions and the following disclaimer.

    2. Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

    3. Neither the name of the copyright holder nor the names of its
	contributors may be used to endorse or promote products derived from this
	software without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
	AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
	IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
	ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
	LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
    CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
    SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
    INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
    CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
    ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
    POSSIBILITY OF SUCH DAMAGE.
*******************************************************************************/

#ifndef _STRING_H
#define _STRING_H

#include "_port.h"

/* Only size_t and NULL are defined by string.h */

#ifndef NULL
    #define NULL 0
#endif

#ifndef _SIZE_T_DEFINED
    #define _SIZE_T_DEFINED
    typedef unsigned long size_t;
#endif

#define __r __restrict__

void* memset(
    void*   __dest,
    int     __fill,
    size_t  __n);

void* memcpy(
    void* __r       __dest,
    const void* __r __src,
    size_t          __n);

int memcmp(
    const void* __lhs,
    const void* __rhs,
    size_t      __n);

void* memmove(
    void*       __dest,
    const void* __src,
    size_t      __n);

void* memchr(
    const void* __into,
    int         __chr,
    size_t      __n);

char* strcpy(
    char* __r       __dest,
    const char* __r __src);

char* strncpy(
    char* __r       __dest,
    const char* __r __src,
    size_t          __n);

char* strcat(
    char* __r       __dest,
    const char* __r __src);

char* strncat(
    char* __r       __dest,
    const char* __r __src,
    size_t          __n);

int strcmp(
    const char* __lhs,
    const char* __rhs);

size_t strlen(const char* __s);

#ifndef __STRICT_ANSI__

/* OS/90 supports some BSD extensions */

char* stpcpy(
    char* __r __dest,
    const char* __r __src,
    size_t __size);

static __inline__
void bzero(
    void* __dest,
    size_t __n)
{
    (void)memset(__dest, 0, __n);
}

#endif /*__STRICT_ANSI__*/

#undef __r

#endif /*_STRING_H*/
