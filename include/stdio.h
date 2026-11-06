/*******************************************************************************
    Copyright (C) 2026 Joey Qytyku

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

#ifndef _STDIO_H
#define _STDIO_H

#include <_port.h>

#ifndef __VA_LIST_DEFINED
typedef char *va_list;
#endif

/*  FILE is technically supposed to be an object type until C11, but OS/90
    does not define it here. Instead, we make it a one byte structure.
    This is what musl does and has always been allowed. */
typedef struct { char __nothing; } *FILE;

#ifndef _SIZE_T_DEFINED
    #define _SIZE_T_DEFINED 1
    typedef unsigned long size_t;
#endif

#if defined(__STDC_HOSTED__)

int printf(const char*, ...);
int vprintf(const char*, va_list);
int sprintf(const char* __restrict__ __f, char* __restrict__ __b, ...);

#endif /*defined(__STDC_HOSTED__)*/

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
