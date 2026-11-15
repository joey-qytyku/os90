/* Copyright 2025-2026 Joey Qytyku
   SPDX-License-Identifier: ISC */

#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <assert.h>

/* The #define unsigned trick does not work and is also UB in the C standard.
   We just assume size_t equals long, which it has been essentially forever
   because C89 had no long long and so ssize_t could have never been defined
   to it. And on x86, ARM, and most other platforms on UNIX-like C compilers,
   it is almost always long. Even if not, the risk of UB does not mean
   this fails in practice. */
typedef long SSIZE_T;

/* FLAG: why not just assume unsigned long. Nearly every ABI does it. */
/* __PTRDIFF_TYPE__ is a macro so I can merge it with unsigned */
typedef unsigned long UPTRDIFF_T;

/*  __builtin_unreachable was introduced in GCC 4.5.4. If not available, we use
   an infinite loop with no side effects, which is UB if it were ever reached,
   but the compiler is allowed to assume UB is unreachable. */
#define ASSUME(cond) do { if (!(cond)) while(1); } while (0)

#if !defined(OSNULL)
   #define OSNULL ((void*)0xFFFFFFFFU)
#endif

#if !defined(SIZE_MAX)
   #define SIZE_MAX ((__SIZE_TYPE__)(-1UL))
#endif

/* Not available on some versions! */
#if __GNUC__ >= 2 && __GNUC_MINOR__ >= 95
   #define _r __restrict__
#else
   #define _r
#endif

/* The first three are NOT plus or space, this is a very deliberate decision. */
#define F_ZPAD      1U
#define F_CAPITAL   2U
#define F_ALT       4U

/*  Plus and space are incompatible flags. They are sanitized to never co-occur.
   This means these two flags are a usable shift count for a 32-bit integer
   containing packed prefix characters. */
#define F_PLUS  8U
#define F_SPACE 16U

/*  Justify to the right
   Example: printf("%-10s", "HELLO"); => "HELLO     " */
#define F_MINUS 32U

#define CAP_AND_ALT_SHIFT 1

typedef union {
   void* p;
   const void* const_p;

   unsigned long long ull;

   double d;
   long double ld;
}Value;

typedef enum { HH, H, NONE, L, LL, CAPITAL_L, Z, J, T }Length_mod;

/*  Case is irrelevant.*/
/* HND_D does not exist because it is the same as %i */
typedef enum {
/*  The first group prints an empty string if the value and precision
   are zero. */
   HND_U,
   HND_X,
   HND_S,
   #define HND_NOTHING_WHEN_PADD0_AND_VAL0(x) (x <= HND_S)

   /* %i prints prefixes when `value = precision = 0`
      It is the only format to do this. */
   HND_I,

   /*  # prints zero even if precision and value are zero.
      This is a bit like %i but the prefix is always the same. */
   HND_O,

   HND_A,
   HND_C,

   HND_E,
   HND_F,
   HND_G,
   HND_N,
   /* HND_P does not exist because it is just hex. */
   HND_PERCENT
}Decoded_fmtspec;

typedef struct {
   const char* base;
   size_t len;
   unsigned char* ptab;
}Cnv_info;

typedef struct Format_record {
   Value       val;
   unsigned    padding;
   unsigned    precision;
   /*  For float conversions, this is the number of whole digits.
      For %s it is the length of the string based on strlen, because %s
      truncates to `min(precision, strlen(str))`.
      This is NOT the size of the data type. */
   unsigned    length;
   unsigned    flags;

   Length_mod  length_mod:16;
   Decoded_fmtspec fmtspec:16;

   /* Address to the character directly after the format */
   const char* continue_point;
}Format_record;

#if !defined(NDEBUG) && defined(__TESTING_LIBC)
static void deb(const char* _r format, ...)
{
   va_list v;
   va_start(v, format);

   vfprintf(stderr, format, v);

   va_end(v);
}
#else
static void deb(const char* _r format, ...) {}
#endif

static __inline__ size_t _sizemax(size_t a, size_t b) { return a > b ? a : b; }
static __inline__ size_t _sizemin(size_t a, size_t b) { return a > b ? b : a; }

typedef struct {
   unsigned long long significand;
   unsigned exponent;
   unsigned sign;
}ExpandedFloat;

static ExpandedFloat ExpandDouble(double _d)
{
   ExpandedFloat e;
   unsigned long long d;

   memcpy(&d, &_d, sizeof(double));

   e.sign        = d >> 63;
   e.exponent    = (d >> 52) & 0x7FF;
   e.significand = d & 0xFFFFFFFFFFFFFULL;
}

/* FLAG: Remember, some old GCC versions don't have accurate floats. */
static size_t CountWholeDigitsDbl(double d)
{
   unsigned long long x;
   memcpy(&x, &d, sizeof(unsigned long long));
   return (((x >> 52) & 0x7FF)-1023) / 3.321928094887362181708567732130177319049835205078125e0 + 1;
}

static char*
dup_(
   char* dest,
   char ch,
   size_t count)
{
   assert(dest && "Buffer must not be null");
   /* Buffer of size 1, printing one character, this would pass. */
   assert(!(ch == '\0' && count > 0) && "Must never print a nul character");

   memset(dest, ch, count);

   return dest + count;
}

static char* cmt(char* _r d, const char* _r s, size_t n)
{
   assert(d && s);
   return memcpy(d, s, n) + n;
}

/*  atoi but it outputs the location, faster than strtol
   and is unsigned. */
static unsigned
enhanced_atoi(
   const char* s,
   const char** out)
{
   unsigned final = 0;

   assert(out);
   assert(s);

   if (!s)
      return 0;

   while (*s >= '0' && *s <= '9') {
      final = final * 10 + (*(s++) - '0');
   }
   *out = s;
   return final;
}

static char*
Itoa(
   const unsigned long long x,
   char* b)
{
   if (x <= UINT_MAX)
   {
      unsigned x2 = x;

      do
      {
         unsigned char two = x2 % 100;
         b[ 0] = (unsigned)'0' + two % 10;
         b[-1] = (unsigned)'0' + two / 10;
         b -= 2;

         x2 /= 100;
      }
      while (x2 != 0);

      if (b[1] == '0')
         return b + 2;
      else
         return b + 1;
   }
   else
   {
      unsigned long long x2 = x;

      do
      {
         unsigned char two = x2 % 100;
         b[ 0] = (unsigned)'0' + two % 10;
         b[-1] = (unsigned)'0' + two / 10;
         b -= 2;

         x2 /= 100;
      }
      while (x2 != 0);

      if (b[1] == '0')
         return b + 2;
      else
         return b + 1;
   }
}


