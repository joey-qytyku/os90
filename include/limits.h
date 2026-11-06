/*
    Copyright (C) 2026, Joey Qytyku

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice,
    this list of conditions and the following disclaimer.

    2. Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

    3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
    CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
    SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
    INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
    CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
    ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
    POSSIBILITY OF SUCH DAMAGE.
*/

#ifndef _LIMITS_H
#define _LIMITS_H

#define CHAR_BIT    (8)

/*  These defines must be suitable for preprocessor arithmetic.
    That means no casts are allowed. */
#define SCHAR_MIN   (-128)
#define SCHAR_MAX   (127)
#define UCHAR_MAX   (255U)

/*#define MB_LEN_MAX  (5)*/

#define SHRT_MIN    (-32767)
#define SHRT_MAX    (32767)

#define INT_MIN     (-2147483647-1)
#define INT_MAX     (0x7FFFFFFF)

#define  LONG_MIN   (-2147483647L-1)
#define  LONG_MAX   (0x7FFFFFFF)
#define LLONG_MIN   (-9223372036854775809LL-1)
#define LLONG_MAX   (0x7FFFFFFFFFFFFFFFLL)

#if !defined(__CHAR_UNSIGNED__)
    #error "Char must be unsigned"
#endif

#define CHAR_MIN    (0U)
#define CHAR_MAX    (UCHAR_MAX)
#define USHRT_MAX   (65535)
#define UINT_MAX    (0xFFFFFFFFU)
#define ULONG_MAX   (0xFFFFFFFFU)
#define ULLONG_MAX  (0xFFFFFFFFFFFFFFFFULL)

#endif /*_LIMITS_H*/
