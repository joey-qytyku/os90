#include <errno.h>

static unsigned long long os90_strtoull(const char* s, char** e, int base)
{
   return
      _read_int(
         0,       /* IsSigned */
         s,       /* BeginStr */
         e,       /* ppEnd */
         &errno,  /* pErrno */
         1,       /* Is64Bit */
         base     /* Base */
      );
}
