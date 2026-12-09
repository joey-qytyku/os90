# OS/90 C Library

Author: Joey Qytyku
License: ISC

## About the C Library

OS/90 has a C library. It doesn't a name of its own, it is just part of the OS.

Unlike software from the 90's, it aims to be genuinely standards-compliant and correct for all features implemented. Not reasonably compliant, but fully compliant or it isn't included. Incomplete is always better than incorrect.

It is also very minimal and lacks some features deliberately. For instance, there are no locales except C, no multi-byte character support, and zero wide character functions whatsoever.

OS/90 aims for compliance with C99 minus the C95 library additions, and does not include the math library (porting and linking the DJGPP library is an alternative).

## Project directory

The top-level directories are not unusual. Each header or major group of functions gets a subdirectory.

## Build process and significant defines

### Macros during build

* `__TESTING_LIBC`: Allows the insertion of a `main` function for integrated tests.

### Floating point

OS/90 requires an FPU, but the kernel cannot use it directly.

Any code that uses floating point operations must go in the `float` directory. In the event of a freestanding build for linking with the kernel, these functions instead compile to stubs that do nothing and should not be called.

### Artifacts

`crt.dll` is built with full floating point support and every component.

`klib.a` is the library for the kernel. It is built without floating point

There is no support for static linking the C runtime library and no plans to.

### Complier options and requirements

OS/90 is not SysV-compliant but uses nearly all the same:
* calling conventions
* data layouts and alignments
* bit field packing and align rules

The one exception is that `char` must be unsigned. This can be enabled with `-funsigned-char` if not already on.

SysV calling conventions and data layouts must be used and not be altered by any switch. Symbols must _not_ be prefixed with an underscore. The exception is the way that char is promoted to int to handle the unsigned `char`.

GCC 2.7.2.1 is currently the hard limit to build OS/90 and the C library. If anything older works it is unsupported.

## Float-sensitive and float only

Anything that cannot work without a floating point unit is part of the CRT and not the C base. Freestanding variants of printf and scanf can have float features disabled.

These specific modules can be compiled more than once to build the CRT and the base.

## Integrated Test Suites

Shell scripts can be executed to run test suites using the local C compiler. On Mac it is clang.

## Rules for header files

Broken header files have been a problem for decades in the C language which OS/90 tries to avoid. Issues would range from ISO non-compliance, dependence on specific compiler extensions, defining things like `min` and `max` in `stdio.h` or other extraneous definitions that don't follow the ISO namepace rules, among many other issues that sometimes persist even to this day.

OS/90 aims to avoid this so there are rules for how headers are structured. The headers are currently dependent on the GNU C compiler and are meant to also work in C++.

- No attributes that change calling conventions, because all functions must be available by implicit or explicit declaration.
- `extern "C"` is required for C++ support.
- Use of the `__extension__` keyword or conditional compilation for strict compliance

## Rules for source files

* Use of GCC extensions should be minimized
* C89 style but the `long long` type is accessible
* No floating point use outside of the `float` directory

Extensions that are always safe to use:
- Compound statement/expr, which has been in GCC since the 80's.
- `__asm__` for symbol names
- Most inline assembler constraints, but no flag outputs

`__attribute__` on a function should always be after the return type.

## Notes about C++

C++ before ISO is a completely different language. It is very difficult to write code that is compatible with it in an ISO-compliant compiler.

There are also headers like `iostream.h`. There are no plans whatsoever to support such versions of C++.

It may be feasible to get both modern and older versions of the GNU C++ standard library to work, but it not currently in the roadmap.
