/* Copyright 2026 Joey Qytyku */
/* SPDX-License-Identifier: ISC */

#include <stdio.h>

/* The size is already truncated */
static void buff_commit(
   char* dest,
   const char* src,
   unsigned long N)
{
   memcpy(dest, src, N);
}

int snprintf(
   char* __restrict__ buffer,
   unsigned long bufsz,
   const char* __restrict__ format,
   ...
   )
{
   __bprintf();
}
