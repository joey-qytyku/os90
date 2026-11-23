/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

/* This module requires i386-compatible processor and uses inline asm. */

#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>

#include <string.h>

#include <assert.h>
#include <limits.h>
#include <errno.h>

#define ___ 255

#ifndef __i386__
#error "This module only works on i386"
#endif

static unsigned char LUT_[256] = {
   ___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,
   ___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,
   ___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,
   0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  ___,___,___,___,___,___,
   ___,10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24,
   25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, ___,___,___,___,___,
   ___,10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24,
   25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, ___,___,___,___,___,
   ___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,
   ___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,
   ___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,
   ___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,
   ___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,
   ___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,
   ___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,
   ___,___,___,___,___,___,___,___,___,___,___,___,___,___,___,___
};

#define LUT(x) (LUT_[(unsigned)x])

typedef unsigned long long ullong;

/*  In the C locale, the valid whitespace characters are:
   |------------------|------|-----------|------|
   | horizontal tab   | 9    | 0000_1001 | '\t' |
   | line feed        | a    | 0000_1010 | '\n' |
   | vertical tab     | b    | 0000_1011 | '\v' |
   | form feed        | c    | 0000_1100 | '\f' |
   | carriage return  | d    | 0000_1101 | '\r' |
   | space            | 0x20 | 0010_0000 | ' '  |
   |------------------|------|-----------|------| */

static unsigned ISSPACE(unsigned char c)
{
   return c == ' ' || (c >= 9 && c <= 0xD);
}

static char* dummy;

static void mul96(unsigned* v, unsigned mlt)
{
   unsigned long long t;
   unsigned carry = 0;
   unsigned int i;

   for (i = 0; i < 3; i++) {
      t = (unsigned long long)v[i] * mlt + carry;
      v[i] = (unsigned)t;
      carry = (unsigned)(t >> 32);
   }
}

static void add96(unsigned* v, unsigned a)
{
    __asm__ volatile (
        "addl %3,%0\n\t"
        "adcl $0,%1\n\t"
        "adcl $0,%2"
        :"+rm"(v[0]),
         "+rm"(v[1]),
         "+rm"(v[2])
        :"r"(a)
        :"cc"
    );
}

/* See $7.20.1:4. This table is used to implement that req. */
#define BIT64  (1U << 2U)
#define SIGNED (1U << 1U)
#define NEGATE (1U)
static const ullong OverflowCheckTable[8] = {
   /* 32-u-p */           4294967295ULL,
   /* 32-u-n */           4294967295ULL,
   /* 32-s-p */           2147483647ULL,
   /* 32-s-n */           2147483648ULL,
   /* 64-u-p */ 18446744073709551615ULL, /* Technically useless */
   /* 64-u-n */ 18446744073709551615ULL,
   /* 64-s-p */  9223372036854775807ULL,
   /* 64-s-n */  9223372036854775808ULL
};

/* No extensions are implemented since they would cause critical incompatibility
   between uses. The Linux manpage claims that strtol accepts the 0b prefix
   for binary but this is false under glibc. */
