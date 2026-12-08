/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

char* strchr(const char* p, int c)
{
L: if (*p == (char)c)
      return p;
   if (*p == 0)
      return 0;
   p++;
   goto L;
}
