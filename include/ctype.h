/*******************************************************************************
    Copyright (C) 2025-2026 Joey Qytyku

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

#ifndef _CTYPE_H
#define _CTYPE_H

/*  It is often faster to inline them because of compiler optimizations
    Otherwise, an external function handles it. Other implementations use
    tables */

static int isalpha(int __c)
{
    return (__c >= 'a' && __c <= 'z') || (__c >= 'A' && __c <= 'Z');
}

static int islower(int __c){return __c >= 'a' && __c <= 'z';}
static int isupper(int __c){return __c >= 'A' && __c <= 'Z';}
static int isdigit(int __c){return __c >= '0' && __c <= '9';}
static int isgraph(int __c){return __c >= 0x21U && __c <= 0x7EU;}
static int isprint(int __c){return __c >= 0x20U && __c <= 0x7EU;}
static int isspace(int __c){return __c == ' ' || __c >= 0x09U && __c <= 0x0DU;}
static int isblank(int __c){return __c == ' ' || __c == '\t';}

int isxdigit(int __c);
int iscntrl (int __c);
int ispunct (int __c);

#endif /*_CTYPE_H*/
