/*******************************************************************************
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
*******************************************************************************/

#ifndef _STDDEF_H
#define _STDDEF_H

/*
    Synopsis
    - size_t
    - ptrdiff_t
    - offsetof
    - _ssize_t (extension)
*/

#ifndef NULL
    #define NULL 0
#endif

/*
size_t in i386 GCC is universally unsigned long in nearly every compiler I have
tested so far, except for Open Watcom. That means per the standard, size_t is
not compatible with uint. In practice nothing really happens, but it is
important to note sizeof returns an unsigned long as a result.

Despite this, all the ABI documents I have read say that it is an unsigned int!
However, this does nothing at the calling convention boundary and probably
is meant to say that size_t is unsigned and 32-bit.

size_t is defined in very deep internals of GCC and is really not worth it
to change for something that has clearly never been a problem in decades.

Most operating systems follow:
    sizeof(long) == sizeof(void*) == sizeof(size_t)
*/

#ifndef _SIZE_T_DEFINED
    #define _SIZE_T_DEFINED 1
    typedef unsigned long size_t;
#endif

typedef long _ssize_t;

#ifndef _PTRDIFF_T_DEFINED
    #define _PTRDIFF_T_DEFINED
    typedef long ptrdiff_t;
#endif

#if !defined(offsetof)
    #define offsetof(__type, __member) ((size_t)&(((__type*)0).__member))
#endif

#endif /*_STDDEF_H*/
