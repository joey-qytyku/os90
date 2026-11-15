/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

        .section .text
        .globl stpcpy
        .align 4
stpcpy:
        mov     %esi,%ecx
        mov     %edi,%edx

        mov     4(%esp),%edi
        mov     8(%esp),%esi
0:      lodsb           /* Load byte from source */
        cmp     $0,%al  /* Is is NUL? */
        stosb           /* Copy it to destination buffer */
        jnz      exit   /* Continue if not yet NUL */
exit:
        lea     -1(%edi),%eax /* Return pointer to nul terminator */
        mov     %ecx,%esi
        mov     %edx,%edi
        ret