ullong _read_int(
   unsigned             IsSigned,
   const char* const    BeginStr,
   char**               ppEnd,
   int*                 pErrno,
   unsigned             Is64Bit,
   unsigned             Base)
{
   unsigned    NegateResult = 0;
   const char* MStr          = BeginStr; /* Matching string pointer */
   const char* StrDigits     = 0;        /* Pointer to first digits */
   unsigned    Acc[3] = {0, 0, 0};
   ullong      Bound;

   if (!ppEnd)
      ppEnd = &dummy;

   while (ISSPACE(*MStr))
      MStr++;

   if (*MStr == '-') {
      NegateResult = 1;
      MStr++;
   }
   else if (*MStr == '+') {
      MStr++;
   }

   Bound = OverflowCheckTable[(Is64Bit << 2) | (IsSigned << 1) | NegateResult];

   /* https://youtu.be/poz6W0znOfk?list=RDpoz6W0znOfk */
   if (Base == 0) {
      if (MStr[0] == '0') {
         if ((MStr[1] == 'x' || MStr[1] == 'X') && LUT(MStr[2]) < 16) {
            Base = 16;
            MStr += 2;
            StrDigits = MStr;
         }
         else { /* Assume octal because it starts with zero */
            Base = 8;
            StrDigits = MStr;
         }
      }
      else if (MStr[1] >= '1' && MStr[1] <= '9') {
         Base = 10;
         MStr++;
      }
      else {
         /* This is a "conversion cannot be done" condition. We store the start
            of the string in this case. errno is unaffected. */
         *ppEnd = BeginStr;
         return 0;
      }
   }
   else if (Base == 16) { /* Recognize 0x[a-fA-F0-9], and handle edge case */
      if (*MStr=='0' && (MStr[1]=='x' || MStr[1]=='X') && LUT(MStr[2]) < 16) {
         MStr += 2;
         StrDigits = MStr;
      }
   }

   /* Assert that the base has been determined */
   assert(Base > 0 && Base <= 36);

   /* If there is no valid digit immediately after any +/- or hex/octal prefix
      the form is unexpected. We return value 0 and set the end pointer
      to the start of the string. Before that though, we have to match each
      valid digit until the end of the subject subsequence. */

   if (LUT(*MStr) >= Base) {
      *ppEnd = BeginStr;
      return 0;
   }
   else {
      StrDigits = MStr;
   }

   /* Keep matching valid characters */
   while (LUT(*MStr) < Base) {
      MStr++;
   }
   /* By now, MStr is what will become the end pointer. LUT handles NUL too. */
   *ppEnd = MStr;

   /* Addition can cause an overflow even if multiplication passes.
      Consider the string 18446744073709551619. The last number being added
      causes the overflow, not the multiplication.  */
   while (StrDigits < MStr) {
      mul96(Acc, Base);
      if (Acc[2])
         goto handle_overflow;
      add96(Acc, LUT(*StrDigits++));
      if (Acc[2])
         goto handle_overflow;
   }

   if ((Acc[0] | ((ullong)Acc[1] << 32)) > Bound) {
   handle_overflow:
      *pErrno = ERANGE;
      return Bound;
   }
   else if (NegateResult) { /* Correct but we negate the result */
      return -(Acc[0] | ((ullong)Acc[1] << 32));
   }
   else {
      return Acc[0] | ((ullong)Acc[1] << 32);
   }
}

#ifdef __TESTING_LIBC

/* #define TESTING_NATIVE_LIBC */

#ifdef TESTING_NATIVE_LIBC
   #define STRTOL    strtol
   #define STRTOUL   strtoul
   #define STRTOLL   strtoll
   #define STRTOULL  strtoull
#else
   #define STRTOL    os90_strtol
   #define STRTOUL   os90_strtoul
   #define STRTOLL   os90_strtoll
   #define STRTOULL  os90_strtoull
#endif

static unsigned int g_test = 0;

static long os90_strtol(const char* s, char** e, int base)
{
   return
      (long)_read_int(
         1,       /* IsSigned */
         s,       /* BeginStr */
         e,       /* ppEnd */
         &errno,  /* pErrno */
         0,       /* Is64Bit */
         base     /* Base */
      );
}

static unsigned long os90_strtoul(const char* s, char** e, int base)
{
   return
      (unsigned long)_read_int(
         0,       /* IsSigned */
         s,       /* BeginStr */
         e,       /* ppEnd */
         &errno,  /* pErrno */
         0,       /* Is64Bit */
         base     /* Base */
      );
}

static long long os90_strtoll(const char* s, char** e, int base)
{
   return
      (long long)_read_int(
         1,       /* IsSigned */
         s,       /* BeginStr */
         e,       /* ppEnd */
         &errno,  /* pErrno */
         1,       /* Is64Bit */
         base     /* Base */
      );
}

static unsigned long long os90_strtoull(const char* s, char** e, int base)
{
   return
      _read_int(
         0,       /* IsSigned */
         s,       /* BeginStr */
         e,       /* ppEnd */
         &errno,  /* pErrno */
         1,       /* Is64Bit */
         base     /* Base */
      );
}

