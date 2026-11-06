

#ifndef _STDLIB_H
#define _STDLIB_H

#include <_port.h>

_BEGIN_DECLS

/* size_t defined, so we CANNOT include stddef.h */
#if !defined(_SIZE_T_DEFINED)
    typedef unsigned long size_t;
#endif

#define EXIT_FAILURE 1
#define EXIT_SUCCESS 0

/* Hosted and ANSI C functions */
#if defined(__STDC_HOSTED__)
void* malloc(size_t);
void* calloc(size_t, size_t);
void  free(void*);
void* realloc(void*, size_t);

void abort(void);
int atexit(void (*)(void));
void _Exit(int);

long strtol(const char *__restrict__, char **__restrict__, int);

unsigned long strtoul(const char*__restrict__, char** __restrict__, int);

#define abs(__j) __extension__( __builtin_abs(__j)  )
#define labs(__j)  __extension__( __builtin_labs(__j) )

int atoi(const char*);
long atol(const char*);

typedef struct {
    int  quot, rem;
}div_t;

typedef struct {
    long quot, rem;
}ldiv_t;

 div_t  div(int, int);
ldiv_t ldiv(long, long);

/*  C99 definitions that are not illegal in gnu89, but are in strict ANSI
    Super old versions don't define strict ANSI, however in such a case
    there is no reason to try to hide definitions anyway.
    These are safe for freestanding. */
#ifndef __STRICT_ANSI__

typedef struct { long long quot, rem; }lldiv_t;
#define llabs(__j) __extension__(__builtin_llabs(__j))
int     atoll(const char*);
ldiv_t lldiv(long long, long long);

/* The basis of strto* integer parsing functions */
unsigned long long
_parse_integer(
    const char* __restrict__,
    char** __restrict__,
    int*,
    unsigned long long,
    unsigned
);

#endif /* __STRICT_ANSI__ */

#if !defined(__STRICT_ANSI__) && defined(__STDC_HOSTED__)
long long strtoll(
    const char*__restrict__ __source_str,
    char **    __restrict__ __end_ptr,
    int                     __radix
);

unsigned long long strtoull(
    const char*__restrict__ __source_str,
    char**     __restrict__ __end_ptr,
    int                     __radix
);

#endif /* !__STRICT_ANSI__ && __STDC_HOSTED__ */

#endif /*_STDLIB_H*/
