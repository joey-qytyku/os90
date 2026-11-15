/* Copyright 2026 Joey Qytyku */



#include <stdlib.h>
#include <errno.h>
#include <limits.h>

long strtol(const char* str, char** end, int base)
{
   return _parse_integer(
      str,
      end,
      __get_errno(),
      LONG_MAX
   );
}

long long strtoll(const char* str, char** end, int base)
{
   return _parse_integer(
      str,
      end,
      __get_errno(),
      LLONG_MAX
   );
}

unsigned long strtoul(const char* str, char** end, int base)
{
   return _parse_integer(
      str,
      end,
      __get_errno(),
      ULONG_MAX
   );
}

unsigned long long strtoull(const char* str, char** end, int base)
{
   return _parse_integer(
      str,
      end,
      __get_errno(),
      ULLONG_MAX
   );
}

#ifndef __TESTING_LIBC

#endif
