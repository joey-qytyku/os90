/*
    Copyright (C) 2026 Joey Qytyku

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are met:
    1. Redistributions of source code must retain the above copyright notice,
    this list of conditions and the following disclaimer.

    2. Redistributions in binary form must reproduce the above copyright notice,
    this list of conditions and the following disclaimer in the documentation
    and/or other materials provided with the distribution.

    3. Neither the name of the copyright holder nor the names of its
    contributors may be used to endorse or promote products derived from this
    software without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS”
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
*/

#ifndef _STDINT_H
#define _STDINT_H

/* This header file may be included by C89 code, but not strict ANSI */
#ifdef __STRICT_ANSI__
    #error "<stdint.h> is a C99 feature and unavailable in strict ANSI"
#endif

typedef          long long  intmax_t;
typedef unsigned long long uintmax_t;

typedef signed char         int8_t;
typedef signed short        int16_t;
typedef signed int          int32_t;
typedef signed long long    int64_t;

typedef unsigned char       uint8_t;
typedef unsigned short      uint16_t;
typedef unsigned int        uint32_t;
typedef unsigned long long  uint64_t;

/*  At least large enough to hold that type.
    This only matters in systems that cannot guarantee exact fit.
    Otherwise, irrelevant in x86. */

typedef int8_t  int_least8_t;
typedef int16_t int_least16_t;
typedef int32_t int_least32_t;
typedef int64_t int_least64_t;

typedef uint8_t  uint_least8_t;
typedef uint16_t uint_least16_t;
typedef uint32_t uint_least32_t;
typedef uint64_t uint_least64_t;

/*
    Most compilers, including for x86, makes these exactly the same as *_least,
    although the ABI does not specify these. As with uint_least these are
    in theory not ABI-stable, but in OS/90 they are.

    The idea of a "fast type to hold N bits" is irrelevant on x86, and even
    the standard does not require it to always be faster.
*/
typedef int8_t  int_fast8_t;
typedef int16_t int_fast16_t;
typedef int32_t int_fast32_t;
typedef int64_t int_fast64_t;

typedef uint8_t  uint_fast8_t;
typedef uint16_t uint_fast16_t;
typedef uint32_t uint_fast32_t;
typedef uint64_t uint_fast64_t;

typedef long intptr_t;
typedef unsigned long uintptr_t;

#define INT8_C(__x)    (__x)
#define INT16_C(__x)   (__x)
#define INT32_C(__x)   (__x)
#define INT64_C(__x)   (__x ## LL)
#define INTMAX_C(__x)  (__x ## LL)

#define UINT8_C(__x)   (__x)
#define UINT16_C(__x)  (__x)
#define UINT32_C(__x)  (__x ## U)
#define UINT64_C(__x)  (__x ## ULL)
#define UINTMAX_C(__x) (__x ## ULL)

/*
    These were in fact never defined in C89.
    PTRDIFF_MIN
    PTRDIFF_MAX
    SIG_ATOMIC_MIN
    SIG_ATOMIC_MAX
    SIZE_MAX
*/

#define PTRDIFF_MAX ( 2147483647)
#define PTRDIFF_MIN (-2147483647-1)

#define SIZE_MAX    (4294967295U)

/*  Narrow types must be `int` constants. The standard ($7.18.2.2) says
    limit definitions must work in preprocessor arithmetic and also must be
    the type that it would become when accounting for integer promotions. */
#define UINT8_MAX  (255U)
#define UINT16_MAX (65535U)
#define UINT32_MAX (4294967295U)
#define UINT64_MAX (18446744073709551615ULL)

#define INT8_MAX   (127)
#define INT16_MAX  (32767)
#define INT32_MAX  (2147483647)
#define INT64_MAX  (9223372036854775807LL)

#define INT8_MIN   (-127)
#define INT16_MIN  (-32767)
#define INT32_MIN  (-2147483647-1)
#define INT64_MIN  (-9223372036854775809LL-1)

#define INTMAX_MIN INT64_MIN
#define INTMAX_MAX INT64_MAX

/*  OS/90 defines wchar_t to be unsigned and 16-bit for consistency with uses
    of UCS-2 in DOS and Windows. */
#define WCHAR_MAX   (65535U)
#define WCHAR_MIN   (0)
#define WINT_MAX    (UINT32_MAX)
#define WINT_MIN    (0)

/*  sig_atomic_t is a signed integer type. The compiler considers it compatible
    with `int` and not `long` */
#define SIG_ATOMIC_MIN INT32_MIN
#define SIG_ATOMIC_MAX INT32_MAX

#endif /*_STDINT_H*/