/*  Integer conversion with natural comma separation.
   Buffer must be at least 26 bytes for "18,446,744,073,709,551,615" */
static char*
Itoa64_commasep(
   unsigned long long x,
   char* b)
{
   /*  We start at 1 because mod 3 is expensive, but this will cause mod 4 to
      be 1 every 3 iterations. And we don't accidentally print comma on the
      first digit! Think about it like this, if a clock start at 1, how long
      does it take to reach 12. */

   unsigned i = 1;

   /* FLAG: Not sufficiently tested! And also currently unused. */
   assert(0);

   do
   {
      *(b--) = x % 10ULL + 0x30;
      x /= 10;
      i++;

      if ((i & 3) == 0)
      {
         *(b--) = ',';
         i++;
      }
   }
   while (x != 0);

   /* If a comma was written last, ensure it is ignored. */
   if (*b == ',')
      b++;

   return b;
}

static const char lut_hex[] = "0123456789abcdef0123456789ABCDEF";

/*  b:  points to the last character in a buffer */
static char*
Itoxo(
   unsigned long long  x,
   unsigned            capital,
   char*               b,
   unsigned            shift_count )
{
   assert(b);
   assert(shift_count == 3 || shift_count == 4);

   do
   {
      *b = lut_hex[capital * 16 + (x & ((1<<shift_count) - 1))];
      x >>= shift_count;
      b--;
   }
   while (x != 0);

   return b + 1;
}

static unsigned abs32(int x) { return x < 0 ? -x : x; }

/*
   The bias is either 16383 for long double or it is 1023 for double.
   This is also a mask used to perform absolute value after adjusting.
*/
static
char* Ftox(
   char*               b,          /* Buffer */
   unsigned            _exponent,  /* Exponent field (no sign) */
   unsigned long long  mantissa,
   unsigned            precision,  /* Number of chars after point, default=0 */
   unsigned            BIAS,
   unsigned            always_add_point,
   unsigned            capital
){
   unsigned long long  mant;
   unsigned            nze;
   unsigned            mantissa_sigfigs;
   int                 adj_exp = _exponent - BIAS;

   unsigned padding_zeroes = 0;

   /*  In the case where the number is subnormal, it has a fraction that is
      not normalized, which means we have to normalize it and output an
      exponent that is outside of the range of the exponent field.

      But wait. I have to insert the implicit zero for double while x87
      format has the explicit bit. That affects the parameters.

      Also, the idea of using long double for everything doesn't work because
      %a converts both differently. */

   /* FLAG: This is probably wrong. We don't shift by one, but by 4. */
   if (_exponent == 0)
   {
      while ((mant >> 63) == 0)
      {
         mant <<= 1;
         _exponent++;
      }
   }

   /*	Generate the exponent in decimal form. Insert zero in case Itoa
      outputs nothing. */
   *b = '0';
   b = Itoa(adj_exp & BIAS, b) - 1;

   *(b--) = adj_exp < 0 ? '-' : '+';
   *(b--) = 0x70U - (capital << 5);

   for (mant = mantissa, nze = 0, mantissa_sigfigs = 0; mant != 0; mant >>= 4)
   {
      if (mant & 0xF) { nze = 1; }
      if (nze)        { mantissa_sigfigs++; }
   }

   if (mantissa_sigfigs < precision)
      padding_zeroes = abs32((int)mantissa_sigfigs - (int)precision);

   b = memset(b - padding_zeroes, '0', padding_zeroes);

   for (mant = mantissa, nze = 0; mant != 0;)
   {
      const unsigned nibble = mant & 0xF;

      if (nibble != 0)
         nze = 1;

      if (nze)
         *(b--) = lut_hex[nibble + 16 * capital];

      mant >>= 4;
   }

   if (nze | always_add_point)
   {
      /* One of the generated nibbles needs to be followed by a point. */
      b[0] = b[1];
      b[1] = '.';
      b--;
   }

   return b + 1;
}

/*  These are relevant to the string formatter.
   A table of every possible prefix for any conversion is kept
   where each data item is stored sequentially in 4-byte quantities and they
   are nul terminated.

   The conversion flags are used as an index into a lookup table that has an
   8-bit index into the prefix directory. This makes it more space efficient
   than using pointers.

   The lookup table provided by format handlers is a 2D array */

enum {
   PFX_NONE,
   PFX_SPACE,
   PFX_PLUS,
   PFX_MINUS,
   PFX_0x,
   PFX_0X,
   PFX_SPACE_0x,
   PFX_SPACE_0X,
   PFX_MINUS_0x,
   PFX_MINUS_0X,
   PFX_0
};

/* These are Pascal-style strings with a byte for the length. */
static const char prefix_dir[][4] = {
   {'\0'},
   {'\1',' '},
   {'\1','+'},
   {'\1','-'},
   {'\2','0','x'},
   {'\2','0','X'},
   {'\3',' ','0','x'},
   {'\3',' ','0','X'},
   {'\3','-','0','x'},
   {'\3','-','0','X'},
   {'\1','0'}
};

/*  Example for %a and lower case: PFX_MAP(FPX_0x, PFX_PLUS_0x, PFX_SPACE_0x)
   The shift count is written as `F_PLUS | F_SPACE` which is used to extract
   index to the prefix directory. */
#define PFX_MAP(_none, _space, _plus)\
( ((unsigned)(_plus)<<16) | ((unsigned)(_space)<<8) | (unsigned)(_none) )

/*  The ultimate string formatter. Handles prefixes, padding, and justify.
   This concatenates leading/trailing padding, the generated format output,
   and minimum integer characters for the format types that use it. */
static size_t format_string(
   register char* _r   ob,
   unsigned            flags,
   size_t              padding_req,
   size_t              precision,
   const char* _r      data,
   size_t              chars_gen, /* Count of `data` */
   unsigned            pfx_map
)
{
   const char* const buffer_position_on_entry = ob;
   const char*
      pfx = &prefix_dir[0xFF&(pfx_map>>(flags&(F_PLUS | F_SPACE)))][1];

   const size_t pfxlen = (size_t)pfx[-1];

   size_t nz; /* Number of zeroes to print ahead of the data */

   assert(ob && "ob is null");

   deb("Using prefix '%.*s'\n", pfxlen, pfx);
   deb("Precision: %zu; chars_gen: %zu\n", precision, chars_gen);

   switch (flags & (F_MINUS | F_ZPAD))
   {
   case 0:
      {
         nz = precision - chars_gen;

         if (nz > UINT_MAX / 2)
            nz = 0;

         if (chars_gen + nz + pfxlen < padding_req)
         {
            ob = dup_(ob, ' ', padding_req - chars_gen - nz - pfxlen);
            ob = cmt(ob, pfx, pfxlen);
            ob = dup_(ob, '0', nz);
            ob = cmt(ob, data, chars_gen);
         }
         else
         {
            ob = cmt(ob, pfx, pfxlen);
            ob = dup_(ob, '0', nz);
            ob = cmt(ob, data, chars_gen);
         }
      }
      break;

   case F_ZPAD:
      {
         nz = padding_req - chars_gen - pfxlen;

         if (nz > UINT_MAX / 2)
            nz = 0;

         ob = cmt(ob, pfx, pfxlen);
         ob = dup_(ob, '0', nz);
         ob = cmt(ob, data, chars_gen);
      }
      break;

   case F_MINUS:
      {
         nz = precision - chars_gen;

         if (nz > UINT_MAX / 2)
            nz = 0;

         ob = cmt(ob, pfx, pfxlen);
         ob = dup_(ob, '0', nz);
         ob = cmt(ob, data, chars_gen);

         if (chars_gen + pfxlen + nz < padding_req)
            ob = dup_(ob, ' ', padding_req - chars_gen - pfxlen - nz);
      }
      break;

   default:
      assert(0);
   }

   return ob - buffer_position_on_entry;
}

