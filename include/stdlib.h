/* Copyright 2026 Joey Qytyku
/* SPDX-License-Identifier: ISC */

#ifndef _STDLIB_H
#define _STDLIB_H

#include <_port.h>

/* size_t defined, so we CANNOT include stddef.h */
#if !defined(_SIZE_T_DEFINED)
   typedef unsigned long size_t;
#endif

#define EXIT_FAILURE 1
#define EXIT_SUCCESS 0

/* Hosted and ANSI C functions */
void* malloc(size_t);
void* calloc(size_t, size_t);
void  free(void*);
void* realloc(void*, size_t);

void abort(void);
int atexit(void (*)(void)); /* Is this even C99? */
void _Exit(int);

         long strtol (const char*, char**, int);
unsigned long strtoul(const char*, char**, int);

int abs(int);
long labs(long)

int atoi(const char*);
long atol(const char*);

typedef struct {
   int quot;
   int rem;
}div_t;

typedef struct {
   long quot;
   long rem;
}ldiv_t;

 div_t  div(int, int);
ldiv_t ldiv(long, long);

#if !defined(__STRICT_ANSI__)

typedef struct {
   long long quot;
   long long rem;
}lldiv_t;

long long llabs(long long);
int     atoll(const char*);
ldiv_t lldiv(long long, long long);

/* The basis of strto* integer parsing functions. It uses long long. */
unsigned long long _read_int(
   unsigned,
   const char* const,
   char**,
   int*,
   unsigned,
   unsigned);

long long strtoll(
   const char* __restrict__,
   char** __restrict__,
   int);

unsigned long long strtoull(
   const char*__restrict__,
   char** __restrict__,
   int);

#endif /* !defined(__STRICT_ANSI__) */

#endif /*_STDLIB_H*/
