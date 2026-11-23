/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

        .text
        .globl memcmp

        .align 4
memcmp:
        mov     %edi,%edx
        mov     %esi,%eax

        mov     12(%esp),%ecx
        mov     8(%esp),%edi
        mov     4(%esp),%esi

        /* Clear the sign flag, contents of EAX are irrelevant.
           This is to handle the zero length base case which will not run
           the string op at all, and leaves flags unchanged. */
        cmp     %eax,%eax

        repe;   cmpsb

        /* These registers are no longer needed. */
        mov     %eax,%esi
        mov     %edx,%edi

        setl    %ah
        setg    %al
        shl     $23,%eax
        ret