/* Expects variable named `r` */
#define PERFORM_CHECKS(fn_name, fmt) \
   char* e; \
   errno = 0; \
   fprintf(stderr, "Test %u [%s]\n==============\n", ++g_test, #fn_name);\
   r = fn_name(s, &e, base); \
   if (r != expect_ret) { \
      fprintf(stderr, "Expected return value (%"fmt"), got (%"fmt")\n",expect_ret,r);\
      exit(1);\
   }\
   if (errno != expect_errno) { \
      fprintf(stderr, "Expected errno %i, got %i\n", expect_errno, errno); \
      exit(1);\
   }\
   if (s + end_index != e) { \
      fprintf(stderr, "Expected end index %u, got %tu\n", end_index, e - s);\
      exit(1);\
   }

static void test_strtol(
   const char* s,
   int         base,
   long        expect_ret,
   int         expect_errno,
   unsigned    end_index)
{
   long r;
   PERFORM_CHECKS(STRTOL, "li");
}

static void test_strtoul(
   const char*    s,
   int            base,
   unsigned long  expect_ret,
   int            expect_errno,
   unsigned       end_index)
{
   unsigned long r;
   PERFORM_CHECKS(STRTOUL, "lu");
}

static void test_strtoll(
   const char*    s,
   int            base,
   long long      expect_ret,
   int            expect_errno,
   unsigned       end_index)
{
   long long r;
   PERFORM_CHECKS(STRTOLL, "lli");
}

static void test_strtoull(
   const char*    s,
   int            base,
   ullong         expect_ret,
   int            expect_errno,
   unsigned       end_index)
{
   unsigned long long r;
   PERFORM_CHECKS(STRTOULL, "llu");
}

int main(int argc, char** argv)
{
   /*          String            Base  expect_val  errno    end_index */
test_strtol(   "999",            10,   999,        0,       3        );
test_strtol(   "2147483647",     10,   LONG_MAX,   0,       10       );
test_strtoull(
         "deadbeefcafebabe",     16, 0xdeadbeefcafebabeULL,   0, 16);

/*********** Unsigned overflow tests ******************************************/
test_strtoull( "18446744073709551615", 10, ULLONG_MAX,   0,       20       );
test_strtoull( "19000000000000000000", 10, ULLONG_MAX,   ERANGE,  20       );
test_strtoull( "18446744073709551616", 10, ULLONG_MAX,   ERANGE,  20       );
test_strtoull( "18546744073709551616", 10, ULLONG_MAX,   ERANGE,  20       );
test_strtoll(  "9223372036854775807",  10, LLONG_MAX,    0,       19       );
test_strtoll(  "9223372036854775808",  10, LLONG_MAX,    ERANGE,  19       );
test_strtoll(  "-9223372036854775808", 10, LLONG_MIN,    0,       20       );
test_strtoll(  "-9223372036854775809", 10, LLONG_MIN,    ERANGE,  20       );
test_strtol(   "999999999999",         10, LONG_MAX,     ERANGE,  12       );
test_strtol(   "-999999999999",        10, LONG_MIN,     ERANGE,  13       );
test_strtol(   "2147483648",           10, LONG_MAX,     ERANGE,  10       );
test_strtol(   "-2147483648",          10, LONG_MIN,     0,       11       );
test_strtol(   "-4294967295",          10, LONG_MIN,     ERANGE,  11       );
test_strtol(   "-4294967295",          10, LONG_MIN,     ERANGE,  11       );
/******************************************************************************/

test_strtol(   "aa55",           16,   0xAA55,     0,       4        );
test_strtol(   "0xaa550x",       16,   0xAA550,    0,       7        );

   /* Subtle edge case. The pattern binds to zero and stops at x */
test_strtol(   "0x",             0,    0,          0,       1        );
test_strtol(   "0x",            16,    0,          0,       1        );
test_strtol(   "0X",             0,    0,          0,       1        );
test_strtol(   "0X",            16,    0,          0,       1        );
test_strtol(   "0XG",           16,    0,          0,       1        );
test_strtol(   "0XG",            0,    0,          0,       1        );

   /* Empty string returns zero and points to the start (null term) */
test_strtol(   "",               0,    0,          0,       0        );

   /* String with only spaces. Unexpected form with no digits so it
      returns index 0. */
test_strtol("\t\n\v\f\r ",       0,    0,          0,       0        );

   /* Unary minus on unsigned gives well defined wrap to 1 */
test_strtoul(  "-4294967295",    10,   1,          0,       11       );

test_strtoul(  "ffffFFFF",       16,   0xFFFFFFFF, 0,       8        );
test_strtoul(  "z",              36,   35,         0,       1        );
test_strtoul(  "Z",              36,   35,         0,       1        );
test_strtoul(  "0xfFfFfFfF",     16,   0xFFFFFFFF, 0,       10       );
test_strtoul(   "10101010",       2,   170,        0,       8        );
test_strtoul(  "-4294967295",    10,   1,          0,       11       );
test_strtoul(  "+1",             10,   1,          0,       2        );
}

#endif
