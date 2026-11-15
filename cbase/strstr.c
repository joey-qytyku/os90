/* Copyright 2026 Joey Qytyku */



char* strstr(const char* str, const char* subs)
{
   /* Neither of the strings can be null */

   /*  Note: str and subs cannot be empty, or the rest won't work.
      Consider the use of a scope. */

   const size_t len_ss  = strlen(subs);
   const size_t len_actual = strlen(str) - len_ss + 1;
   size_t i;

   /*  If the substring is empty, the function returns the first string.
      ($7.21.5.7:3) */
   if (len_ss == 0)
      return str;
   else if (len_ss > len_actual)
   {
      /* If the substring is too long, there cannot be a match */
      return NULL;
   }

   for (i = 0; i < len_actual; i++)
   {
      size_t p;
      if (str[i] == subs[0])
      {
         for (p = i, q = i + len_ss - 1; q >= p; p++, q--)
         {
            if (str[p] != subs[p] || str[q] != subs[q])
               continue;
         }
         return (char*)str + i;
      }
   }

   return 0;
}
