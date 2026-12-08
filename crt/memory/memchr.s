/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

memchr:
        mov     %edi,%edx
        movl    8(%esp),%edi
        movl    12(%esp),%eax
        movl    16(%esp),%ecx
        repne;  scasb
        lea	-1(%edi),%edi
        mov     %edx,%edi
        ret
