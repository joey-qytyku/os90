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

#ifndef __PORT_H
#define __PORT_H

/*	I have seen build systems do weird stuff with this macro. But it should
	always be defined at the very least.

	OS/90 will not support K&R-style compilers.
*/
#if !defined(__STDC__)
	#error "Standard C is required.
#endif

#if !defined(__GNUC__)
	#error "GCC is required"
#endif

/*	Patch level did not exist in 2.7.x. They also stopped using the 4th
	number at some point and there are no defines for it. */
#if !defined(__GNUC_PATCHLEVEL__)
	#define __GNUC_MINOR__ 0
#endif

/* This is a common way of making GCC version checks simpler. */
#define _PORT_GCCVER (__GNUC__*10000 + __GNUC_MINOR__*100 + __GNUC_PATCHLEVEL__)

/* 	OS/90 will refuse to compile when GCC is older than 2.7.2. However, this
	version cannot report the patch level, so this check is not robust. */
#if _PORT_GCCVER < 20700
	#error "GCC version 2.7.2.1 or newer is required!"
#endif

/*	Align object at any boundary, but only [1,4] are guaranteed to work.
	GCC versions older than that give maximum alignment warnings. */
#define _MAYBE_ALIGN(__a) __attribute__((__aligned__((__a) > 4 ? 4 : (__a))))

/*	Alignment but guaranteed to work with other boundaries
	Requires 3.4.6 currently, may drop later. */
#if _PORT_GCCVER >= 30406
	#define _ALIGN_ANY(__a) __attribute__((__aligned__(__a)))
#endif

/*	Restricted pointers were added in GCC 2.95, along with strict aliasing
	in general. It works the same as the keyword. Before that, it did not exist.
	OS/90 avoids unsafe pointer operations and intends to compile on both
	C89 and C99 modes.

	It should work in C++ too. */
#if _PORT_GCCVER < 29500
	#define __restrict__
#endif

/*	Version of the C standard that the module including this is build with.
	It is defined to 89, 95, 99, or maybe something greater.
	Detecting the version of C++ is NOT handled here.

	The OS/90 C library is currently focused on C99 compliance, but compilers
	for newer versions are allowed. */
#if !defined(__STDC_VERSION__)
	/* __STDC_VERSION__ is not defined by C89 but it is in >= C95 */
	#define _PORT_STD 89
#elif __STDC_VERSION__ == 199409L /* C95 */
	#define _PORT_STD 95
#elif __STDC_VERSION__ == 199901L /* C99 */
	#define _PORT_STD 99
#elif __STDC_VERSION__ == 201112L /* C11 */
	/* Anything above C99. Generally supported using _PORT_STD >= 99 */
	#define _PORT_STD 111
#elif __STDC_VERSION__ == 201710L /* C17 */
	#define _PORT_STD 117
#elif __STDC_VERSION__ == 202311L /* C23 */
	#define _PORT_STD 123
#else
	/* Future versions of C will be based on the year */
	#define _PORT_STD 100 + ((__STDC_VERSION__ / 100) % 100)
#endif

#endif /*__PORT_H*/
