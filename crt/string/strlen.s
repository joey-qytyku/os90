/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

/*
  Explanation: we set ECX to 0xFFFFFFFF to increment "forever" (not really)
  until it finds the null terminator. scasb will decrement ECX unconditionally
  before it performs the loop check.
  The loop starts at -1 and becomes -2 if we find a null terminator immediately
  after in an empty string. To get the current return value we need (-x + 2).
*/
        .globl strlen
        .align  4
strlen:
        mov     %edi,%edx       /* Save EDI, EDX is clobbered by call */
        xor     %eax,%eax       /* Search for zero */
        mov     $0xFFFFFFFF,%ecx/* Count is maximum 32-bit integer */
        mov     4(%esp),%edi    /* String to get length of */
        repnz   scasb           /* Search for null terminator */
        lea     1(%ecx),%eax
        mov     %edx,%edi       /* Restore EDI */
        neg     %eax
        ret

/* No, just use NOT. */