/*  This function sanitizes the output flags such that:
   - Unsigned conversions have no flags which make no sense (+/space)
   - One space or one plus, but not both, with plus overriding
   - Zero pad is overriden by minus

   This is in accordance with the standard, but allows the handlers to assume
   things for space optimization and simpler code. */
static size_t
decode(
   const char*     f,
   Format_record*  fr,
   va_list*        va)
{
   /*  The grammar of a format string is as follows:
      [flags][padding][.precision][length](conversion)

      Flags can appear in any order. So %0-10x and %-010x are equivalent.
      Length modifiers must come before the conversion type, however. */

   size_t      buff_extend = 0;
   Length_mod  size        = NONE;

   /*  The fact of precision being manually specified (and the field therefore
      having meaning and not requesting the default */
   unsigned precision_specified = 0;

   memset(fr, 0, sizeof(*fr));

   /* This never goes out of bounds */
   assert(f[-1] == '%');

   /* It should not be followed by null */
   assert(*f != 0);

   while (1)
   {
      switch (*f)
      {
         /*  Plus/space and minus/zero are contradictory.
            The formers override the latters.
            Doing this is also safetly critical because everything else
            is built on the assumption that incompatible flags are
            eliminated at decode.

            Passing multiple of the same flag does not appear to be defined
            by the standard, so handlers will always assume they are the
            first and only. */

      case ' ':
         /* + overrides space, regardless of order. */
         if (!(fr->flags & F_PLUS))
            fr->flags |= F_SPACE;
         f++;
         break;

      case '+':
         fr->flags = ~F_SPACE & (fr->flags | F_PLUS);
         f++;
         break;

      case '0':
            /* Zero is ignored if minus is specified */
            if (!(fr->flags & F_MINUS))
               fr->flags |= F_ZPAD;
            f++;
         break;

      case '-':
         /* This disables zero pad */
         fr->flags = (~F_ZPAD & (fr->flags)) | F_MINUS;
         assert(fr->flags & F_MINUS);
         f++;
         break;

      case '#':
         fr->flags |= F_ALT;
         f++;
         break;

      case '*': /* Arbitrary padding. see case '.' for ".*" handling */
      {
         int p = va_arg(*va, int);

         if (p < 0)
         {
            fr->flags |= F_MINUS,
            fr->padding = (unsigned)(-p);
         }
         else
            fr->padding = (unsigned)p;

         f++;
      }
      break;

      case '.':
         fr->flags &= ~F_ZPAD;
         f++;

         if (*f >= '0' && *f <= '9')
         {
            fr->precision = enhanced_atoi(f, &f);
         }
         else if (*f == '*')
         {
            const int p = va_arg(*va, int);

            f++;

            if (p < 0)
            {
               fr->precision = 0;
               fr->flags |= F_MINUS;
            }
            else
               fr->precision = (unsigned)p;
         }
         else {
            fr->precision = 0;
         }
         precision_specified = 1;
         break;

      case 'L': { size = CAPITAL_L; f++; } break;

      case 'l': size = f[1] == 'l' ? (f+=2, LL) : (f++, L); break;
      case 'h': size = f[1] == 'h' ? (f+=2, HH) : (f++, H); break;
      case 't': { size = T; f++; } break; /* ptrdiff_t */
      case 'j': { size = J; f++; } break; /* [u]intmax_t */
      case 'z': { size = Z; f++; } break; /* [s]size_t */

      case 'n':
         fr->fmtspec = HND_N;
         fr->length  = size;
         fr->val.p   = va_arg(*va, void*);
         goto Finish_without_processing;

      /*  FORMAT SPECIFIERS DO NOT INCREMENT `f` because there is no need
         to do so. Less code to do it at the end. */

      case '%':
         fr->fmtspec = HND_PERCENT;
         buff_extend++;
         goto Finish_without_processing;

      case 'd':
      case 'i':
         fr->fmtspec = HND_I;
         buff_extend = fr->padding | fr->precision | 19;

         goto Finish_getting_signed;

      case 'u':
         fr->fmtspec = HND_U;
         buff_extend = fr->padding | fr->precision | 19;
         goto Finish_getting_unsigned;

      case 'p':
         /*  Pointer is printed as a hexadecimal number. The standard
            imposes no requirements on the representation. */
         fr->val.ull     = (unsigned long long)va_arg(*va, void*);
         fr->flags      |= F_ALT;
         fr->fmtspec     = HND_X;
         buff_extend     = fr->padding | fr->precision | (16 + 2);

         goto Finish_without_processing;

      case 'X': fr->flags |= F_CAPITAL;
      case 'x':
         fr->fmtspec = HND_X;
         buff_extend = fr->padding | fr->precision | (16 + 2);

         goto Finish_getting_unsigned;

      case 's':
         {
            const char*  str = va_arg(*va, const char*);
            size_t true_len = strlen(str);

            if (precision_specified && true_len >= fr->precision)
               true_len = fr->precision;

            fr->fmtspec     = HND_S;
            fr->length      = true_len;
            fr->val.const_p = str;
            fr->precision   = 0;
            buff_extend     = true_len | fr->padding;

            goto Finish_without_processing;
         }

      case 'c':
         buff_extend = fr->padding | 1;
         fr->fmtspec = HND_C;
         fr->val.ull = (unsigned)va_arg(*va, int);

         goto Finish_without_processing;

      case 'o':
         fr->fmtspec = HND_O;
         buff_extend = fr->padding | fr->precision | 22;
         goto Finish_getting_unsigned;

      case 'F':
         fr->flags |= F_CAPITAL;

      case 'f':
         fr->fmtspec = HND_F;
         /* Determine a proper size heuristic! */
         assert(0);
         goto Finish_getting_float;

      case 'G':
         fr->flags |= F_CAPITAL;
      case 'g':
         fr->fmtspec = HND_F;
         goto Finish_getting_float;

      case 'A': fr->flags |= F_CAPITAL;
      case 'a':
         buff_extend = 28 | fr->padding | fr->precision;

      case 'E': fr->flags |= F_CAPITAL;
      case 'e':
         buff_extend = 14 | fr->padding | fr->precision;
         break;

      case '1': case '2': case '3':
      case '4': case '5': case '6':
      case '7': case '8': case '9':
         fr->padding = enhanced_atoi(f, &f);
         break;

      default:
         assert(0); /* Unrecognized character */
      }
   }
   /* After the while loop. Should never be reached. */
   assert(0);

   /* Jump here if non-integer or already obtained. */
Finish_without_processing:
      fr->continue_point = f + 1;
      fr->length_mod = size;
      return buff_extend;

Finish_getting_signed:

   if (!precision_specified)
      fr->precision = 1;
   else
      fr->flags &= ~F_ZPAD;

   /*  Signed arguments are first casted to their narrow type if necessary
      then casted to an signed long long, then to an unsigned long long
      All integer conversions are 64-bit, and based on unsigned values
      to avoid type-pruning with memcpy. */

   switch (size)
   {
   case HH:    fr->val.ull=(signed char)va_arg(*va, int);      break;
   case H:     fr->val.ull=(short)      va_arg(*va, int);      break;
   case NONE:  fr->val.ull=(long long)  va_arg(*va, int);      break;
   case L:     fr->val.ull=(long long)  va_arg(*va, long);     break;
   case Z:     fr->val.ull=(long long)  va_arg(*va, SSIZE_T);  break;
   case T:     fr->val.ull=(long long)  va_arg(*va, ptrdiff_t);break;
   case J:
   case LL:    fr->val.ull=             va_arg(*va, long long);break;
   default:    assert(0);
   }

   assert(buff_extend > 0);
   fr->length_mod = size;
   fr->continue_point = f + 1;

   return buff_extend;

Finish_getting_unsigned:
   /*  Generator functions always generate no characters when the value is
      zero. The C standard seems to be designed around this and mandates a
      precision of 1 for integer conversions. However, if a precision was
      specified, we do not want to use the default.

      Also, if precision is used in any interger conversion, it overrides
      the zero pad modifier. */
   if (!precision_specified)
      fr->precision = 1;
   else
      fr->flags &= ~F_ZPAD;

   /*  Additionally, space and plus make no sense with unsigned conversions
      so sanitize outputs by removing them. Handlers expect this for a space
      optimization. */
   fr->flags &= ~(F_PLUS | F_SPACE);

   switch (size)
   {
   case HH:  fr->val.ull = va_arg(*va, unsigned) & 0x00FF;  break;
   case H:   fr->val.ull = va_arg(*va, unsigned) & 0xFFFF;  break;
   case NONE:fr->val.ull = va_arg(*va, unsigned);           break;
   case L:   fr->val.ull = va_arg(*va, unsigned long);      break;
   case J:
   case LL:  fr->val.ull = va_arg(*va, unsigned long long); break;
   case Z:   fr->val.ull = va_arg(*va, size_t);             break;
   case T:   fr->val.ull = va_arg(*va, UPTRDIFF_T);         break;
   default: assert(0);
   }

   assert(buff_extend > 0);
   fr->length_mod = size;
   fr->continue_point = f + 1;

   return buff_extend;

Finish_getting_float:
   if (size == CAPITAL_L)
   {
      fr->val.ld = va_arg(*va, long double);
   }
   else
   {
      fr->val.d = va_arg(*va, double);
      return CountWholeDigitsDbl(fr->val.d) | fr->padding | fr->precision | 1;
   }
}

