4d 5a 3c 00 01 00 00 00  02 00 02 00 ff ff 02 00
10 00 00 00 00 00 00 00  1e 00 00 00 00 00 00 00
0e 1f ba 0d 00 b4 09 cd  21 b4 4c cd 21 57 69 6e
64 6f 77 73 20 70 72 67  21 0d 0a 24

# Optimized Executable Format (OXF)

OS/90 uses a custom executable format that is built from ELF relocatables using a utility, which also features an optional compression option.

This is the format of all services and userspace programs. The kernel, however, is a flat binary loaded at a fixed address.

OXF trades disk usage for faster executable load times by aligning the section space, but it also has space optimizations.

## Overview of Improvements

ELF, COFF (go32 or MS), and other formats allow executables to be in highly inefficient configurations. They are designed for simplified and fast linking.

This includes:
- OS-specific stuff of limited use (data directories in PE, ELF PH +`.interp`) in my OS specifically.

- Program sections not aligned to page boundaries. It is difficult without
  special options not supported on all linkers.
  - OXF aligns sections
    others are made to come before them due to their less strict align
    requirements.

- Relocations are often extremely large for the information they convey. COFF
  is especially bad because it always stores the addend even though it is
  rarely ever used.

- Relocations that are fixing the same symbol have no relation to eachother,
  meaning that linking an external symbol requires performing an entire
  lookup, potentially dozens or even humdres of times for common functions.
    - OS/90 bundles relocations based on their symbol. It recognizes fewer
      relocation types and doesn't use all 32 bits of the offsets.

- Symbol strings are stored in null-terminated form which reduces space usage
  but makes string comparison slower.

While these formats are great for portability and allow using the same tooling for different platforms, OS/90 has different requirements.

## Limitations

- No position-independent code support.
- Only for i386
- Limited support for debugging

It is possible to add extra debugging information with a separate file, which
is something that clang does on Apple systems.

## High Level Overview

```
| Optional DOS stub |
| Header            |
| Section headers   |
| Section data      |

```

## Sections

Section headers are a linked list of structures normally stored near the start of the file. The order is based on the addresses they occupy.

### Predefined sections

Most of these are defined wrt ELF with some differences

- `.text`: executable code
- `.data`: mutable data
- `.rodata`: Read only data
- `.bss`: Zero-init data
  - This section has a file offset but it should never be read, and only
    interpreted as the local

The linker script used to generate the relocatable object should collapse
subsections so that there are no more than one dot, but this is not required for any sections except the above ones. The above also are aligned to 4096 bytes at all times in the file and in the memory image.

Then there are relocations in the format `.rel.*`. The relocations of `.text`
are stored in `.rel.text`. It is suggested that relocations cme first because they only require a 4-byte alignment.

> Alignments is determined by the source sections when the utility is generating the executable or library.

### Section Header

A section header can be located at any point in the file but should occur earlier to minimize alignment cost. They should be aligned at 4 bytes.

Section sizes are counted in bytes by a 28-bit size, where zero is the maximum 28-bit number plus one. Sizes do not have to be in counts of the alignment. That means a section at the end of a file does not need padding bytes.

A section header looks like this:
```
[ZRppVVVVVVVVVVVVVVVVVVVVVVVVVVVV]
[____ffffffffffffffffffffffffffff]
[LLLLLLLL]
[...]
```
* `V`: The size of the section, zero is the maximum + 1
* `R`: Read-only permissions if set (i386 has no NX)
* `f`: Offset into the file of the section
* `L`: Length of name string
* `Z`: Last section in the list
* `p`: Nonzero selects the compression method, only `01` is defined for `.text`
* `...`: ASCII-encoded name of the section, no null terminator, truncated to no more than 247 characters.

To get to the next section header, round the address of the last byte by 4.
It is important to do this correctly. No more than 3 bytes should be skipped.

> Section headers in OXF do not have alignment. Use memcpy and memcmp in C
> implementations. The maxmimum size of a header is 256 bytes.

## OXF Header

OXF allows for a DOS stub, where the `e_lfanew` offset points to the magic string "OS90". It is not required.

Executables (`.exe`) have an implied entry point at the start of the `.text` section. The entry point in the source object header is ignored.

## Relocation format

OXF defines relocations in a bundled format. References to the same symbol are part of one relocation bundle.

That means for every external symbol that should be fixed, there will be only a list of offsets and optional addends. Relocations with addends are stored in the same space.

> OS/90 does not need `.rela` sections and from what I have seen, there is no
> reason for the assembler to ever emit one. I have seen libc.a on a 386 Linux
> systems and have seen no such sections. Additionally, the .so versions used
> dynamic equivalents which OS/90 doesn't need either since the DLL is already
> relocatable, and it only exists for DLLs that have fixed addresses. GO32 COFF
> does not even have addends at all.

OXF supports PC-relative and basic additive fixups, corresponding to `R_386_PC32` and `R_386_32` in the ELF format.

A record starts with a 16-bit header:
```
[Xsssssss|ssssssss]
```

Key:
* `X`: If set, there is a count field, otherwise, only one relocation.
* `s`: Index to section's symbol entry that we are adjusting (15-bit)

After that there is a 16-bit count, which limits the number of times a symbol is used to 65536, because zero is interpreted as 1.

Finally, there is a list of relocation directives which apply to the symbol. They are not uniformly sized.
```
[VVVVVVVV|VVVVVVVV] [VVVVVVVV|VVVV__tz]
```
- `t`: PC32 if 1, else ADDR32
- `z`: size descriptor.
- `_`: Reserved zero

In the worst case relocations take up 6 bytes. This is smaller than ELF and
COFF.

> `0xFFFFFFF` is the maximum offset, which limits the size of a section. The maximum section size is that plus one because counts as one.

## Symbol tables

Each section that defines public symbols has a symbol table section with the
same name as in ELF. The purpose of the symbol tables is to map fixups to the
object they are referring to by name.

## String table

Strings are stored using a 2-byte-granualar zero-padded format so that lookups
and comparisons are faster. The string table is not guaranteed to be sorted
but the symbol table is.

> Technically the difference between them is contrived. The fixup itself can
> reference the symbol by explicit index directly to the string.

> Yes, but the problem is when the symbol needs to be found in another DLL
> in order to patch it in. How would I do binary search? I can do both though.
> Have a table of references to the strings for bsearch and let the fixups
> reference the string since

> What? Symbols have addresses. I will see what ELF does but it matters.

> BTW aligning them isn't really that useful. If I want string equality to be fast, which is important if bsearch for small groups (preferable power of two I suppose, safer in corner cases). I can also make the length always even with a dummy symbol.

## `oxfutil`

`oxfutil` is responsible for converting an ELF relocatable into OXF. All objects must first be merged into one. Currently, there are not plans to support other input formats, but it is possible.

Options:
* `c`: compress executable
* `b`: build executable from relocatable
* `o`: Specify output name

After that follow one argument for the input file name and if `o` is specified, the output file name.

Example:
```
oxfutil bco main.o main.exe
```
