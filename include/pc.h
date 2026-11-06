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

#ifndef PC_H
#define PC_H

#ifndef __TYPE_H_INCLUDED
    #include <type.h>
#endif

#define MAKE_PORT_IN(ASM_TYPE_SFX, TYPE) \
static __inline__ TYPE inport##ASM_TYPE_SFX(unsigned short _port) \
{\
    TYPE _ret;\
    __asm__ volatile ( \
        "in" #ASM_TYPE_SFX " %1, %0" \
        :"=a"(_ret) \
        :"Nd"(_port) \
        :"memory" \
    );\
    return _ret;\
}

#define MAKE_PORT_OUT(ASM_TYPE_SFX, TYPE)\
static __inline__ void outport##ASM_TYPE_SFX(unsigned short port, TYPE val)\
{\
    __asm__ volatile ( \
        "out" #ASM_TYPE_SFX " %0, %1" \
        : \
        :"a"(val), "Nd"(port) \
        :"memory" \
    ); \
}

#define MAKE_PORT_OUTS(ASM_TYPE_SFX, TYPE) \
static __inline__ void outports##ASM_TYPE_SFX(  void*           _mem, \
                                                unsigned        _count, \
                                                unsigned short  _port   ) \
{ \
    __asm__ volatile ( \
        "rep outs" #ASM_TYPE_SFX \
        : \
        :"esi"(_mem),"ecx"(_count),"dx"(_port) \
        :"esi","edi" \
    ); \
}

#define MAKE_PORT_INS(ASM_TYPE_SFX, TYPE) \
static __inline__ void inports##ASM_TYPE_SFX(   void*           _mem, \
                                                unsigned        _count, \
                                                unsigned short  _port   ) \
{ \
    __asm__ volatile ( \
        "rep ins" #ASM_TYPE_SFX \
        : \
        :"esi"(_mem),"ecx"(_count),"dx"(_port) \
        :"esi","edi" \
    ); \
}

MAKE_PORT_OUT(b, unsigned char);
MAKE_PORT_OUT(w, unsigned short);
MAKE_PORT_OUT(l, unsigned int);

MAKE_PORT_OUTS(b, unsigned char);
MAKE_PORT_OUTS(w, unsigned short);
MAKE_PORT_OUTS(l, unsigned int);

MAKE_PORT_IN(b, unsigned char);
MAKE_PORT_IN(w, unsigned short);
MAKE_PORT_IN(l, unsigned int);

MAKE_PORT_INS(b, unsigned char);
MAKE_PORT_INS(w, unsigned short);
MAKE_PORT_INS(l, unsigned int);

#undef MAKE_PORT_OUT
#undef MAKE_PORT_IN

#endif /* IO_H */