/*  Generates the characters of the format into the buffer, excluding additional
   formatting options.

   Also %s and %% are not special cases. This function does not care what `b`
   points to, only that the array is large enough for the full format output.
   Yeah but they early return. `b` is supposed to be a buffer big enough
   and not provided here, but why not do that in the case of regular fmts?
   Then pass a pointer to the final buffer as something else. */

static size_t
execute(
   Format_record*  fr,
   char *_r        final,
   const size_t*   n_printed   )
{
   enum {SIZEOF_B = 32}; /* the subsequent array is a static array */

   char        b[SIZEOF_B];
   const char* first_char = NULL;
   size_t      chars_gen = 0;
   unsigned    pfx_map = 0;

   char* const b_end = b + SIZEOF_B - 1;

   assert(fr);

/*  Only padding makes any sense in this case, and having one
   makes all other specifiers irrelevant. */
   if (HND_NOTHING_WHEN_PADD0_AND_VAL0(fr->fmtspec) && fr->val.ull == 0)
   {
      first_char = b + SIZEOF_B;
      goto end;
   }

   switch (fr->fmtspec)
   {
   case HND_PERCENT:
      *final = '%';
      return 1;

   case HND_C:
      {
         const unsigned char c = (unsigned char)fr->val.ull;

         if (fr->padding <= 1)
         {
            *final = c;
            return 1;
         }
         else
         {
            memset(final, ' ', fr->padding);

            if (fr->flags & F_MINUS)
               *final = c;
            else
               final[fr->padding - 1] = c;

            return fr->padding;
         }
      }

   case HND_S:
      {
         const char*  str = (const char*)fr->val.const_p;
         const size_t len = fr->length; /* True length after precision. */

         deb("HND_S: len = %zu\n", len);

         /* We will write to the output buffer directly */

         if (len >= fr->padding)
         {
            deb("Here?\n");
            memcpy(final, str, len);
            return len;
         }
         else
         {
            memset(final, ' ', fr->padding);

            if (fr->flags & F_MINUS)
               memcpy(final, str, len);
            else
            {
               memcpy(final + fr->padding - len, str, len);
            }
            return fr->padding;
         }
      }

   case HND_U:
      first_char = Itoa(fr->val.ull, b_end);
      break;

   case HND_I:
      {
         static const unsigned
            pm_positive = PFX_MAP(PFX_NONE, PFX_PLUS,  PFX_SPACE),
            pm_negative = PFX_MAP(PFX_MINUS,PFX_MINUS, PFX_MINUS);
         const unsigned N =
            fr->val.ull >> 63;

         pfx_map = N ? pm_negative : pm_positive;

         /* value = precision = 0 is valid in %i, but it uses prefixes. */
         if (fr->val.ull == 0 && fr->precision == 0)
            first_char = b_end + 1;
         else
            first_char  = N ? Itoa(-fr->val.ull, b_end) :
                          Itoa( fr->val.ull, b_end);
      }
      break;

   case HND_X:
      {
         static const unsigned pfxmaps[4] = {
            PFX_MAP( PFX_NONE,  PFX_NONE,   PFX_NONE ), /* 00 */
            PFX_MAP( PFX_NONE,  PFX_NONE,   PFX_NONE ), /* 01 */
            PFX_MAP( PFX_0x,    PFX_0x,     PFX_0x   ), /* 10 */
            PFX_MAP( PFX_0X,    PFX_0X,     PFX_0X   )  /* 11 */
         };
         const unsigned cap = !!(fr->flags & F_CAPITAL);

         pfx_map = pfxmaps[(fr->flags >> CAP_AND_ALT_SHIFT) & 3];

         first_char = Itoxo(fr->val.ull, cap, b_end, 4);
      }
      break;

   case HND_O:
      {
         pfx_map = PFX_MAP(PFX_NONE, PFX_NONE, PFX_NONE);
      /*  If # is specified, a zero is printed even if precision
         is zero. This rule does not apply to %x or anything else!*/
         if (fr->flags & F_ALT) /* # */
         {
            if (fr->val.ull > 0)
               pfx_map = PFX_MAP( PFX_0, PFX_0, PFX_0 );
         }
         else
         {

            if (fr->precision == 0 && fr->val.ull == 0)
            {
               first_char = b_end + 1;
               goto end;
            }
         }
         first_char = Itoxo(fr->val.ull, 0, b_end, 3);
      }
      break;

   case HND_A:
      #ifdef __LIBC_USEFLOAT
      {
         ExpandedFloat e;
         unsigned bias;

         /* Before expanding the number, handle the cases of INF and NaN */
         /*! TODO */

         if (fr->length_mod == CAPITAL_L && sizeof(long double) == 10)
         {
            e = ExpandLDouble(fr->value.ld);
            bias = 16383;
         }
         else
         {
            e = ExpandDouble(fr->value.d);
            bias = 2047;

            /*  If the value is not denormal, skip normalizing and insert
               implicit 1 bit */
            if (e.exponent != 0)
            {
               e.significand = e.significand >> 4 | 0x1000000000000ULL;
               goto SkipNorm;
            }
         }

         /* Normalize the number and adjust exponent gradually */
         while ((mant >> 63) == 0)
         {
            mant <<= 1;
            e.exponent++;
         }

         SkipNorm:

         first_char = Ftox(
               after_b - 1,
               e.exponent,
               e.significand,
               fr->precision,
               bias,
               !!(fr->flags & F_ALT),
               !!(fr->flags & F_CAPITAL)
            );
      }
      break;
      #endif /* __LIBC_USEFLOAT */

   case HND_N:
      {
         const size_t gcp = *n_printed;
         void* p = fr->val.p;

         switch (fr->length)
         {
         case HH:  *(char*)      p =  (char)    gcp; break;
         case H:   *(short*)     p =  (short)   gcp; break;
         case NONE:*(int*)       p =  (int)     gcp; break;
         case L:   *(long*)      p =            gcp; break;
         case Z:   *(SSIZE_T*)   p = (SSIZE_T)  gcp; break;
         case T:   *(ptrdiff_t*) p = (SSIZE_T)  gcp; break;
         case J:
         case LL:  *(long long*) p =(long long)gcp; break;
         }
         return 0;
      }

   default:
      assert(0);
   }

   assert(first_char);

   chars_gen = (b + SIZEOF_B) - first_char;

end:
   return format_string(
      final,
      fr->flags,
      fr->padding,
      fr->precision,
      first_char,
      chars_gen,
      pfx_map
   );
}

