/* Copyright 2026 Joey Qytyku
/* SPDX-License-Identifier: ISC */

int atoi(const char* s)
{
   int N = 0;
   int a = 0;
   while (*s == ' ' || (*s >= 9 && *s <= 0xD))
      s++;

   if (*s == '+')
      s++;
   else if (*s == '-')
      s++, N = 1;

   for (; *s >= '0' && *s  <= '9'; s++)
      a = a * 10 + (*s - '0');
   return N ? -a : a;
}
