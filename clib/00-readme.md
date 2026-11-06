# OS/90 C Library

Author: Joey Qytyku
License: BSD 3-clause

## About the C Library

The source layout is mostly traditional, with one file for each function whenever possible.

## Build process and significant defines

List of macro definitions:
* `__LIBC_USEFLOAT`: Enables floating point functions and header definitions
* `__TESTING_LIBC`: Allows the insertion of a `main` function for testing

The result can be:
* libc.a
* libcnf.a (no float)
* libc.dll (dynamic library)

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

Extensions that are always safe to use:
- Compound statement/expr, which has been in GCC since the 80's.
- `__asm__` for symbol names
- Most inline assembler constraints, but no flag outputs

### Function names

All exported functions are declared with a leading underscore which is removed using objcopy.

## Float-sensitive and float only

Modules containing code that cannot work at all without an FPU are in the `fltonly` folder. If they can work with or without it, but potentially missing features, it is in `fltsens` for float-sensitive.

## Notes about C++

C++ before ISO is a completely different language. It is very difficult to write code that is compatible with it in an ISO-compliant compiler.

There are also headers like `iostream.h`. There are no plans whatsoever to support such versions of C++.

It may be feasible to get both modern and older versions of the GNU C++ standard library to work, but it not currently in the roadmap.
