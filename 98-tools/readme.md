# About the integrated toolchain

Each operating system has a directory containing a compiled binary toolchain.

This includes:
- GCC 2.7.2.1 (build for modern systems!)
- JWasm

Thanks to the approach detailed in [https://github.com/decompals], I was able to use the scripts for GCC 2.7.2.1 in particular.

For binutils 2.7, I had to made some changes in the source code. Host information was a non-issue. Here is what I did:
- Added `#include "as.h"` to top of `tc-i386.h` and `tc-i386.c`
- Moved `struct relax_type` definition to as.h before subsequent includes
- Removed extern from `int flag_16bit_code` in `tc-i386.h`
    - Possibly due to a compiler bug they relied on? extern declarations with no assignment are not supposed to emit data.
- Added `-std=gnu89` and werror warning overrides so that it compiles less strictly
    - For some reason I cannot find any reference to werror in the file, why is this needed?
- Replaced `config.{sub,guess}` with modern versions

Build process:
- Run make for each module manually:
    - `libiberty`
    - `gas`
    - `ld`
- Copy `as.new`, `ld.new` to the binary directory

