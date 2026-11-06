/*
  errno is only defined to be 3 possibilities in the C standard.
  The SysV ABI defines the exact numbers for consistency reasons.

  OS/90 does not collide with any of these definitions although they are not
  defined because OS/90 is not POSIX.
*/

#ifndef _ERRNO_H

#define EDOM 1
#define EILSEQ 2
#define ERANGE 3

int* __get_errno_ptr(void);

#define errno (*__get_errno_ptr())

#endif /* _ERRNO_H */
