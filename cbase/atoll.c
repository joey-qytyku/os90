long long atoi(const char* s)
{
   int N = 0;
   long long a = 0;
   while (*s == ' ' || (*s >= 9 && *s <= 0xD))
      s++;

   N = *s == '-' ? (s++, 1) : *s == '+' ? (s++, 0) : 0;

   for (; *s >= '0' && *s  <= '9'; s++)
      a = a * 10 + (*s - '0');
   return N ? -a : a;
}
