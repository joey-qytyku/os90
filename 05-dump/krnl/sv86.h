/*
	Copyright (C) 2022-2026, Joey Qytyku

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
*/

#ifndef SV86_H
#define SV86_H

#ifndef __TYPE_H_INCLUDED
	#include "type.h"
#endif

#include "sv86.h"

typedef int (*V86_handler_fn_t)(REGS*);

/*
    SimulateINTxH is the function responsible for handling all entry to real
    mode from a userspace program and executing in elevated priority a needed.
    DPMI requires (most) INT calls to go to a PM handler first and if there
    isn't one, it goes to real mode, and SimulateINTxH is used.
    In real mode, it goes to a real mode handler.

    Callbacks to protected mode also exist, which are handled by INTxH itself
    > How though? we have to pause INTxH then!

    OS/90 uses two types of hooking in order or priority:
    - Stack
    - First come first serve

    FCFS hooks are the most commonly used. The most recently installed hook is
    the one that executes first if stack hooks did not consume a request.

    */
typedef struct V86_handler_t {
	const char* id;
	V86_handler_fn_t fn;
	unsigned long next;
}V86_handler_t;

u32 V86xH(u32, REGS*);

u32 EnterV86(REGS*);

void InitV86(void);


#endif /* SV86_H */
