/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

        .section .text
        .globl  memset
memset:
        push    %edi

        /* EDI = base address */
        movl    8(%esp),%edi

        /* Load the fill byte into EAX and broadcast it */
        movl    12(%esp),%eax   /* ---X */
        mov     %al,%ah         /* --XX */
        shl     $8,%eax         /* -XX0 */
        mov     %al,%ah         /* -XXX */
        shl     $8,%eax         /* XXX0 */
        mov     %al,%ah         /* XXXX */

        /* ECX = Total bytes to fill */
        movl    16(%esp),%ecx

        xor     %edx,%edx /* Don't remove */

        /* FLAG: Is this actually correct? Right idea, but..
          No, it even overwrites ECX incorrectly, but even if reverse, it
          is wrong.
        */

        /* This may seem unnecessary, but it automatically handles
           small blocks correctly, and repetition is unavoidable regardless. */
0:      test    $3,%edi         /* DL = is EDI aligned? */
        setz    %dl
        or      %edx,%ecx       /* EDI aligned OR ECX is zero */
        jz      align_done      /* If res = 0 then done */

        /* Otherwise, fill byte, dec counter, inc addr */
        movb    %al,(%edi)
        dec     %ecx
        inc     %edi
        jmp     0b

align_done:
        /* EDX = Count % 4 */
        movl    %ecx,%edx
        shrl    $2,%edx
        rep     movsl
        movl    %edx,%ecx
        rep     movsb

        pop     %edi
        ret
