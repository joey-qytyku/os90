#include <errno.h>

static unsigned long os90_strtoul(const char* s, char** e, int base)
{
   return
      (unsigned long)_read_int(
         0,       /* IsSigned */
         s,       /* BeginStr */
         e,       /* ppEnd */
         &errno,  /* pErrno */
         0,       /* Is64Bit */
         base     /* Base */
      );
}
