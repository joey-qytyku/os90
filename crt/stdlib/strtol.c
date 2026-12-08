#include <errno.h>

static long os90_strtol(const char* s, char** e, int base)
{
   return
      (long)_read_int(
         1,       /* IsSigned */
         s,       /* BeginStr */
         e,       /* ppEnd */
         &errno,  /* pErrno */
         0,       /* Is64Bit */
         base     /* Base */
      );
}