/*
   OS/90 specific function. Creates a temporary buffer and copies to the
   destination.

   `outp` may truncate to implement snprintf. It is only called when the temp
   buffer is finalized, with the REAL conversion size. Called ONCE.
*/
size_t __bprintf(
   void (*outp)(char*, const char*, size_t),
   char* _r                dest,
   size_t                  limit,
   const char* _r const    format,
   va_list                 _valist
)
{
   size_t          n_printed = 0;

   const size_t    len_of_fmtstr = strlen(format);
   size_t          buffer_approx_size = len_of_fmtstr;

   Format_record   formats[len_of_fmtstr / 2 + 2];
   Format_record*  current_fr = formats;

   const char* p;

   /* Never allows length of duplicate string to be zero. */
   if (len_of_fmtstr == 0)
   {
      deb("Empty string\n");
      return 0;
   }

   for (p = format; *p != 0;)
   {
      if (*p == '%')
      {
         buffer_approx_size += decode(p + 1, current_fr, &_valist);
         p = current_fr->continue_point;
         current_fr++;
      }
      else p++;
   }

   {
      /* Create a buffer large enough for generated output. */
      char tmpbuf[buffer_approx_size];

      /* Go back to the FR we started with. */
      current_fr = &formats[0];

      for (p = format; *p != 0;)
      {
         if (*p == '%')
         {
            n_printed += execute(   current_fr,
                              tmpbuf + n_printed,
                              &n_printed          );

            p = current_fr->continue_point;
            current_fr++;
         }
         else
         {
            tmpbuf[n_printed] = *p;
            n_printed++;
            p++;
         }
      }
      outp(dest, tmpbuf, _sizemin(n_printed, limit));
   }

   return n_printed;
}

#ifdef __TESTING_LIBC

static void outp_for_sprintf(char* dst, const char* src, size_t len)
{
   memcpy(dst, src, len);
   dst[len] = 0;
}

static int do_vsprintf(char* _r dest, const char* _r format, va_list v)
{
   return (int)__bprintf(outp_for_sprintf, dest, INT_MAX, format, v);
}

static void R(const char* format, const char* expected, ...)
{
   static int i = 0;
   char b[4096];
   va_list v;
   size_t chars_printed;

   va_start(v, expected);

   chars_printed = do_vsprintf(b, format, v);

   /* Possibly useless? */
   assert(chars_printed < 4096);

   /* If the number of characters is wrong, return error. */
   if (0
      || chars_printed != strlen(expected)
      || (memcmp(expected, b, chars_printed) != 0)
   )
   {
      fprintf(
         stderr,
         "T%.3i FAILED\n    EXP:\"%s\"\n    GOT:\"%s\"\n" "\tFMT:\"%s\"\n",
         i,
         expected,
         b,
         format
      );
      fprintf(stderr, "    chars_printed    = %zu\n", chars_printed);
      fprintf(stderr, "    strlen(expected) = %zu\n", strlen(expected));
      fputs("In hexadecimal:", stderr);
      {
         size_t x;
         for (x = 0; x < chars_printed; x++)
            fprintf(stderr, "    %hhX\n", (unsigned char)b[x]);
      }
      exit(1);
   }
   else
      fprintf(stderr, "Finished T%.3i\n", i);

   i++;
   va_end(v);
}

