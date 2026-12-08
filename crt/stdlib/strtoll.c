#include <errno.h>

static long long os90_strtoll(const char* s, char** e, int base)
{
   return
      (long long)_read_int(
         1,       /* IsSigned */
         s,       /* BeginStr */
         e,       /* ppEnd */
         &errno,  /* pErrno */
         1,       /* Is64Bit */
         base     /* Base */
      );
}
