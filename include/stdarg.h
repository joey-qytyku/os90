/* Copyright 2026 Joey Qytyku
   SPDX-License-Identifier: ISC */

#ifndef _STDARG_H
#define _STDARG_H

#ifndef __VA_LIST_DEFINED
    #define __VA_LIST_DEFINED
    typedef char *va_list;
#endif

/*
    va_start and va_copy are void expressions, so that they can be used in
    contexts like for loops or the comma operator. This is implied by the
    standard which defines it as returning void, even though it requires them
    to be macros.

    A void expression is an expr that has the incomplete type void,
    which can be an implicit case inserted by the language (for-loop control)
    or explicit cast to the void type. A function returning void can return
    anything casted to void.

    __builtin_next_arg MUST be used. It returns the argument directly after
    the first. It is the only well-defined way to do it in GCC.
*/
#define va_start(__ap, __first) \
    ((void)((__ap) = __extension__ __builtin_next_arg(__first)))

/*  va_copy is actually C99, but is supported otherwise unless strict compiance
    with C89/ANSI is requested. */
#ifndef __STRICT_ANSI__
#define va_copy(__dest, __src) ((void)((__dest) = (__src)))
#endif

/*  Compound statement/expr is a SUPER old GCC feature that existed since 1.27
    which was the first to support i386. __extension__ existed in the mid-90s
    when strict ANSI was added.

    This macro will get the value from the stack, increment the arg pointer
    by the size of its type, and return the value.
    */
#define va_arg(__ap, __t) \
    (__extension__(({__t __v = *(__t*)(__ap); (__ap) += sizeof(__t); __v; })))

#define va_end(__ap)

#endif /*_STDARG_H*/
