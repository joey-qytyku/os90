/* Copyright 2026 Joey Qytyku */



/* Tested against the glibc implementation. */

int strcmp(
   const char* lhs,
   const char* rhs)
{
   int diff = 0;

   do {

      diff = *lhs - *rhs;

   } while (*(lhs++) != 0 && *(rhs++) != 0);

   return diff;
}
