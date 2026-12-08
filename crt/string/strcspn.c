/* Copyright 2026 Joey Qytyku
/* SPDX-License-Identifier: ISC */
/* Tested and working */

static unsigned char_not_in_s2(char c, const char* s)
{
   do
      if (c == *s)
         return 0;
   while (*s++);
   return 1;
}

unsigned long _strcspn(const char* s1, const char* s2)
{
   unsigned long n = 0;
   while (char_not_in_s2(s1[n], s2))
      n++;
   return n;
}
