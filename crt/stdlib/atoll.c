long long atoi(const char* s)
{
   int N;
   long long a = 0;

   while (*s == ' ' || (*s >= 9 && *s <= 0xD)) /* Skip leading space */
      s++;

   N =   *s == '-' ? (s++, 1) /* If followed by -, negate */
       : *s == '+' ? (s++, 0) /* Otherwise don't */
       : 0;

   for (; *s >= '0' && *s  <= '9'; s++)
      a = a * 10 + (*s - '0');

   return N ? -a : a;
}