static void do_tests(void)
{
   /*  These tests are with reference to the glibc printf but also are inspired
      partially by the Wine MSVCRT test suite of printf, minus any of the MS
      extensions. No code is used from there directly. */

   /* Basic functionality */
   R("",       ""                      ,   ""              );
   R("Hello, world","Hello, world", 0);
   R("%i",     "10"                    ,   10              );
   R("%i",     "-2147483648"           ,   INT_MIN         );
   R("%x",     "abcd"                  ,   0xabcd          );
   R("%X",     "ABCD"                  ,   0xabcd          );
   R("%llX",   "FFFFFFFFFFFFFFFF"      ,   ULLONG_MAX      );
   R("%u",     "4294967295"            ,   UINT_MAX        );
   R("%llu",   "4294967295"            ,(long long)UINT_MAX);
   R("%llu",   "18446744073709551615"  ,   ULLONG_MAX      );
   R("%u",     "0"                     ,   0               );
   R("%llu",   "0"                     ,   0LL             );
   R("%%",     "%");
   R("%c",      "_", '_');
   R("%s",     "Hello, world"          ,   "Hello, world"  );

   /* This is where the failure occured */
   R("%#o", "037777777777", UINT_MAX);

   /* Correct behavior of narrow variants */
   R(  "%hhi",   "-1", 0xFF);
   R(  "%hi",    "-1", 0xFFFF);


   R(  "%hhi",   "0",  0xFFFFFF00);
   R(  "%hi",    "0",  0xFFFF0000);

   /* size_t, {u}intmax_t, ptrdiff_t modifiers */
   R(  "%zu",      "0",            (size_t)0);
   R(  "%zx",      "ffffffff",     (size_t)0xFFFFFFFF);
   R(  "%zi",      "-1",           (SSIZE_T)-1L);

   /* Flag tests */
   R(  "%#-*x",  "0xbeef                  ",   24, 0xBEEF    );
   R(  "%#*x" ,  "                  0xbeef",   24, 0xBEEF    );
   R(  "%#*X" ,  "                  0XBEEF",   24, 0xBEEF    );

   R(  "%0o"  ,  "17777777777"             ,   INT_MAX       );
   R(  "%#o"  ,  "017777777777"            ,   INT_MAX       );

   R(  "%#04o", "01777", 01777);
   R(  "%#05o", "01777", 01777);

   R(  "%.10i","-2147483648", INT_MIN      );
   R(  "%.*i", "-2147483648", 10, INT_MIN  );

   /* ($7.19.6.1:8) This prints nothing when the number is zero
   FLAG: Applies to hexadecimal. Octal is an explicit exception.
   */
   R(  "%.0d",     "",             0   );
   R(  "%.*d",     "",             0,0 );
   R(  "%.0i",     "",             0   );
   R(  "%.*i",     "",             0,0 );
   R(  "%.0u",     "",             0   );
   R(  "%.*u",     "",             0,0 );

   /* If only the dot is specified, it is the same as zero precision */
   R(  "%.d",      "",             0   );
   R(  "%.d",      "",             0,0 );
   R(  "%.i",      "",             0   );
   R(  "%.i",      "",             0,0 );
   R(  "%.u",      "",             0   );
   R(  "%.u",      "",             0,0 );

   R(  "%.4s" ,    "exam",         "example"   );
   R(  "%.10s",    "test",         "test"      );
   R(  "%.4s" ,    "test",         "test"      );

   /* Plus flag and other flags. */
   R(  "%+10i" ,   "       +10",   10  );
   R(  "%+-10i" ,  "+10       ",   10  );
   R(  "%+010i" ,  "+000000010",   10  );

   /* For nonzeroes, precision of zero has no effect. */
   R(  "%.0x", "deadbeef", 0xdeadbeef);
   R(  "%.*x", "deadbeef", 0, 0xdeadbeef);

   /* Flag tests demonstrating pad area overflow behavior, including pfxes. */
   R(  "%#10x","0xdeadbeef", 0xdeadbeef); /* Exactly the same as padding */
   R(  "%#7x", "0xdeadbeef", 0xdeadbeef); /* Less than padding */
   R(  "%#1x", "0xdeadbeef", 0xdeadbeef); /* Padding is explicit 1 (default) */
   R(  "%#*x", "0xdeadbeef", 0, 0xdeadbeef); /*Padding is zero passed by arg.*/

   /*  Gradual use of the padding area in both directions.
      Padding of zero included. */
   R(  "%*.*i", "       8086", 11, 0, 8086);
   R(  "%*.*i", "       8086", 11, 1, 8086);
   R(  "%*.*i", "       8086", 11, 2, 8086);
   R(  "%*.*i", "       8086", 11, 3, 8086);
   R(  "%*.*i", "       8086", 11, 4, 8086);
   R(  "%*.*i", "      08086", 11, 5, 8086);
   R(  "%*.*i", "     008086", 11, 6, 8086);
   R(  "%*.*i", "    0008086", 11, 7, 8086);
   R(  "%*.*i", "   00008086", 11, 8, 8086);
   R(  "%*.*i", "  000008086", 11, 9, 8086);
   R(  "%*.*i", " 0000008086", 11,10, 8086);
   R(  "%*.*i", "00000008086", 11,11, 8086);

   R(  "%-*.*i", "8086       ", 11, 1, 8086);
   R(  "%-*.*i", "8086       ", 11, 2, 8086);
   R(  "%-*.*i", "8086       ", 11, 3, 8086);
   R(  "%-*.*i", "8086       ", 11, 4, 8086);
   R(  "%-*.*i", "08086      ", 11, 5, 8086);
   R(  "%-*.*i", "008086     ", 11, 6, 8086);
   R(  "%-*.*i", "0008086    ", 11, 7, 8086);
   R(  "%-*.*i", "00008086   ", 11, 8, 8086);
   R(  "%-*.*i", "000008086  ", 11, 9, 8086);
   R(  "%-*.*i", "0000008086 ", 11,10, 8086);
   R(  "%-*.*i", "00000008086", 11,11, 8086);

   /* Zero padding tests. */
   R(  "%010x", "000000000a", 0xa);
   R(  "%#010x","0x0000000a", 0xa);
   R(  "%-010x","a         ", 0xa);

   /* ($7.19.6.1:6): */
   R(  "% +i", "+10", 10);

   /* FLAG: What if I try "% +.0i" with 0? It prints a space? */

   /*  Negative argument for padding is treated as if it had a minus flag.
      ($7.19.6.1:5) */
   R(  "%*.*i", "8086       ", -11, 1, 8086);
   R(  "%*.*i", "8086       ", -11, 2, 8086);
   R(  "%*.*i", "8086       ", -11, 3, 8086);
   R(  "%*.*i", "8086       ", -11, 4, 8086);
   R(  "%*.*i", "08086      ", -11, 5, 8086);
   R(  "%*.*i", "008086     ", -11, 6, 8086);
   R(  "%*.*i", "0008086    ", -11, 7, 8086);
   R(  "%*.*i", "00008086   ", -11, 8, 8086);
   R(  "%*.*i", "000008086  ", -11, 9, 8086);
   R(  "%*.*i", "0000008086 ", -11,10, 8086);
   R(  "%*.*i", "00000008086", -11,11, 8086);

   /*  Precision causes zero padding to be overridden ($7.19.6.1:6)
      This applies only to integer conversions. */
   R(  "%0*.*i", "       8086", 11, 0, 8086);
   R(  "%0*.*i", "       8086", 11, 1, 8086);
   R(  "%0*.*i", "       8086", 11, 2, 8086);
   R(  "%0*.*i", "       8086", 11, 3, 8086);
   R(  "%0*.*i", "       8086", 11, 4, 8086);
   R(  "%0*.*i", "      08086", 11, 5, 8086);
   R(  "%0*.*i", "     008086", 11, 6, 8086);
   R(  "%0*.*i", "    0008086", 11, 7, 8086);
   R(  "%0*.*i", "   00008086", 11, 8, 8086);
   R(  "%0*.*i", "  000008086", 11, 9, 8086);
   R(  "%0*.*i", " 0000008086", 11,10, 8086);
   R(  "%0*.*i", "00000008086", 11,11, 8086);

   /*
   ! What happens if I print .0 string?
   Other flags like zero pad should have no influence, which is good.

   Composite tests involving multiple formats
   */
   R(  "%*.*i__%0*.*i", "       8086__00000008086", 11, 3, 8086, 11, 11, 8086);
   R(  "_%i%i%zu!@#$",  "_000!@#$",                 0, 0, (size_t)0 );
   R(  "%8.4s|%-*s" ,   "    exam|ple     ",        "example", 8, "ple" );

   /*return;

   Floating point specific tests:

   R("%+#23.15e", "+7.894561230000000e+008", +7.894561230000000e+008);
   */

   /* DISCLOSURE: Test cases past this point are AI-generated.
      I used Claude Opus 4.6 and fixed some mistakes and formatting issues. */

   /* ==========================================================================
   * C99 printf test suite  -- non-float conversions only
   *
   * Test macro contract:
   *     R(format, expected, ...)
   *
   * Assumptions (per request):
   *     - int  is 32-bit
   *     - long long is 64-bit
   *     - portable across ILP32 / LP64 / LLP64 (Win64) provided arguments are
   *       passed with correct size; hence explicit suffixes and casts below.
   *
   * Standard references are to ISO/IEC 9899:1999 (C99) 7.19.6.1.
   * No POSIX/GNU/MSVC extensions (no %m, no ', no I, no b, etc.).
   *
   * Portability notes baked into the values:
   *   - INT_MIN written as (-2147483647-1): the literal -2147483648 is
   *     (unary minus applied to 2147483648) which on 32-bit int is NOT an int,
   *     so writing it directly risks a long/long long argument mismatch with %d.
   *   - %u args are given the U suffix or cast so they are truly 'unsigned int'.
   *   - 'h'/'hh' arguments are still passed as int (default promotions); the
   *     conversion, not the call, narrows them. Values chosen so narrowing is
   *     observable.
   * ==========================================================================*/

   /* ---------------------------------------------------------------------------
   * 1. Signed decimal (%d / %i) : sign flags, width, precision, and the
   *    interaction that '0' is ignored when a precision is present.
   * ------------------------------------------------------------------------- */

   /* Basic signedness + the '+' and space flags. Space is ignored when '+'
   * present is exercised separately below. */
   R("[%d][%i][%+d][% d][%+i]",
   "[0][-1][+42][ 42][+7]",
   0, -1, 42, 42, 7);

   /* INT_MIN / INT_MAX with and without sign flags. */
   R("min=%d max=%d +min=%+d",
   "min=-2147483648 max=2147483647 +min=-2147483648",
   (-2147483647-1), 2147483647, (-2147483647-1));

   /* Width, left-justify, zero-pad, and the precision-defeats-'0' rule. */
   R("[%5d][%-5d][%05d][%-05d][%.5d][%05.3d]",
   "[  123][123  ][00123][123  ][00123][  123]",
   123, 123, 123, 123, 123, 123);
   /* Above: %-05d -> '-' makes '0' ignored (left-justified, space-padded).
   *        %05.3d -> precision 3 makes '0' ignored; value padded to width 5
   *        with spaces after the .3 gives "123" -> "  123". */

   /* Precision 0 with value 0 produces NO digits (C99: "the result of
   * converting a zero value with a precision of zero is no characters"). */
   R("[%.0d][%.0i][% .0d][%+.0d][%5.0d]",
   "[][][ ][+][     ]",
   0, 0, 0, 0, 0);

   /* ---------------------------------------------------------------------------
   * 2. Unsigned decimal / octal / hex (%u %o %x %X) and the '#' flag.
   * ------------------------------------------------------------------------- */

   R("[%u][%o][%x][%X][%#o][%#x][%#X]",
   "[4294967295][37777777777][ffffffff][FFFFFFFF][0][0xffffffff][0XFFFFFFFF]",
   UINT_MAX, UINT_MAX, UINT_MAX, UINT_MAX,
   0u, UINT_MAX, UINT_MAX);
   /* %#o on value 0 prints just "0" (the '#' forces a leading 0 but does not
   * duplicate it): checked below explicitly. */

   /* '#' with zero values: 0x prefix is omitted for a zero value; octal '#'
   * yields a single "0". */
   R("[%#x][%#X][%#o][%#.0o]",
   "[0][0][0][0]",
   0u, 0u, 0u, 0u);
   /* %#.0o with value 0: '#' requires the output to begin with 0, precision 0
   * would give no digits, so the result is exactly "0". */

   /* '#' interacts with precision/width for hex. */
   R("[%#8x][%#08x][%#.6x][%#8.6x]",
   "[    0x2a][0x00002a][0x00002a][0x00002a]",
   42u, 42u, 42u, 42u);
   /* %#08x: with '0' pad, the zeros go AFTER the 0x prefix -> "0x00002a".
   * %#.6x: precision 6 pads digits to 6 -> "0x00002a" (prefix + 6 digits=8). */

   /* ---------------------------------------------------------------------------
   * 3. FLAG OVERRIDE / IGNORE rules explicitly (the requested part).
   *    C99 7.19.6.1 flag paragraph:
   *      - '-' : if present, '0' is ignored.
   *      - ' ' : if the space and '+' flags both appear, the space flag is ignored.
   *      - '0' : for d,i,o,u,x,X, if a precision is specified, '0' is ignored.
   *    These are the ONLY standard-sanctioned "override" behaviors; order of the
   *    flag characters is immaterial, so both orderings are tested.
   * ------------------------------------------------------------------------- */

   /* '+' beats ' ' regardless of the order the two flag chars are written. */
   R("[%+ d][% +d][%+ i][% +i]",
   "[+5][+5][+9][+9]",
   5, 5, 9, 9);
   /* Both "+ " and " +" must yield the '+' (space ignored) => same output. */

   /* '-' causes '0' to be ignored, in either flag ordering. */
   R("[%-06d][%0-6d][%-06x][%0-6x]",
   "[123   ][123   ][2a    ][2a    ]",
   123, 123, 42u, 42u);

   /* Precision present => '0' ignored, tested against the same value without
   * precision so the difference is visible. */
   R("[%06d][%06.3d]",
   "[000123][   123]",
   123, 123);

   /* All three ignore-rules stacked, both orderings, must collapse identically. */
   R("[%-0+ 8.3d][% +0-8.3d]",
   "[+123    ][+123    ]",
   123, 123);

   /* 4. Length modifiers: hh, h, l, ll, j, z, t  (no float, so no 'L').
     Arguments are still subject to default argument promotions at the call
     site; the conversion applies the narrowing. Values chosen so narrowing
     is observable and correct on both 32/64-bit. */

   /* hh : converted as signed/unsigned char.
      257 & 0xFF == 1 ; -1 -> 255 for %hhu */
   R("[%hhd][%hhu][%hhx][%hhd]",
   "[1][255][ff][-1]",
   257, -1, 0xFF, 255);
   /* 257 as signed char => 1 ; (-1) as unsigned char => 255 ;
   * 0xFF as unsigned char hex => "ff" ; 255 as signed char => -1. */

   /* h : converted as signed/unsigned short. 65537 & 0xFFFF == 1 ; -1 -> 65535 */
   R("[%hd][%hu][%hx]",
   "[1][65535][ffff]",
   65537, -1, 0xFFFF);

   /* l : long. Use L suffix so the argument is genuinely 'long'. */
   R("[%ld][%lu][%lx]",
   "[-2147483648][4294967295][deadbeef]",
   -2147483648L, 4294967295UL, 0xdeadbeefUL);

   /* ll : long long (64-bit). Full-range values with LL/ULL suffixes. */
   R("[%lld][%llu][%llx][%llX]",
   "[-9223372036854775808][18446744073709551615][ffffffffffffffff][7FFFFFFFFFFFFFFF]",
   (-9223372036854775807LL - 1),
   18446744073709551615ULL,
   0xffffffffffffffffULL,
   0x7fffffffffffffffLL);

   /* j : intmax_t / uintmax_t. Cast literals to the exact type to be
      size-safe. */
   R("[%jd][%ju]",
   "[-9223372036854775807][18446744073709551614]",
   (long long)(-9223372036854775807LL),
   (unsigned long long)18446744073709551614ULL);

   /* z : size_t (unsigned) and its signed companion. Cast so width matches o
      ILP32/LP64/LLP64 alike. */
   R("[%zu][%zx]",
   "[4096][1000]",
   (size_t)4096, (size_t)0x1000);

   /* t : ptrdiff_t. Value fits in 16 bits so it is identical on all models.*/
   R("[%td][%ti]",
   "[-1234][5678]",
   (ptrdiff_t)-1234, (ptrdiff_t)5678);

   /* ------------------------------------------------------------------------
   * 5. Characters, strings: %c %s with width, precision, left-justify.
   * ------------------------------------------------------------------------- */

   /* %c takes an int; precision has no meaning for %c and must be ignored.
   * Width and '-' apply. */
   R("[%c][%5c][%-5c]",
   "[A][    Z][Q    ]",
   'A', 'Z', 'Q');

   /* %s width, precision (truncation), and left-justify. Precision limits the
   * number of bytes taken from the string. */
   R("[%s][%10s][%-10s][%.3s][%10.3s][%-10.3s]",
   "[hello][     hello][hello     ][hel][       hel][hel       ]",
   "hello", "hello", "hello", "hello", "hello", "hello");

   /* %s with precision 0 => no characters; empty string handling. */
   R("[%.0s][%3.0s][%s]",
   "[][   ][]",
   "ignored", "ignored", "");

   /* The '0' flag is not defined for %s/%c (only d,i,o,u,x,X,e,E,f,F,g,G,a,A).
   * A strictly conforming program should not use it there; omitted on purpose. */

   /* ---------------------------------------------------------------------------
   * 6. Literal percent, and mixed composite formats.
   * ------------------------------------------------------------------------- */

   R("100%% done: %d of %d (%s)",
   "100% done: 3 of 10 (running)",
   3, 10, "running");

   /* Big mixed composite: many specifiers, flags, and length modifiers together.*/
   R("d=%+06d u=%#010x s=%-8.4s c=%c ll=%lld o=%#o",
   "d=+00042 u=0x000004d2 s=test     c=! ll=-1 o=010",
   42, 1234u, "testing", '!', (long long)-1, 8u);

   /* Sign-aware zero padding vs left-justify in one line. */
   R("[%+08d][%-+8d][% 08d]",
   "[+0000042][+42     ][ 0000042]",
   42, 42, 42);

   /* ---------------------------------------------------------------------------
   * 7. %n : stores number of chars written so far (into an int* here).
   *    C99 allows %n; only the count is checked indirectly by placing it mid-
   *    string and printing it afterward is NOT possible in a single R(), so we
   *    keep %n out of the equality-checked outputs. If your harness supports it,
   *    verify *n separately. Included here as a note only, not an R() case,
   *    because R() checks the produced string, and %n contributes no output.
   * ------------------------------------------------------------------------- */
   /*  (no R() for %n -- it emits nothing; test the side effect in your harness) */

   /* ---------------------------------------------------------------------------
   * 8. %p : output is implementation-defined. Only a minimal, value-agnostic
   *    check is safe. Most implementations print NULL as "(nil)" or "0x0";
   *    since neither is mandated, no strict-equality R() is given.
   * ------------------------------------------------------------------------- */
   /*  (no strict R() for %p -- implementation-defined representation)          */
}

int main()
{
   do_tests();
   return 0;
}

#endif
