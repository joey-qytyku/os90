# 18 September 2026 (FIRST ENTRY)

OS/90 is going to start "from scratch" and will need updated tools.

My plan is to use this repository to fully contain the tools as binaries. The
source will be separate due to its size.

Tools will include:
- nasm
- jwasm
- gcc/binutils

`tools` is a directory with host platform binaries. I have one for macOS.

I have considered using Docker for all development, since this would allow for
the use of one set of binaries that Linux and WSL users can access.

## Problems with GCC build

DJGPP does not have to be the basis of the toolchain. It is probably more
worthwhile to use the ELF format instead because of its superior TLS and
dynamic linking support.

I should use a prebuilt i386-elf-gcc.

Tools like nasm and jwasm can stay though.

Is TLS supported on old GCC? DJGPP extensively uses __fs and __gs segments so
I assume the idea existed.

It was added in GCC 2.95 which is very recent.

However, TLS support at the system level is not hard to do.

TLS relocations require completely different relocations and a quite complex
ABI extension which was standardized in the 2000's or so.

So I don't think it can work easily. If it does though, it must be a strictly
optional feature.

## Toolchain

I want people to be able to clone the repo and get started. That means a linux
version of i386-elf-gcc is essential. I will also need bochs, maybe qemu, and
possibly ia16-elf-gcc, which BTW does actually work well under DJGPP and has
binary releases.

DJGPP hosting should always be possible. I will not make it difficult at all.
Obviously development isn't feasible since Bochs doesn't run directly on DOS,
but it does run on Windows 95. DJGPP already supports ELF too.

> I don't think 2.7.2.1 uses CFLAGS or CC at all. I see no evidence at all in
> configure or the generated makefile, the latter completely overwriting
> CFLAGS. Also, I know ahead of time that bison/flex will be a nightmare.

Yes, the build system is complete trash. clang and modern GCC are very strict
compilers so they won't handle implicit declarations well.

So I have to go along with the configure script and probably hack the makefile
(not that hard) so that it passes the flags.

Since my college now provides access to expensive LLMs through a website, I
can ask a more capable model about how to do this if I get stuck.

## GCC 2.7.2.1

I can change the config directory to continue with pretending to be alpha.

However, there are many obstacles, such as getting bison and flex to generate
the right output. This can only be done in the build process, unless I repeat
the build process elsewhere.

Anyway, I was actually able to build xgcc. ChatGPT isn't exactly clear on what
commands I should run and in what order.

For alpha simulation to work I need to ensure it does not depend on that
proprietary library.

I removed it from the configuration, although it is bizzare that it even tried
to use it, especially considering that the compiler itself appears to work
(haven't really tested it though) and it happens with libgcc.

I am not sure if ChatGPT is confused or if I am (maybe both). I will look into
it.

There is a warning in the makefile that I have to use an old GCC or a certain
routine will run recursively forever. This is very strange because that
procedure is normally implemented in assembly. I will test mulsi3 later if
this works.

I think I supplied the target wrong. I will do a more careful check on the
configuration.

Also, I need binutils to work in the target architecture and it may need to a
very old version too.

# 19 September 2026

## To what extent will OS/90 be portable?

The kernel is much smaller now and contains most of the non-portable code.
That means it is possible for anyone to implement an OS/90 kernel.

For actual portability though, there are a number of difficulties:
- The C library is only semi-portable and has no fallback code
- Most scheduler and IRQ handler code will be in assembly
- Pages and virtual memory need to be abstracted for the MM server to be truly
  portable

The C library CAN be made portable, but it adds substantial complexity,
especially for platforms that don't pass variadic arguments on the stack and
whatnot. The GCC compiler of course provides built-in macros to make this
easier.

Header files can be automatically generated with scripts or a specialized
program. That is was stdc++ probably does.

However, I am of the opinion that portable design means better design in most
cases. My printf is more efficient and complete than ever before and it is
completely portable to 64-bit and 32-bit platforms.

Non-portable code sort of defeats the purpose of even using C.

OS/90 certainly requires the following:
- A paged MMU
- 32-bit addressing
- User and supervisor modes
    - Can use different stacks or even EIP, x86 uses the stack only
- Possibly some concept of IO privilege

The last one works perfectly on systems with MMIO, assuming the regions are
page aligned. Port-mapped IO wasn't used on m68k.

The other issue with portability, and probably the "worst" one is that the
hardware is completely different.

There isn't one m68k or one arm64, unlike the PC which used the same hardware
for 32-bit and 64-bit generations.

It also requires adherence to a different boot protocol.

For ARM, MIPS (I think?), and Itanium there is UEFI, but most ARM systems
don't use it.

Itanium also is impossible to emulate as a full system. I don't know how they
ported Linux to it, but this emulator was obviously never disclosed. I really
did look.

There is an emulator for the IBM z/Architecture which may be interesting,
especially considering that it has virtualization features that allow for
granular control over IO. The emulator may not be idea for debugging, though.
However, documentation is scarce.

ARM is by far the least predictable unless it is one of the really old 32-bit
Acorn computers (not a bad idea). Interrupt controllers vary by chipset, which
means needing to support each of them, or having a hardware abstraction layer
of some kind (like Windows NT).

There was a certain line of PCs that were x86 but completely PC-incompatible
and didn't use BIOS back when EFI did not exist. Windows 2000 was able to run
on it by simply changing the HAL and leaving the rest exactly the same.

Portability is nice, but I need to seriously evaluate if it is worth it. m68k
is probably the most likely alternative platform, and x86-64 PC-compatibles.
IBM Z is unlikely but not impossible, since the hardware is somewhat
standardized for backward compatibility.

ARM is totally not going to happen, since there is no such thing as a single
"arm" architecture and OS/90 will have very little application in such
systems, certainly anything beyond the 32-bit or 28-bit ARM.

The HAL concept is a good idea though. CPU-specific code can be paired with a
specialized HAL.

The scheduler code will be mostly assembly.

```
Proposed style of naming sources in the kernel:
.c86
.cm6
.c64
```

For x86, it is still concievable that "legacy" hardware like the PIT or RTC
may not be present or that it is unnecessarily limiting (no multi-processor
interrupts for example). In this case, we expect that the HAL initializes the
active PIC if necessary and reports the vectors it is mapped to. The scheduler
code will be assembly but it at least knows where to map them. There could be
more than one APIC for example, so this cannot be done purely at compile time.

The number of interrupt vectors also varies. On the x86 PC there are some
guarantees we can rely on. The IDT can also be shorted and partially emulated
with exceptions.

What matters is that the kernel exposes an interface that says "these are the
interrupt vectors available" so that the PnP manager can perform further
detection and assignment on them.

There is also DMA which is implemented very differently, and m68k has a
concept of it in the MMU (was it ever used?). Some DMA controller send
interrupts while others only send a DMA done signal to the hardware (more
common).

PCI DMA for example is completely transparent to the system but could
sometimes support scatter/gather.

The methodology should be to leave the door open but but focus on i386. That
means no strong assumptions should be made on the underlying system (interrupt
levels, VGA, etc.)

Servers can also be platform independent, including the one responsible for
VGA framebuffer access or simulation. If VGA does not physically exist, it may
have to emulate it. How this is done is something I have yet to decide on.

## Old compilers

I will wait for my college to enable API keys on my account and use an LLM to
try and get GCC working, unless someone already did this.

For now, I will use a regular ELF cross-compiler.

## Server crashes

The filesystem server crashing would almost certainly bring down the whole
system, but not immediately. It would basically render all files inaccessible
except maybe console IO, depending on the layout.

Crashes in the filesystem would have to be a failure on my part rather than
anyone else's, or resulting from misdiagnosed disk corruption.

I won't be going for high reliability but what I do want is the ability to
detect where an error happened and report it, while hopefully avoiding
undesireable memory corruption and data loss. The file server can flush
buffers in the event of a crash preventing unsaved files from being lost.

If I go for portability I certainly must avoid x86 segmentation.

## Kernel service authentication

OS/90 will not focus on security, but I do not want any program to be written
in a way that it relies on server-level access.

The kernel needs to authenticate calls, if possible. A jump statement into a
server should not cause an elevated operation except if the entry point was
used.

> It should be done transparently, but I don't think it is that important now.

## Avoiding dynamic linking overhead

It is theoretically possible to export the entire C library using a call
table. There is overhead when calling but it is very small.

The C standard allows this, but it must be possible to take the address of a
function but NOT the function pointer itself.

```
int (printf)(const char *, ...);

/* Just a pointer */
void* p = &(*printf);
```

AmigaOS actually did this. The disadvantage is having to define a variable and
always loading it into a register before calling anything.

It works for the kernel because it can easily have a fixed entry point table.
For servers it is probably the right way to do it, so there aren't any missing
symbol errors. There are of course versioning issues that can be avoided with
installation checks.

I will probably use dynamic linking.

If it needs to be both stable and versioned then call table is the correct way
and much more robust than other solutions.

## How to start

I would really like to use 2.7.2.1 but it really isn't necessary.

However, if I am going to have significant limitations in the kernel size
(less severe now) it would be a good idea to test in this way. It gices a
better picture of the resource using a speed that it would have if hosted
using purely 90's software and hardware.

Someone actually already did this, it seems. They are only binaries, but
presumable functional enough to build libgcc.

The builds are for mipsel and target the PSX but I can probably apply the
patches and follow the commands in the dockerfiles to build the tools.

Also, it does not come with a working linker. I don't know what to do about
that, since the linker won't compile and the errors are in source code.

I am not sure if binutils is known for backward compatibility. There are many
things that could go wrong, although not too many.

`gcc` will try to call the system linker if it cannot find its own linker.

I can always use a newer version of binutils though.

BTW the correct way to build on macOS is to actually retrofit the Darwin/ARM
platform because it actually requires that to be correct. The data model
(LP64) must be conveyed through macros, for example. config.guess should also
be replaced by a newer version.

I did get a working xgcc but it is likely that it won't work due to
incompatible data models.

The script I found does not go much further than generating the executables. I
am not sure how library linkage is done. I would assume GCC knows where to
find them.

It does actually work. However, the installation must be done somewhat
manually and requires setting the PATH correctly or it cannot find the files.

I don't know what binutils will take but it may be even more intrusive. The
most important thing is to perform a few similar patches. That includes making
sure __eprintf is including too.

Includes will not matter because I will only use my own.

```
Data types (since portability is being considered)
/* s1 s2 s4
   b1 b2 b4 */

s4 main(s4 argc, const s1* argv);
```

For the linker, it is very important to build only what is necessary and do
each individually to get the executables.

binutils 2.7 is the oldest I could find, is packaged with 2.7.2 versions of
DJGPP, so it should be totally compatible.

ChatGPT can't help because now its context is completely littered with the
previous conversation and it is hallucinating.

## How to build binutils

There is a forum post somewhere on trying to get binutils to work. I will try
to do it first.

I found an error in GNU AS.

I think I should use a later version. However, issues like this are often
configuration problems.

There may be patches for this. I will look into it.

One website is saying to change the array to a pointer, which

Turns out an error in the source code, or maybe a compiler quirk (likely)
caused the binutils developers to write `extern int _flag_16bit_code` in the
tc-i386.c file which is obviously wrong and only declares the variable (it is
already public). I removed extern and it is fully functional now.

libiberty required some hacks on the makefile but it compiled fine, along with
bfd.

Summary of my changes for future reference:
- Added `#include "as.h"` to top of `tc-i386.h` and `tc-i386.c`
- Moved `struct relax_type` definition to as.h before subsequent includes
- Removed extern from `int flag_16bit_code` in `tc-i386.h`
- Added `-std=gnu89` and werror warning overrides so that it compiles less
  strictly
    - For some reason I cannot find any reference to werror in the file, why
      is this needed?
- Replaced `config.{sub,guess}` with modern versions

It gave me as.new which should be it!

Now I need the linker.

## Useability considerations

I would never maintain a fork of GCC to add OS/90 as a platform. Instead, I
would do something like this--taking an existing platform and changing the
library definitions, include directory, and whatever else, passing flags
implicitly, or whatever combination of hacks.

I don't want `__linux__` defined at compile time but I will see to what extent
I can eliminate this when I do proper research.

## Back to Linker

Linker built with zero problems.

## Progress

I have all the binaries needed to compile object files. I don't have libgcc
but that will be a separate challenge.

Yes, it does generate basic object files. I will try to compile a more
complicated file like printf to confirm working status.

It needs an include path, but I would never think to make it part of the
installation. DOS has no concept of symlinks and neither does the FAT
filesystem, so I cannot do that either. I will have to use arguments.

I may want to write a specs file to handle predefines later.

It may have been a better idea to build the compiler with few or no
optimizations just to be really sure that it works correctly, but it was
portable back then to 64-bit architectures, so I guess I will just use what I
have.

2.7.2 is not 2.7.2.1, and both were in fact months apart. I need to be sure
that extensions worked as expected. I have written outlines of some important
ones.

I could repeat the process. Binutils is good. I can rebuild GCC with the same
script but change the version...

IDK, I would have to be careful with the patches since they will only work on
certain versions, or else I may have to do them individually.

Actually, the patches are versioned correctly. I can probably repeat the
process easily for 2.7.2.1.

I removed some of the patches that caused strange things to appear in the -v
input and I now have the exact compiler that I need.

I noticed that `__GNUC_PATCHLEVEL__` is not defined for this compiler, which
is a problem that I should keep in mind.

# 20 September 2026

## The assembler

I could switch to GNU AS as the main assembler and rely on its intel syntax.

It actually does not support the `.intel_syntax` directive.

There is as86 which supports 32-bit code but it is very old and best known for
being used to build the oldest Linux kernel.

as86 is extremely ancient. Its code is not even updated to ISO C.

I already have JWasm which is intel syntax and supports ELF.

I will adopt JWasm as the standard external assembler because it it uses less
memory and disk space for self-host.

JWasm is probably multi-pass and optimizing. as86 most probably isn't.

## Boot and kernel

The boot program I wrote can be repurposed, since it does nothing that I don't
want. The only issue is that it loads in the HMA and it relies on DOS, which
are both okay.

OS/90 could conveivably run on x86-64 but it would need to use hardware
virtualization and nested paging since v86 mode is disabled. I do not know how
this would integrate with the scheduler or even the VDM subsystem, since the
VM would simulate an actual CPU (so CR loads would actually change between PM
and RM, unless I do something else). I would have difficulty making it a
schedulable entity.

The kernel itself can probably be written into 3 or 4 files. It will be little
more than a "router" and it will also provide basic memory allocation.

By routing I mean sending exceptions to servers (this is where portability is
a problem) from running threads based on their mappings, sending IRQs to
threads or a server (that is, forcing a thread to run server handler code).

The interrupts will be naturally multithreaded and will also use the nested
mode of the 8259. The only issue is properly sending EOI signals which
unfortunately requires privilege escalation.

I still insist on servers being libraries with extended privilege rather than
processes with IPC. I think AmigaOS worked like this, but I am not sure.

Entering server space will be integrated with the internal service stack. If a
thread calls INT it probably can't be entirely handled in ring-3.

It could though, and the IDT can be safely compressed.

The IDT is 0x78 entries long because it needs to handle the slave PIC. That
makes is 960 bytes if I were to multitask it, but this does allow simple INT
calls to be serviced in ring-3 until raising privilege is necessary.

It is still quite unlikely that an INT call will truly stay in the kernel.

Yes, a filesystem call will probably require the use of a block device driver.
That is, if it doesn't hit cache. Otherwise, the filesystem can serve the user
very fast, and it runs entirely in userspace.

# 20 September 2026

## libgcc

I cannot build this without certain includes. For some reason the
documentation says I need to use an old version of GCC to build it or __mulsi3
will recur infinitely.

libgcc can be built using my own includes, but it requires substantial changes
to the build system.

It consisted of three files, I think. I should be able to compile them
manually without the makefile.

Shouldn't be too hard.

## Block devices

DOS uses drive letters, and I can preserve some compatibility, but this isn't
really the best way to organize block devices.

I can do what AmigaOS did and use multiple root directories.

For example:
```
ATA0-1:/COMMAND.COM
INIT:/VDM.SE
```

UNIX uses node graphs and also names each of the interfaces in ways that don't
collide, and relies on /etc/fstab to mount the drives with the correct
options.

Each of these drives can have DOS/Windows compatibility letters.

As a side note, the mulsi3 thing is nonsense because it is just defined as
multiplying two numbers. It is probably for architectures that don't have
double precision when multiplying or something like that.

It may be a disturbance to the user when using drive letters in DOS and not
always knowing or predicting what the host ones will be.

However, the right way is the right way. The above naming system is
unambiguous and is totally independent of driver load order.

In fact, compatibility mappings can even be changed at runtime. Windows
internally works like this and places block devices inside the object space,
similar to `/dev/` in UNIX.

For Linux compatibility (I will strongly consider it) I will do something
similar to DJGPP.

Linux i386 is not that hard to implement as a subsystem. There are about 200
system calls but most of them are fairly basic redirects to my own
implementation.

However, since FAT doesn't have access controls, I will have to spoof .EXE and
.COM files as executables. Whatever DJGPP does will work fine.

Someone has in fact tried to do this exact thing, although I don't know the
specifics, and I intend to go further and support multithreading with the
clone call.

## Booting the kernel

On x86 I will assume the existence of DOS. I can make V86 calls easily due to
the address space assumptions.

I need the servers to be loaded as part of the OS in some kind of really basic
"ramdisk" that has all the components.

The OS cannot conveivably do anything without the servers. It will only have
the ability to load them.

Since I do not want to reconfigure the bootloader, I can actually make a
separate program for this and use environment variables to convey load
addresses.

The critical problem is that I cannot reuse the code that does it, and the
servers will be relocatable ELF files.

They have to be or they can't access user libraries (the whole point of this).

The alternative is to have a boot environment that provides file access but it
TERMINATED when the rest of the OS takes over. This is probably the right
approach.

## Developing drivers

IO will require explicit IOPL elevation which can be done at the server level
or the server can request it.

However, it should not mean that much for testing in an emulator.

As I have said earlier, developing drivers will be accompanied by writing
documentation for OS/90 specifics and also to detail how the device in
question works. It should be a complete reference for everything that needs to
be implemented.

I will be migrating some of the older files.

The C library will be split into two modules:
- C runtime (anything that requires an OS)
- C library (freestanding library functions)

Servers will be like drivers.

> Should I use that name

Server implies that they are daemons that run in the background. OS/90 will
NEVER do anything like this. It is better to think of servers as resident
system extensions. I may use the extension .SE

```
CONSOLE.SE
ATA.SE
PCI.SE
FDC.SE
FAT-FS.SE
VDM.SE
```

> The signal mechanism?

Yes, general events with string messages should be retained. I don't need to
develop a power management subsystem that every driver needs to know about to
have basic laptop lid shut support.

The original design came from my interpretation of APM. To support events like
that or even theoretical ACPI events, an abstract interface can send these
messages.

There is no single correct way to handle "battery low" or "CPU temp high",
they are purely advisory and to maintain simplicity.

On the other hand, there will be events necessary for the servers to work
correctly.

OS/90 microkernel operation will closely resemble AmigaOS because it will not
be designed for watertight security or principle of least privilege. Instead,
the goal is to have resistance to bugs and make the OS smaller, lighter, less
duplicated ("cleaner" code), and in some cases MORE efficient.

For example, console IO and filesystem cache hits have zero mode switching
overhead (in theory). It adds up to several thousands of clocks every second
that are potentially saved, which cancels most of the losses.

## Memory manager

Making the MM a server greatly complicates the loading of servers.

I can do what AmigaOS did and run the kernel in ring-3 most of the time but
explicitly escalate with a system call.

This allows implementing MM in the kernel.

However, if the goal is performance, that is NOT the way to do it. I would
have to change the page directory entry and possibly refresh the TLB just to
enter the kernel in ring-3.

invlpg exists but it is 486-only and privileged.

If the accessed bit on the PD mapping the kernel is zero, then I have to reset
the TLB, and I do mean all of it. There isn't another way.

Doing MM in the kernel is only to make ELF loading easier. In theory though, I
can optimize for memory use and simply have a fixed size buffer or at the very
least, purely stack-based memory allocation.

Memory can be freed out of stack order in the kernel but it does not reclaim
it for use later.

ELF is complicated but it is also very well documented and follows good design
principles.

To avoid errors, I will likely write the loader in a procedural style with
minimal retained state and use a reasonably large fixed buffer for basic
caching. For example, to get the LMA/VMA of a section, I will have a function
that does it. To read a section's contents, I will probably do it in blocks
(but allow getting its size of course).

ELF is section-based, but it does have a program information region that may
have some other offsets, primarily for things like dynamic linking.

My headers will be based on the existing ones BUT I will use my own naming and
types.

## Portability

I have made the decision to let go of portability. Only i386 will be
supported.

## Shared libraries

Why not use PE as the output format instead? It is probably simpler.

Not really. It is kind of the same thing, but with less OS-specific elements.
It has data directories, for example.

I don't need the stub though, since running it from DOS can be made to work.

ELF is probably the best option.

Dynamic libraries are built by passing `-shared` to the compiler. OS/90 will
not rely on the compiler driver for more than building object files. Compiling
directly to a library or executable cannot yet happen.

Build scripts that rely on globs to build executables or anything like that
will probably not work, unless I perform significant modifications to the GCC
installation or add a custom target.

I can change things like predefines if needed. Really, the target triple
should not matter.

The advantage of GCC is that visibility is built in and does not require
extremely new extensions. (wait, does GCC 2.7.2.1 have visibility?).

If it doesn't, there isn't really a reason to use ELF, or at the very least,
to even bother supporting the SysV extensions.

It appears that GCC didn't have ELF visibility in even 2.95, which is from
2000 or so. I don't know about dllexport but the semantics could have
differed.

In this case, I can consider using go32 format for very old versions before
the target was deprecated, and the DJGPP GCC fork otherwise.

Whatever the arguments passed to GCC are doesn't matter that much. It is
ultimately the specs file that decides what they translate to under the hood.

Anyway, back to executable formats...

## ELF

ELF is supported by nearly all GCC versions worth using. In fact, ELF predates
Linux.

So a better idea is to have explicit export tables that use binary search, and
remove any symbols with the strip command (I can go build it too since it's
simple enough).

I do not need any of the SysV extensions since the compiler will never be able
to generate a shared library without significant modifications, or a spec file
that does the actual compile and link commands.

The linker may or may not generate .hash and .dynamic. I suppose it can avoid
them.

The only problem is runtime linking errors, but it isn't anything that bad,
and this type of error is caught before anything executes (load error).
Compile time protection doesn't mean much if the DLL version changes.

The idea of linking against a dynamic library won't exist because it serves no
purpose in OS/90. There will be no versioning. Anything in a DLL will be
permanently ABI-stable, forever. The only requirement is of course knowing to
use that DLL by name at load time, which will most likely be part of the build
process (i.e. a section).

The basic format of ELF minus the SysV extensions is not that hard to
understand. It is also widely supported by all modern toolchains.

Because SysV defines executables and dynamic libraries, OS/90 applications
will be object files with special options applied to them, produced with the
`-r` option so that they remain relocatable (that is, relocs are not applied).

I can sub arbitrary commands in specs if I need to, such as for sorting
symbols and other things. I would use an in-place solution for that so that
the file remains unchanged.

TLDR OS/90 executables will be ELF, but of course not all ELF files will work
on OS/90. `.dynamic`, `.interp`, and other features will either be ignored or
rejected outright because they don't conform with the OS/90 methods of doing
these things. Every OS basically works like that.

There will be a tool for sorting the symbol table. I will use a binary search
to find them.

## How does importing work?

There is the idea of a global namespace (not good) and perhaps one restricted
to the files being imported. That is a better idea.

This requires retained state. Library files need to have the relevant tables
made available to the system.

There will be no use of hash tables. Instead, a binary search will be perfomed
on the dense string data that is small enough to stay in memory.

# 22 September 2026

## How to compile existing code

First of all, anything that can change between versions should NOT be dynamic
at all. The idea of DLLs having different versions will not exist in OS/90.

The C library and the basic UI library will be stable. If they do change, all
programs that use it need to be recompiled, which is fine, but I would never
have more than one version of a system library.

Regardless, there should be no impediment for build systems that require
generating a DLL.

Compilers with visibility support will be able to take advantage of it.
Otherwise, every external symbol is exported by the DLL. We can do this by
reading the symbols using simple tools.

## Summary

I can construct a toolchain capable of compiling binaries correctly despite
abberations from SysV. In fact, I can use my AI agent access to generate the
specs since they don't count as code and are annoying to write.

However, I do need the OS/90-specific tools.

GCC does not seem to recognize specs files.

It isn't too important, TBH. I can construct a DJGPP version of GCC by
switching out default specs. This does require a new build with the
i386-elf-gcc target, which should be simple enough. DJGPP can be a
cross-compiler.

So I do not need a fully functioning compiler for cross-porting, since I can
provide the necessary environment and flags.

A spec file would be useful since it can be reused for other types of
toolchains, but it isn't strictly necessary.

## libgcc

There are only 2 or 3 files to compile. I can build them (after some review of
course) using my own includes. It does require float.h which I need to write.

## Changes to headers

stdlib.h needs refactoring. I also need to consider whether or not GCC will be
the only compiler supported.

### Compiler support

It needs to support SysV calling and data layout (including bit fields!) so it
is unlikely a non-GCC compiler will ever work, or even be worthwhile.

### Strictness

C99 functions should be allowed except if strict ANSI is selected as a
compile-time option, since it would cause builds to fail.

C99 functions generally use the same naming conventions and are unlikely to be
a problem. For example, `str*` and `mem*`.

## printf

I need to add float support, even if limited in accuracy.

Additonally, I need to expand the test suite to perhaps about a thousand. With
high-level AI access, it should be easier. I could also ask multiple models
and see what they come up with.

### The prompt

Can you generate a test suite for a ISO C99-compliant printf implementation?
My specific requests are the following:
- Each test case is expressed using a function-like invocation of `R()`, which
  has the format: `R(format_string, expected_output_string, ...)` where `...`
  are variadic arguments that would be passed to printf. Use only constant
  expressions, so no for loops or function calls.
    - Example: `R("%u",     "4294967295"            ,   UINT_MAX        );`
    - It is okay to assume that `int` is 32-bit, and `long long` to be 64-bit
- The tests are strictly on non-float format specifiers
- No POSIX , GNU, or Microsoft extensions should be tested
- Each test should be a composite test, meaning that they include several
  different types of formats. Additionally, they should test several orderings
  of flags and combinations of format specifiers so long as they are
  sanctioned by the standard.
- Be aware of non-portability and safety issues that could arise from passing
  the wrong sized arguments in expressions. The implementation and test suite
  must work in 32-bit and 64-bit systems.
- Expected outputs should not exceed 4000 bytes, since the buffer used for
  testing is about that size. A bound check exists in case my implementation
  is at fault.
- Include test for flags that override previous ones, provided that the C99
  standard allows it. If needed for clarity, explain in a short comment why
  that test exists and what required behavior it is testing.

Claude Opus 4.8 added 40 additional tests, although they should have the value
more than just 40, since they use multiple format specifiers.

## Failed test

```
R("[%u][%o][%x][%X][%#o][%#x][%#X]",
    "[4294967295][37777777777][ffffffff][FFFFFFFF][037777777777][0xffffffff][0XFFFFFFFF]",
    UINT_MAX, UINT_MAX, UINT_MAX, UINT_MAX,
    0u, UINT_MAX, UINT_MAX);
```

This didn't pass. For some reason the fifth one is printed as `0F` which makes
no sense. It should be 037777777777.

Why though? Is this some kind of memory corruption?

Wait, why is there a zero argument? Is that an error?

No, but Claude wrote the expect string wrong. Regardless, it is strange that
it printed 0F in the first place.

Regardless, it shouldn't be generating 0F. It makes no sense. I probably
passed something wrong to the converter, but F shouldn't even appear at all.

```
first_char = b_end;
```

This is probably the source of the problem. It used a character already
generated. In previous cases, it wasn't a problem due to randomness.

It will always generate one character and in this case, we do not actually
want to print anything. The correct way is to do:
```
first_char = b + SIZEOF_B;
```

first_char is there for backward conversions. With this way it will actually
report zero.

Also, the hash modifier overrides that behavior and it is not handled by
format_string.

> It is just implemented wrong, fix the logic!

As a general note, if I pass a test suite it is extremely unlikely to be
accidental.

## The converters

Why do they work the way they do? Why not use the do while method.

IDK I made a decision some long time ago for some reason. Basically, the idea
being to gracefully handle no characters printed when precision was zero.

That way, I don't need to add additional logic for it.

However, it is a code quality problem because it means I could return a
pointer that is invalid when zero is passed, making the function dangerous on
its own.

Additionally, the precision of 1 is already specified and doesn't do any harm
if we output a zero.

The integer converter is interesting because I got rid of the zero case. And
yes, integers are effected by precision=0. Hex and octal did not have this!

So I should switch to do/while.

Precision being zero should be handled as a special case.

`HND_*` can follow a discernable pattern that applies the right behavior.

Yeah, but octal is an exception to the rule.

It is actually faster to use a do-while, because there is only one condition
check that is part of the branch.

So instead of:
```
TOP:
test eax,eax
jz BREAK
...
jmp TOP
```

It is just the first two lines but at the end.

We still have to do a conditon check, but the code is smaller and is probably
more pipeline-sensitive.

Why do my conversion procedures return pointers, exactly? They could just as
easily return chars_gen. Perhaps it is because it technically costs more to do
it for each, but the cost is essentially negligible.

Mostly because it is easier to know where the first character is, and it is
natural for the compiler. It just leaves a register set to that, if it is
doing a good job, that is.

However, the do-while doesn't change the basic calculation done for chars_gen
and is a performance optimization.

## Problem with printf

Conversions with precision of zero convert no characters, but they still have
a prefix! This is handled per format, since they all have different ones.

glibc and macOS do the same thing.

So how do I fix this?

### Solution

This is only done for %i conversions. None of the others do it.

I should use the standard as a definitive guide instead of beating my head
against the test suite, but whatever works I guess.

### A very serious problem

I always had a suspicion that my integer parsing code was wrong. I checked the
test, it is written correctly and GCC passes it.

I will test the converter in isolation.

Changes were made to it, so it shouldn't be a huge surprise, but I need to be
very sure the digit peeling works correctly. It looks like an incorrect digit
split.

Yes, it is in fact wrong. But why?

It is wrong because the attempt at digit peeling doesn't actually produce a
correct 32-bit half.

The fast method does work, but the current code will lose data when casting to
unsigned int.

The correct method is to divide/mod by 1,000,000,000 (1 billion) and extract 9
digits, and then we peel the remaining ten by doing the same thing but the
operation costs a lot less.

The unfortunate part is the leading zero part, but it does not appear to be
wrong.

The top is also 8-bit now, so it can be computed using a cheaper division.

While it works now, the code generation is insanely bad. I need to focus on
changing it to mutation instead of assignment. That will generate better
machine code.

It has a total of 4 calls to libgcc as a stands which is totally brutal even
if technically a bit faster than calling it 18 times.

We should only need to call it once.

The worst part is dividing x for some reason. That shouldn't happen.

The method for extracting the last digit also requrires an additional very
slow libgcc call, but it sadly cannot be avoided.

If I have to work with 64-bit integers that is fine. What matters is ensuring
that results are less than 64 bits. That is key to avoiding libgcc calls.

# 23 September 2026

## printf passes testing

I may do more.

The integer converter is updated with common case optimizations, but not based
on splitting, and the loops are unrolled.

I don't know if it will actually be benefitial though. For 64-bit, it will
halve the time, basically, due to less libgcc calls.

With `-fomit-frame-pointer` it generates dense enough code proportionate to
what it does, and halves the total iterations.

On the 386 (and also due to compiler tuning) it is important to reduce the
number of iterations.

## C++

OS/90 unfortunately cannot use C++ at all, because C++ was completely changed
with the ISO standard. The ABI was not stable, for instance, the standard
library did not exist as it does now (e.g. `iostream.h`) and it maintained
almost zero source compatibility.

Newer compilers are also more strict so it is genuinely very hard to write C++
code that works correctly on ancient versions of C++ compilers. Stricter type
checking, the char literals, and other things are possible sources of issues,
since ISO C++ is quite different from CFront, which was defined wrt C.

# 24 September 2026

## What to work on next

I am changing the official assembler to JWasm.

However, I am not against using GAS. In terms of efficiency, it means I use
one assembler for everything. GNU AS also works with the C preprocessor and it
is possible to conditionally preprocess for C and assembly source, a technique
frequently used in the Linux kernel.

Everything has to be rewritten though.

The AT&T syntax is unfortunately mandatory, but it isn't that unusual. Inline
assembly will be 100% in the AT&T style.

It was the standard style for the m68k, although with some differences (hash
instead of dollar sign).

> I should make more use of key bindings to type less. I have one for
> includes. There should be one for C89 comments.

Cmd-I may be a better choice. The default is to open an agent prompt, which I
do not use.

## Does the kernel participate in dynamic linking?

The kernel has to call memcpy and string functions occasionally, and maybe
printf. So should it link with the C library?

Yes, but I need to find out how. There is code that could possibly fail in
ring-0.

Not really. It requires scheduling of mode transitions with the service stack.
But I suppose now the kernel can make system calls to itself.

This isn't necessary and makes the kernel harder to design. The kernel itself
will be a VERY simple component with no more than 5 files. It is there to
manage the handler stack, route interrupts, and schedule threads.

So it will not do any of that.

The userspace will be responsible for paged memory management. The kernel is
only responsible for:
- In this current thread, where does exception[v] go?
- In the current thread, where does IRQ#n go or handle entirely in kernel

Also, IRQs can be handled using the service stacxk, since I do not want to
forceably yield the thread to another one. If the ISR is in a system service,
then the userspace program can be compelled to call it.

Some interrupt handlers will be global and go to the same code for all
threads.

Does this make concurrency a problem?

> I should assert that physical IRQs should have only one thread handling
> them. Although, specific EOIs should handle them just fine.

It is not that simple though. There are system entries that should be handled
globally (using the same handler) and some that could conceivable go to a
thread.

Threads will not be schedulable entities though, which wasn't my original
intent.

## Changes to ctype.h

Codepage 437 will be the exec charset of OS/90.

Do old compilers support this?

Not at the source level. It is possible but may lead to strange behavior.

Old GCC does not have such options.

The C locale is explicitly defined in the C standard though, so even if it is
the execution character set, that does not mean ctype.h needs to casemap them
or anything like that. It would be non-standard behavior.

## The kernel

I should define the kernel and the state transitions.

### IRQ routing

IRQs are not technically schedulable entities in the current design. My idea
is to make them like signals, but this has the problem of unwanted latency. I
could work around this by increasing the length of the time slice but that is
expensive and requires recalculating a lot of information.

### Boot services

I can redirect interrupt requests to real mode of virtual 8086 mode so that
boot services work. I would prefer not to though, since it requires setting up
IDT entries. So I can go as far as to switch modes entirely when calling boot
services and keeping only the necessary interrupts enabled.

I will probably do this. In OS/90, interrupts are off unless they are used.
For boot services, they are what they were at startup. The existing boot code
written in Wasm already does this.

# 25 September 2026

I am very interested in AI-assisted test suite generation.

I tried to use IBM Granite 8B locally. The reasoning seemed to work very well,
but it took 770 seconds and produced only 5 tests. They look okay, but it
isn't really sufficient. I think if I write a proper loop I can maximize the
context that it can use.

I gave it a copy of the fprintf specification, in fact. I will definetely
continue trying that for other C library functions.

If I use a loop based method to perform both reasoning and also logging of
things that have already been done so that it does not repeat itself.

I can have it do something similar where it generates only five, but does so
explicitly.

One thing to improve is getting a better formatted copy of the C99 standard.
However, having it in the prompt is a good idea.

My current suite contains 141 tests with 30 of them being AI-generated. I
would consider them comprehensive.

## Naming of files

Is it necessary to write files in stricly FAT names?

OS/90 cannot be compiled without GCC, which requires long file names. The
programs DJGPP generates do not, but GCC does.

So limitations for the sake of reading OS/90 source code but not being able to
compile it isn't reasonable.

However, OS/90 itself will not require VFAT long name support.

IDK about that. The advantage is that it is faster, but the OS still has to
preserve case or make the decision to capitalize if they are all lower. The
FAT spec does not decide this.

The 32-bit FAT driver will handle long names out of necessity, since it will
be a basic requirement of self-hosting.

## Does freestanding matter at all?

Really it does not. They all go in the same object file. Some have external
dependencies and some do not. If they do, there could potentially be problems.
These can be resolved by conditionally excluding hosted functions in header
files, making such errors impossible.

Functions are either hosted or not. However, even if hosted, they can still
work in a freestanding environment (in theory) if the symbols are provided.

The DLL will be build as a single relocatable object. The static library will
be an archive of independent object files. If headers are written correctly,
definitions for freestanding parts of the library will work fine, and there
will be no possibility of undefined symbols, which should be the only case of
errors.

> This means the naming of symbols must be correct. They cannot have
> convenient underscores, unless I use a macro, of course.

There will be three versions of the library:
- Archive with no float support
- Archive with float support
- Relocatable DLL

## Support for Linux?

This would require extended ELF support unless I perhaps use an existing
dynamic linker program (possible), or it can behave more like Cygwin.

If I try to do the Cygwin approach, I can simulate a Linux environment very
closely, but the toolchain that generates Linux executables needs to be
slightly altered for OS/90 compatibility.

That, or go the WSL route and simulate the userspace entirely.

TBH I would prefer not to. If someone else does this, I would definetely
collaborate. It won't be part of the main OS because it will have high system
requirements and code from other people.

## Why the changes?

Microkernel was something I only briefly considered. I also wanted to use the
dosmmgr memory mappings and have maximum DOS driver compatibility.

I do not have to give up on the idea of a microkernel, since it is actually
very compatible with my current design choices.

# 26 September 2026

So what should I do?

## Drivers

There are many DOS drivers out there, and having OS/90 be compatible with a
large number of them is a good idea. The full DOS VM model still allows driver
compatibility through manual hardware reservation.

However, supporting DOS drivers is not perfect and there are drivers that
simply will never work, ever. Anything that uses PCI DMA is suspect, for
instance.

The APIs that access the hardware can also fail in a multitasking environment.

This problem is contained if VMs are used. The hardware is either virtualized
entirely or monitored. The issue is that regular OS/90 programs cannot take
advantage of DOS software because they use a different address space. It
certainly is not transparent.

EXE and COM programs also have to execute in one single VM, preferably a
"main" VM. They are not technically prevented from running concurrently, but a
problematic limitation is the conventional memory size.

However, the CM size isn't that harsh because the conventional memory will be
completely free.

I could optionally have only one single DOS VM and use instancing. The old
copy of DOS and any TSRs can then be expunged and replaced be a completely new
VM.

There is also the ability to link conventional memory with UMBs which I have
explored before, and I knwo the interfaces used to make this work.

However, this doesn't scale. I do not know for sure, but some people may want
to run many concurrent DOS programs. Conventional memory is very limited and
can become a hard limit.

So I think this is the solution:
- Multiple VMs
- A 16-bit EXE or COM can execute in any VM asynchronously. I can have
  something like PIF files to decide the target VM.
- Supporting pipes can be done using the AmigaOS method, which is to use a
  different filesystem or namespace. This means the input and output ends can
  be opened through the path itself.

> Review piping

How would I pipe the output of a DOS program to an OS/90 native program if
they do not share the same idea of handles?

A DOS thread can have the ends of the pipe opened through the path and mapped
to a handle.

This possibly requires some management of the JFT, which I intended to be
global. Or I can limit OS/90 to 256 handles.

Actually, no. OS/90 will follow some principles:
- No path length limits
- No open files limits
- Something about environment variables

Context and environment are impossible to eliminate. I dislike environment
variables and their influence over build systems, automation scripts, and
other software. The rationale is similar to that of functional programming
proponents.

OS/90 will support such a concept out of necessity, but I will incorporate
improvements into the shell to contain some of the problems with env vars.

# 27 September 2026

The DOS environment is interesting to think about because it cannot connect
directly to the actual environment. However, there is essentially no need to.
The DOS VM is basically one step above a docker container, and has access to
the host filesystem.

I said earlier that I would use a more geographic method of addressing
drivers. This will likely persist, but I can go further.

```
pci:ata0a:/autoexec.bat
```

The idea being that changes to the hardware will not impact the drive letter
assignments, which are just aliases for the geographical ones.

I could go futher and add PCI addressing here, but it may not be necessary.

Users don't always need to know or care about the exact interface used for the
drive. Perhaps the bus being used isn't that important either, unless I go
further and have it represent the system. This becomes a challenge with
non-PnP hardware.

The simpler method is:
```
ata-0a:/
```

Again, users do not NEED to know this information all the time. Drive letters
can remain, either as the sole method of file addressing or as the backend
method that works when the system has many partitions.

## Filesystem

OS/90 will now be developed in reverse. By that, I mean that I have to do all
the things I wanted to do later almost immediately. One of such things is the
FAT driver, which will also have to correctly support LFN.

LFN requires UCS-2/cp437 transcoding. The character set of DOS names is
generally codepage 437 or a restricted form of ASCII.

Additionally, there is the generation of short names, but this is technically
a system-specific feature. IDK if any UNIX systems actually use the short
name.

The problem with the short name is that the aliasing can handle no more than
10 possibilities.

It seems that the method of handling it is actually not standard at all.
Windows NT had different rules than Windows 9x and ME. NT actually used
hashing as part of the name.

The tilde and number are non-deterministic in nature since moving the file can
affect its position and whatnot. Systems like UNIX will not even use the short
name ever, but DOS is obviously forced to by the API limitations.

To summarize, I actually have many options for resolving collisions.

In fact, for DOS APIs it really shouldn't matter what convention is used, so
long as the files are essentially unique and at least vaguely readable, and
conforming to the API.

However, it is very easy to make mistakes. The worst part about short names is
the ordinal number, which means I may need to iterate through directories to
make it work.

Creating a new file requires knowing if that file exists in the directory, so
this isn't really a big deal. However, if the ordinals get too high we may be
forced to iterate more than necessary.

An alternative method could be to store an actually file serial number, and by
that I mean the cluster!

11 bytes is more than enough to store this information, which only requires 28
bits on FAT-32.

The file serial number, or cluster index, is totally unique for the file's
entire lifetime since FAT has no hard links. Consequently, I can use it
directly in the name using perhaps a base-n encoding.

Base 36 encoding means 4FTI4F is the highest number.

The only issue with this is LFNDOS will obviously not conform, but
technically, it is OS-specific and not actually in the standard.

While it is okay to use an alternative algorithm, there will still be existing
file names that will use the tilde method. It is problematic when files are
renamed and it can cause the LFN appendage to become invalid.

The LFN API will simply ignore the old name.

The cluster can technically change, which is not propagated in cases of
defragmentation. That means the cluster ID isn't really reliable.

It is better to follow the Microsoft algorithm, which is in the documentation.

Also, remember that LFN chains can be broken if old software changes the name.

Not necessarily. The long name always remains and must always be accessible
with the short API.

## Filesystem and caching

I am planning on using a directory tree cache that maps hashed full paths to
clusters and perhaps uses LRU caching.

LRU is considered the best method, but there are also LRU-like approaches that
only approximate it.

Memory use would also be totally determinate too, and preallocated.

It is important to consider set placement though. I considered using
multi-level hash. 4 bytes of CRC can be used to hash each subsequent
directory. After that, the basename, regardless of how it is stored (LFN or
short).

Compiling large programs will depend heavily on the dircache.

Does this mean I will have caches within caches?

Perhaps. However, I don't know if this does any good.

I think they call this a multicolumn cache. However, 4 may be a little too
much if I go through the calculations, or it may only be adative for specific
situations.

It is critical to use LRU for the higher "columns" because of the necessary
invalidation or future overwrite of the other columns.

I wouldn't invalidate anything though. It is just a way to reduce the
collisions.

Yes, but I do need to have the ability to invalidate entries when they change.
It will be a strictly writeback cache for safety reasons.

That means if a column is suddenly associated with a different directory, then
subsequent entries may require invalidation.

I do not want directories with many subdirectories that are iterated over
(such as in build systems) to be slow.

I should also mention that resolving a path will be done by checking .. which
could also be in the cache.

Here is an idea:
```
The hash:
[first-dir][second-dir][basename]
```

The first-dir can use single sets and there don't have to be many of them.
However, collisions will require replacement.

I am still not convinced that other levels have to be flushed in this event.
To break ties definitively, I can always look back with .. and get the true
cluster, but this is possibly dangerous while modifying the cache.

A better way to explain it is that it still has the idea of a tag but the
index is broken up in some way. Using an 8-bit value for these is impossible,
but a degree of hashing can be used.

So long as the complete hash looks up correctly there is no issue.

I got it wrong though. The basenames should never be cached, because that is a
waste of space in the dircache.

Caching directory contents is another topic, and there is no reason to make
them part of this cache.

Directories themselves will be cached as part of the general filesystem, and
requests to enumerate directory entries (including by patterns) could be
queued to prevent extra iteration.

Optimizing path lookups is very important. Linux has a subsystem for that
purpose.

I can also have separate caches for file contents and directory contents. The
same amount of cache can be used more efficiently for mixed directory and file
IO workloads.

Also, the hashing method is primarily to reduce the number of possibilities,
but it does not disambiguate prefixes or anything.

> I could alternatively use a node graph with hashes for fast comparison. Thus
> it acts as a highly dense fully-associative cache. The only issue becomes
> keeping it up to date and evicting entries. Evictions would need to happen
> when the cache is filled up.

However, a node graph would possibly require heavy iteration and makes
replacement policy harder to maintain, even if it technically is denser. It
also requires disjoint memory allocations. Probably best to avoid for caching.

I could even use an AVL tree.

However, hash tables use a more predictable amount of memory, so I have to do
that.

The overall solution is:
- Caching for the directory tree using .. + basename hash or start with first
    - Or use the entire path including the dir basename
- dentcache
    - Similar to file sector cache but only for directory contents
    - Sectors no longer in use are purged without writeback
- file sector cache
    - 8 way set-associative
    - LFU instead of LRU
    - Requires 16K of memory to operate
    - No hashing used
    - Supports write caching

Directory lookups will still be iterative. Time will tell if that is a
bottleneck. However, many uses of directories are essenitally iterative.

The FAT driver will have features to maximize contiguous space allocation for
operations such as extension to minimize seeks, but I don't plan anything
like on-the-fly defragmentation.

The objective is always to avoid seeking.

## Even older GCC version

I found GCC 2.6.3 for DJGPP. It is good to have for archival purposes, but I
doubt it will be a good idea to use it.

I do, however, want to know for sure how old the compiler can be.

1.37 was the first DJGPP compiler version. It is the first that OS/90 could
possibly self-host on.

OS/90 is moving away from superfluous use of attributes and other extensions.
printf for example uses only variable length arrays and `__PTRDIFF_TYPE__`
which were there for a long time (in practice it is always long, and we assume
that for size).

GCC 1.37 would be interesting to try.

Sure, but it may not have ELF support.

# 28 September 2026

I have to backport some some code from config.sub and config.

Back then there wasn't any config.guess and it seems to have been integrated
with the main one.

## Old GCC

These versions of GCC are non-functional on 64-bit systems because they do
unsafe pointer casting which results from the K&R style declarations.

For example, the xmalloc/xrealloc functions cast the result of malloc (I
believe itself implicitly declared) to an `int` which truncates the pointer.

Wait, maybe that was the problem the whole time?

IDK, but the code is very old and not designed for 64-bit systems.

If I can find a 1.37 or 1.40 DJGPP version that would be very nice. I may
actually have to ask Delorie himself since I have not found anything yet.

The value of getting that to work is that OS/90 can compile on the oldest
possible computer that could ever run it, with hardware that would be
available at that time. The reduction of dependence on extensions will make
this more achievable.

ChatGPT actually found it on the internet. Version 1.39.

Go32 at this time was not VCPI or DPMI compliant, so it could probably not run
under Windows or OS/90 either, unless I hook into the runtime (feasible).

I did get it working.

For context Delorie made the first version on an i386 PC at 16 mhz. So that
explains why I am doing this experiment.

## The microkernel will stay

Whatever I do, the microkernel WILL STAY. It eliminates code duplication.

I have considered going back to multitasking DOS...

Really it is all the same.

# 29 September 2026

## GCC 1.39

This version was released in January of 1991.

It does not support most modern builtins although it may do some inlining.

## Local IDT

Doing this allows calls to INT 31H and other PM APIs to be low-cost and
require no mode switching. The cost is requiring the IDT to be change, which
is a 10 clock overhead on the 386.

## AI-generated test suites

I am 100% all-in on AI-generated test suites. OS/90 is AI-free as far as
implementations go, but test cases for portable code ensure quality and
correctness without causing AI-generated "thoughts" to enter the code itself.

I should find a way to generate a python script that iteratively performs the
generation. IBM Granite 8B unfortunately loops way too much, even though the
five tests it generated were correct. As it was reasoning, it generated very
much correct results.

My idea is to tell it to build 5 at a time and list the things it did so that
the next iteration knows to try something else.

That ensures diversity of test coverage while not wasting too many reasoning
tokens.

Ollama will already have it self-reason, which is fine. I will tell the LLM
that it is being "looped" and that its task should not be overthought once
justified by the standard and reviewed for general correctness.

Too much reasoning will overload the context and possibly cause it to lose
track of the standard, which is not desireable.

# 30 September 2026

> Did LL exist in old compilers?

Yes. 1.39 had long long and literals too.

I am testing printf for GCC 1.39 but it appears that the header files are
broken. Defines such as CHAR_MAX are totally missing. The version of limits.h
was written by Delorie.

Okay, I copied my own version.

1.39 has a strange behavior where it asserts that the buffer is null that
2.7.2 does not have. The latter passed all 133 tests.

I have to conclude it is a compiler bug. Would be interesting to see if 1.4
(the version Linux 0.01 used) but I am not aware of any copies of it existing.

Disabling assertions reveals that it is in fact not the header at fault.

I am convinced this was a miscompile because the code was completely unchanged
when tested on 2.7.2.1.

## Next steps

I need to finish the testing system for the strtol implementation. I will need
it to parse integers in my shell, and it is flexible for different maximum
sizes too (including non-2^n).

Is it off by one?

It is. It will work for unsigned, but not for signed.

The problem is with the idea of a magnitude, which doesn't apply with signed
values.

I have to pass a flag indicating that the conversion is signed because of the
off by one issue.

The return value is dependent on the minus sign. The overflow bound is
dependent on whether the value is signed or not.

For unsigned it is a simple unary minus. For signed it needs to trigger
underflow behavior, which means returning a negative result (-1 essentially).

I could actually write separate versions of `strto*` functions and use a
helper function to do the initial processing. It leads to faster code too.

Not for long and long long though, but signedness. That avoids passing more
arguments.

I wonder if strength reduction can be used here. The compiler will generate a
32:32 multiply instruction, but I could find a way to replace it with
something else.

If I assume well-defined multiply behavior (not actually allowed even in GCC
though) it is possible to perform the necessary overflow checking
operations...

Just add an "is it signed" flag, and perform the necessary checks.

## Makefile dependency tracking

Creating dozens of small files, especially for the C library code, is very
inefficient. It is better to run `gcc -M *.c > $(BUILD)/deps` or something
like that, because while it does require reading every file and regenerating
it when new things are added (how do we do that), it avoids creating small
files that fragment the disk space and require slow allocation of their
extents repeatedly.

That is on creation. Once they exist, their space is basically set though, but
reading them separately is wasteful when they can be included with one single
file IO, even on a new system with an SSD.

I do have to handle adding new files though. This may require depending on a
directory, but I am not sure if that works.

Dependencies only need to be regenerated if... any file changes?

Not necessarily. They can actually be patched in to the current dependencies,
although I am not quite sure how it would work.

Generating the dependencies is not very fast. I would rather commit the
entries to an updatable database. This has its own downsides though.

The worst part is handling new files though.

I will use the normal method.

Object files and build artifacts will go in the 99-bld directory.

## Installing the files

This may be the way I test my future FAT driver. In fact, this allows building
image media and distributing it on the internet or flashing it to a floppy
disk, and a perfectly orthogonal build process.

It also tests the caching capabilities. However, it requires a library
structure. Not hard anymore since userspace is fully accessible to the disk
driver!

> Not just a test, but a benchmark too. Use a macro for the current drive?

## Test case python script

The idea is basically:
- Model reads a text copy of the entire fprintf specification (I should
  convert it to markdown to save context)
- It is asked to generate one or maybe a few test cases and NOT overthink it,
  and follow the constraints, and it is told that it is being "looped"
- The response has a section with the test case in the desired format and
  another with the completed results.

So far it generated this:
```c
// Test 1: + flag with 0 width and # for x; checks sign shown (+) and zero-padding for signed/unsigned
R("%+05d %04u %#x", "+00123", 123, 45, 26);

// Test 2: - flag with 0 width; checks left-alignment with trailing zero-padding
R("%-05d %04u", "12300", 123, 45);

// Test 3: # flag for o and x; checks leading '0' for o and "0x" prefix for x
R("%#o %#x", "01 0x1a", 1, 26);

// Test 4: + and space flags for signed; checks explicit '+' vs leading space for positive
R("%+d % d", "+5  5", 5, 5);

// Test 5: # with width 0; checks zero-padding for d and u when # present
R("%#05d %#04u", "007", 7, 23);
```

It did not output the "Progress Summary" section in markdown, although the
contents seem okay.

# 2 October 2026

## The C library

Names need to be as expected in ELF for the C library to work.

Actually, I have some plans with libraries.

First of all, dynamic and static linking should not make a difference. I can
override the builtin and GCC lets me and it calls that instead.

```c
char* __asm__("__libc_strchr") strchr(const char* str, int c);
```

clib can either be a static library (in which case it doesn't matter that we
are doing this).

In library sources, I need to ensure consistent naming is used. I do not want
object files to be different between static and dynamic builds.

So I will do this:
```
void __asm__("__libc_my_stdlib_fn"
my_stdlib_fn()
{
    ...
}
```

I know musl does the leetcode method of writing the function implementations
exactly as they are declared in the headers, but OS/90 has different
requirements and the ABI is not the same.

## License

I should switch to SPDX identifiers. They are used by Linux and BSD, and
reduce the file size of the license.

Every source file will be BSD-3 licensed.

It still needs the copyright notice, SPDX only replaces the license header.

## Line wrap

I should switch to 78 column line wrap but with new lines. This is because
many text editors are optimized for short lines.

## ELF section align

It should be possible to force alignment of sections within the file. This
increases the size, but if combined with defragmentation it probably increases
the speed of executing files, and it also allows for easier loading (whole
file is in memory).

The method seems to be the ALIGN directive.

Yes, it does work, and I confirmed it.

I need to find the newest version of binutils that does section alignment and
write a reproduceable linker script that always works.

I could also modify bfd, since I have already done so before.

Aligning the dot technically means it is aligning within the section space or
something.

The ELF subset may not be the worst idea. I can write a program that parses
ELF files, although I would rather rely on the linker whenever possible.

What I found could technically be a bug or oversight of some kind that was
later corrected, since neither block or align did anything about align.

So what I was saying is that changing the location counter is that everything
can be thought of as being local to the "section space" but I don't think the
spec says anything about this being guaranteed. They are not even guaranteed
to be in order in the file either.

Bu the LC has to mean something

## Better idea

I should bring back OXF with an updated design. It should use its own special
conversion program.

For it to work I need to ensure a few things:
- Least strictly aligned contents must be at the start
    - Header
    - Sections
    - Relocation lists
- Relocations must use optimizations to avoid repeated symbol lookups
- Sorted symbol table strings with pascal encoding and padding
    - Hash tables aren't a bad idea either though. I can see why SysV uses
      them.
- MZ header

I am also planning on a compression algorithm which I might make proprietary and certainly not a requirement.

This will be linked as a library for encoding and/or decoding, and compiled separately from the source tree, of course.

TLDR: I need to write my own tools for executables.

> Note: I can use a string literal in GAS for symbol names to add things like this: `libc:memcpy` or something.
> Not really though! Implicit declarations remain an issue. I know modern versions deprecate this, but people can still define the prototype.
> So yeah, I don't really have options for namespaces.

I cannot really do anything about that. So instead, the `__asm__` name should be what is expected normally by the ABI. Importing will include one combined namespace.

## OXF design

OXF will have optimized relocations. I do not believe rels such as 8 or 16 are ever used.

They don't actually exist though. Did I confuse them last time I read the reference?

In OS/90 there will be only 2 because there won't be any PIE. That generates extremely bloated and slow code and isn't worth it at all. R_386_32 and R_386_PC32 are the only ones that matter, and not all of them have an addend (something ELF takes advantage of and I will too).

Relocations in ELF are like this:
```
typedef struct {
        Elf32_Addr      r_offset;
        Elf32_Word      r_info;
} Elf32_Rel;

typedef struct {
        Elf32_Addr      r_offset;
        Elf32_Word      r_info;
        Elf32_Sword     r_addend;
} Elf32_Rela;
```

However, the worst part is that repeated uses of an external imported symbol require frequent lookups, which isn't very fast. Caching exists but uses more memory and takes time to warm up.

My idea was to group each symbol so that they can be relocated as a group with one external lookup.

Alternatively, I can use a hash table like in SysV to make lookups roughly O(1) but that has complications of its own.

O(1) does not mean cheap and it complicates the structure substantially. It is better to sort the symbols only.

Doing all this will require some elaborate data structures that are difficult to implement in C. What other language can I use?

What if I write it in Rust (still easier in fact, even for me) and convert the ELF file into OXF, and emulate all the `int 80h` calls? At least the ones that are important. I just need it to only use static libraries.

The only problem is it requires either an untrusted binary or getting LLVM to somehow compile under DJGPP, which may not actually be impossible if used as a cross-compiler. It will use significant resources though.

I cannot use C++ because ISO C++99 is not available and would require using a very new version.

Is there some convenient language capable of all this?

# 3 October 2026

What was I even talking about?

I shouldn't use a worse tool for the task. At best I need to group the relocations by the info field, which is done by sorting with `qsort`.

For now I should concentrate on the specification before I write anything.

## ELF relocations

```
#define ELF32_R_SYM(info)             ((info)>>8)
#define ELF32_R_TYPE(info)            ((unsigned char)(info))
```

ELF relocations look like this. The info field is the greatest challenge because the symbol index is 3 bytes and I have 8 bits left. However, this field contains the entire type.

Because there are only 2 relocation types, maybe 3 or 4 if I include some other ones, I can save space.

> Will there actually be addends in the final relocatable?

They could always exist.

Perhaps, but the assembler won't generate addend relocations unless it needs them.

The assembler has the right to do it. Applying offsets to a symbol is one example. Usually the assembler places zeroes.

Not really. But then, I guess it can do what it wants.

ChatGPT says that doing certain offsets may cause a rela to be emitted.

I really am not convinced. I used that example and it did not do anything. x86-64 makes use of rela but it supports RIP-relative addressing.

I will find a 32-bit ELF object, executable, or library and see what relocations are used.

.rela might make sense for GOT/PLT but I have no plans to implement that.

Anyway, I will look for a Linux ELF file out there that does what I am talking about. I can't use an Alpine Linux rootfs since all of them are PIE.

Executables usually have no relocations and run at fixed offsets. Libraries will be more interesting to look at.

I may log into my old laptop and compile a library like GMP or something.

libc.so.6 on my other laptop uses .rel.dyn which is to allow it to have a base load address. However, it is implicit anyway in this context.

I found zero rela sections in libc.a though. There were of course references to the GOT for PIC support.

So I am convinced that relocatable ELF files will not need any .rela sections at all.

# 6 October 2026

## rela section

It 100% is never emitted. In fact, DJGPP COFF does not even use anything like it.

I will have to reject rela sections, since there has to be something very wrong going on for them to appear.

## Plan for oxfutil

Section headers come before sections.

I am thinking now, is there a particular reason to not just put the header as part of ending padding bytes of the file?

I should clarify, there is no need to make the sections totally 4096-byte granular or anything. This is wasteful and requires reading sectors that are filled with zeroes.

So I should support byte granularity but page alignment.

My original idea for a simplified executable format was to actually put the header at the end of the file, where space that would normally by padded by zeroes or just not used.

I can put section entries there though. But alignment becomes a problem and I waste several kilobytes.

I mean, they will be wasted no matter what. A section entry is 9 bytes followed by a string.

A typical file:
```
.text
.data
.rodata
.rel.text
.rel.data
.rel.rodata
.bss (...how do I deal with this?)
```

Subsections will be merged.

That is 50 + 7 * 9 = 113 bytes. Section headers are practically irrelevant to the final size.

.bss isn't in the file, but it can obviously be referenced. I need to know where it is and allocate space for it, with zero fill. Not too difficult.

Anyway, the location of the section headers is rather irrelevant.

Not necessarily. But I see it as desireable to maximally utilize what we lose from alignment.

The compression algorithm will be unintrusive. It is just different data in the section.

> I would like to work on it, but it is a bit difficult and requires dynamic arrays, hash tables, and other structures. However, compression only ever happens on release build most of the time and is optional, so I can use whatever language. Scheme or clisp work fine.

I won't document the compression algorithm because I intend to keep it proprietary. Thus it may actually be a better idea to write it in a compiled language so people can at least use it themselves.

I could also offer it as a live service. Or not.

It can also be written in absolutely any language, and it is not subject to the AI rules either.

I won't document it too much here though. However, the compression is something I think will be integral to making the executable format effective.

> Put the section headers after the file. Technically they can go anywhere. This makes it easy to generate.

# 7 October 2026

## Return to instancing

I am now thinking about a return to instancing and having one DOS.

It is possible with the microkernel design. Now things like DPMI are implemented with system calls. They can also use further DOS calls.

The scheduler still needs to instance the BDA. There simply is no other way. I have considered address space maipulation but it always has the often unintended consequence of instancing data that shouldn't be instanced.

Does it matter though? DOS won't be accessible from multiple threads. That is well-established. Therefore, we don't instance its massive stack regions.

However, if we did, would it do any harm? No.

The BDA is directly after the IVT. This could cause unintended instancing of the IO.SYS driver and its mutable state.

But does this actually do harm? Some state becomes invalid outside of DOS, and other state is always valid (i.e. current PSP, DTA, etc.).

The state inside the IO.SYS driver (which is after the BDA usually).

IO.SYS won't actually ever be used though. It will be trapped and controlled by OS/90.

Even if the BIOS uses flags in the BDA for drive motors, error codes, or whatever else, it already has exlusive access to the BDA instance because of the rules I have established (only one thread in elevated V86, basically).

## Continued

I will actually look at the BDA reference and see if anything there is explicitly retained state that is global. I did actually write an outline of things that would need to be copied but that is no longer the case.

Instancing will cover the entire real mode IVT and BDA (it won't necessarily allow for VME support).

This is the whole thing:
```
40:00	word	COM1 port address
40:02	word	COM2 port address
40:04	word	COM3 port address
40:06	word	COM4 port address
40:08	word	LPT1 port address
40:0A	word	LPT2 port address
40:0C	word	LPT3 port address
MEM 0000h:0400h - BIOS DATA AREA
MEM 0040h:000Eh - SEGMENT OF EXTENDED BIOS DATA SEGMENT (PS/2, newer BIOSes)
MEM 0040h:0010h - INSTALLED HARDWARE
MEM 0040h:0012h - Convertible - POST STATUS
MEM 0040h:0013h - BASE MEMORY SIZE IN KBYTES
MEM 0040h:003Eh - DISKETTE - RECALIBRATE STATUS
MEM 0040h:003Fh - DISKETTE - MOTOR STATUS
MEM 0040h:0040h - DISKETTE - MOTOR TURN-OFF TIMEOUT COUNT
MEM 0040h:0041h - DISKETTE - LAST OPERATION STATUS
MEM 0040h:0042h - DISK - FLOPPY/HARD DRIVE STATUS/COMMAND BYTES
MEM 0040h:0043h - DISK CONTROLLER STATUS REGISTER 1
MEM 0040h:0044h - DISK CONTROLLER STATUS REGISTER 2
MEM 0040h:0074h - FIXED DISK LAST OPERATION STATUS (except ESDI drives)
MEM 0040h:0075h - FIXED DISK - NUMBER OF FIXED DISK DRIVES
MEM 0040h:0076h - FIXED DISK - CONTROL BYTE {IBM documented only for XT}
MEM 0040h:0077h - FIXED DISK - I/O port offset {IBM documented only for XT}
MEM 0040h:0078h - PARALLEL DEVICE 1 TIME-OUT COUNTER
MEM 0040h:0079h - PARALLEL DEVICE 2 TIME-OUT COUNTER
MEM 0040h:007Ah - PARALLEL DEVICE 3 TIME-OUT COUNTER
MEM 0040h:007Bh - PARALLEL DEVICE 4 TIME-OUT COUNTER (pre-PS, PS Models 25,30)
MEM 0040h:007Ch - SERIAL DEVICE 1 TIMEOUT COUNTER
MEM 0040h:007Dh - SERIAL DEVICE 2 TIMEOUT COUNTER
MEM 0040h:007Eh - SERIAL DEVICE 3 TIMEOUT COUNTER
MEM 0040h:007Fh - SERIAL DEVICE 4 TIMEOUT COUNTER
MEM 0040h:008Bh - DISKETTE MEDIA CONTROL
MEM 0040h:008Ch - FIXED DISK - CONTROLLER STATUS [not XT]
MEM 0040h:008Dh - FIXED DISK - CONTROLLER ERROR STATUS [not XT]
MEM 0040h:008Eh - FIXED DISK - INTERRUPT CONTROL [not XT]
MEM 0040h:008Fh - DISKETTE CONTROLLER INFORMATION [not XT] {undocumented}
MEM 0040h:0090h - DISKETTE DRIVE 0 MEDIA STATE
MEM 0040h:0091h - DISKETTE DRIVE 1 MEDIA STATE
MEM 0040h:0092h - DISKETTE DRIVE 0 MEDIA STATE AT START OF OPERATION {undocumented}
MEM 0040h:0093h - DISKETTE DRIVE 1 MEDIA STATE AT START OF OPERATION {undocumented}
MEM 0040h:0094h - DISKETTE DRIVE 0 CURRENT TRACK NUMBER
MEM 0040h:0095h - DISKETTE DRIVE 1 CURRENT TRACK NUMBER
MEM 0040h:0098h - TIMER2 (AT, PS exc Mod 30) - PTR TO USER WAIT-COMPLETE FLAG
MEM 0040h:009Ch - TIMER2 (AT, PS exc Mod 30) - USER WAIT COUNT IN MICROSECONDS
MEM 0040h:00A0h - TIMER2 (AT, PS exc Mod 30) - WAIT ACTIVE FLAG
```

Many of them are:
- Immutable, not expected to change, not relied on to begin with
- Obsolete and only for PC or XT
- Explicitly instanced
- Temporarily used while the BIOS is running

However, I will write a full document on it justifying my position.

For converting assembly code to GAS: there are tools that do it. I would not use them like compilers, but only translate existing code.

Unfortunately old binutils has no intel syntax support and for simplicity I do not want to rely on three assemblers. No asm code in the kernel is preserved unless wrapped in inline asm. Inline assembly should also be the same syntax as the assembler.

GNU AS can also use the preprocessor which is good enough for macro purposes. It works well for Linux.

## Address space manipulation

I should see if it's possible to do this with the SDA. My current guess is that it does no harm, but I want to have a degree of certainty, if at all possible.

## Trapping IO.SYS

This is a lot harder than it looks.

Not really. The drivers it provides are implemented in the device chain. I could even write a program to verify this.

The devices include CLOCK$, CON, COM[1234], LPT in some versions,

> Why not add the signature data into .text itself? Then let the linker deal with it. This was the original plan, technically, but the MZ stub remains an issue.

How large is the stub? I doubt more than 64 bytes.

Emitting the relocation sections into the file is an option, but like I have said before, they are extremely inefficient by default and the linker script cannot do the necessary operations.

> Can I write the kernel in one file? That would be cool. It seems harder, and it kind of is, but it makes debugging easier.

## Monolithic kernel reconsidered

If the kernel is 64K and goes in the HMA, I would be wasting memory in a way. Maybe this is Dunning-Kruger, but I am confident that I can squeeze everything into that space.

Perhaps, but that just frees up the space to be used for other things explicitly, like thread blocks and whatnot.

The context is around 110 bytes. I can allocate a fairly large chunk of them.

Additionally, I can leave page frames there too. The MM will be implemented in ring-3 as usual.

If the whole HMA could be used it would map 63M, so I don't know if that is useful.

Threads can be stored because they are smaller.

That, or I can just make the memory available to MM regardless, and the address space remains fixed as usual.

So the monolithic kernel is NOT more efficient for memory use.

Can the kernel call userspace libraries directly? Can it call snprintf?

Not currently. It could but it would need relocations to do that.

So code duplication is still an issue. If my goal is to keep redundant functions like memset and memcpy out of the kernel, there would still be two copies.

Maybe, but I don't have to use all of them. The alternative is implementing a mini C library when I can just avoid that entirely and use only what is strictly needed for the kernel to work. Drivers can use all of them because they are just libraries.

So yes, microkernel is less duplicated.

It will hardly matter, but the kernel itself does not even need to have an snprintf implementation for logging in release builds. It will be linked with the C library and only use what it needs.

## Single file?

This is possible. An unoptimized debug build will probably be faster than doing multiple files. It highlights the simplicity of the kernel. I can have multiple header files but only one C file is really needed.

It will be one large file. I estimate about 10,000 lines.

Doing the assembly using inline asm is hard at first but makes debugging easier, while still being high performing and low-level.

# 8 October 2026

## Post and pre

The kernel can simulate an IRQ. This is something I have been thinking about.

OS/90 is returning to One DOS, but very little will change with the microkernel. The service stack idea predates the microkernel.

It is slightly more complicated now, but not that much more.

## The duplication argument

Technically it isn't that bad. The functions included would be anything from string.h and snprintf which together are... maybe 9K?

The problem is that I have to decide which ones are available, and I also cannot use call tables. That is, unless I statically link the freestanding library into every driver, which does make things worse.

Alternatively, I can have the kernel export symbols and rely on that for API calls.

It is strange that I cannot do anything without a userspace library for DPMI support.

That isn't the point though. The OS/90 kernel could support any userspace. DOS will be supported as one of them.

The MM being a server is also a bit contrived though. The benefits aren't really there either because of TLB flushing, and memory corruption could trash the pages and crash the system, unless I protect them and lose the theoretical advantage of doing everything with no mode transitions.

However, most IO will take much longer to perform the IO itself than to enter/exit, which is not even that slow on newer processors like the 486 and Pentium.

So the microkernel design is more of an aesthetic preference, and a different way of organizing the code.

However, switching back to DOS instancing may require changes.

Not necessarily. It is the same as having separate VMs.

I am not sure why I was so obsessed with a theoretical PCI device not working. OS/90 cannot use all drivers. The only fail cases would be a defrag tool which cannot work in a multitasking environment anyway, and format. If it accesses extended memory it is fine, since we presumably identity map it.

Anyway, what I am saying is that microkernel is an organizational structure, and it is not necessarily better or worse.

I think keeping the kernel simple is important, so even if I have limited ways of testing aspects of it without libraries, it is already known that a MK cannot do much without services anyway.

The kernel will be a scheduler and state/context transition manager basically, enough to run DOS VMs, but it will not actually know anything about DOS.

Almost zero efficiency will be lost this way.

The issue is the boot services. They cannot be called unless the scheduler is ready and DOS/DPMI support is active.

It technically doesn't have to be. Instancing and all that other stuff won't even matter, since there is nothing to synchronize or trap.

What? The risk is that IO will go directly to...

that is the point though. There won't be VDMA, but addresses will be totally physical anyway, because there will be only one VM, or thread.

It will just run everything normally. Calling INT starts the whole pushing to the stack process

## pre and post

There is a situation where we have to check the top of the stack (continuation).

I will continue this later.

## Is this a good idea?

Having the memory manager outside the kernel is something I am not really sure about. There is also virtual memory, which is quite complicated, but basically uses the idea of a system entry but with the specific requirement that we allocate no memory to perform swap, or demand paging can be used.

I will probably use demand paging. DPMI calls it that but it could be implement either way.

What this means is that pages can be moved to the pagefile and basically stay there.

I think the idea was that space would be allocated there when low on memory.

## Monolithic or Microkernel

The code duplication thing is not really that bad. The malloc implementation is quite simple and I doubt it even takes more than 1K on its own (I didn't finish it though).

Symbols should be used for the kernel, not call tables (since it would be monolithic).

Additionally, functions like memcpy and memset are small enough to embed in the kernel. They will be listed in the kernel export table.

> I am going back to monolithic, but I will have very large source files

## Interrupt handling

If I have an interrupt that goes to DOS or the BIOS, how is it handled? It cannot go to an arbitrary thread, it has to go to... not even an owner because it doesn't really have one.

If it goes to a DOS driver, there is no problem, it is already mapped in memory. If the program already is using it, a proxy thread may handle scheduling and yielding (yes it has to let go of all its time, not only 1 ms).

## Test cases and converting to C

I am thinking about converting all assembly code into C, not to make it platform independent, but to make it easier to test and perform assertions, while keeping the code optimal for release and debug builds. All code will be using inline asm.

Running tests will require a script that can run one for each module. I also will need to use a DJGPP compiler for them.

## License terms

I think I should use ISC instead. The three clauses and the part about endorsements really isn't necessary.

## Testing

Untested code is totally worthless. There are major mistakes with the memcpy, for example. Rewrite it.

memchr doesn't even have the correct prototype.

## Issue with macOS GCC 2.7.2

It does not convey parse errors correctly. Ignored attributes also fail.

Yes, attributes are actually nonfunctional. I do not need them as much, but it means there something wrong. I think the language grammar was generated wrong, but not wrong enough to prevent most programs without attributes from building.

> DO NOT DO THIS JUST USE NORMAL ASSEMBLY AND DONT WRITE TRASH UNTESTED CODE
> There are very few actual test cases to deal with anyway.

Anyway, the policy will be to use a modern version for normal code and for releases, and

This is a parsing issue, but it can imply that other parts are broken. If parse trees are generated wrong it can cause miscompilations.

## What do do about `string`

Rewriting in C with inline asm is a terrible idea. It is better to write test cases in a separate program.

The difficult part about these is that most cannot run natively because they are in assembly. Writing them in C would not help.

Tests won't even use the build directory since they use different defines and options, so just use dosbox to compile and run them instantaneously, and delete any leftovers.

Why is atoi written in C? I can use overlapping procedures for atol, and also, newer compilers generate quite terrible code for it.

atoi is defined wrt strtol which does not support NULL for nptr. That is UB and crashes on glibc, so my initial check is pointless.

Checking if it's a digit is also possible to inline.

There is no reason to actually use atoi though. Optimizing it is pointless because it has no error checking and using it is just a bad idea.

It just returns zero with no automatic way of checking.

# 9 October 2026

## Can I rename every symbol?

I am generating the final executable, so I can rename the symbols to what they should be when there are patterns like `_JQ*`.

Examples:
```
_JQprintf
_JQmalloc
```

This will basically never collide.

The re-linker can be written to do this automatically for DLLs and the archive.

What? It cannot actually be done for archives. Is there some other way to rename symbols? I know the strip command allows removing them with patterns.

I can use objcopy for this. IDK if it works on archives, but it probably does.

I can manually add underscores to the names (just underscores) and then remove the leading character using the objdump option for that. It is risky perhaps but no proper toolchain will define _memcpy even though it certainly is allowed to.

That makes the build process slower though.

The syntax limitations for the `__asm__` override means I have to use a very unnatural macro that also differs from assembly. I would rather not do this.

Also, I do not need to build the testing library all the time, only if I want to actually run tests.

## The idea

The source:
```
void _foobar(int a, int b)
{
  ...
}
```

Then `objcopy --remove-leading-char` runs on the archive, which I did test on DJGPP and it did work, as shown by `nm` output.

The resulting executable is then immediately useable.

So every public function must now start with an explicit underscore. OS/90 will not use automatic underscores and will follow ELF conventions.

That means DJGPP cannot be directly used.

No, it certainly can be, but the current tools are designed for ELF objects primarily.

I am not sure where DJGPP actually defines the underscoring. It could be a target configuration. I do not see it in the specs. Here is the file:
```
*asm:


*asm_final:


*cpp:
%{posix:-D_POSIX_SOURCE}

*cc1:


*cc1plus:


*endfile:


*link:


*link_command:
%{!c:%{!M:%{!MM:%{!E:%{!S:ld %l %X %{o*} %{A} %{d} %{e*} %{m} %{N} %{n} \
	%{r} %{s} %{t} %{u*} %{x} %{z}\
	%{!A:%{!nostartfiles:%{!nostdlib:%S}}} %{static:}\
	%{L*} %D %{T*} %o -Tdjgpp.djl\
	%{!nostdlib:-lgcc %L -lgcc %{!A:%E}}}}}}}
%{!c:%{!M:%{!MM:%{!E:%{!S:stubify %{v} %{o*:%*} %{!o*:a.out}}}}}}

*lib:
-lc

*startfile:
%{pg:gcrt0.o%s}%{!pg:%{p:mcrt0.o%s}%{!p:crt0.o%s}}

*switches_need_spaces:


*signed_char:
%{funsigned-char:-D__CHAR_UNSIGNED__}

*predefines:
-Dunix -Di386 -DGO32 -DMSDOS -DDJGPP=2 -DDJGPP_MINOR=1

*cross_compile:
0


```

There is no indication that it uses any options for it but I am honestly not sure what any of this means. Old GCC also had no support for compiler options to change it. I think it is target-specific, but 2.6 and onward adopted the target triple which does change how it may emit symbols, perhaps.

Or perhaps it was the target itself. Back then they often merged the host and the architecture, and then they changed it to triples.

DJGPP should be able to build for an OS/90 target if I decide to make one, or freestanding Linux. I can also hack an existing installation but it is usually better to use a proper prefix.

GCC usually goes to /usr/local/gcc or the target name is used.

Predefines like `__linux__` or `__unix__` are done with specs normally. The architecture can itnroduce defined like `__i386__` for example, but I don't control that, GCC does.

## GCC 2.7.2.1

DJGPP has ELF support but it is limitted.

## Alignment in executables

4096-byte alignment isn't actually that important. I do need to ensure that it is respected, but most sections do not need to have that much alignment.

Also, .text needs to be the last in order for compression to work.

# 10 October 2026

The memory manager will support advanced operations on pages.

By that, I mean arbitrarily mapping memory to the address space, making random pages inaccessible or disk-backed, etc.

Demand paging is a good idea to have mmaped files and "swap" using the same code.

## About executables

.text should be after .rodata for compression with both of them page aligned as a group. I think that is the most efficient way, and it allows them to be read-only as intended.

### Sections

a.out only had .text, .data, and .bss, and no other sections, and they had no names either. OS/90 doesn't technically need section headers. I can just output the sections generated by the compiler into one single section and then generate a very simple header structure, which can itself be part of the .text section. All with the linker script.

The only issue is the relocation table... except it isn't a problem at all, and shrinking it to the improved format can be done in-place.

I can do both. But I do not need the file itself to have so many sections. It is less efficient and not necessary.

Obviously I won't use the a.out format since it has been irrelevant since 1995 and was dropped only a few years after that. DJGPP originally used it and then switched to its custom COFF format.

COFF has super inefficient relocations that are 10 bytes long. So I am not going back to that.

### DLLs

Visibility isn't an option on GCC 2.7.2.1, even though ELF supports it. So how will I decide what gets exported?

MSVC uses a keyword for this, but I have no equivalent. There isn't really an automatic way to prevent automatic exporting.

I can use "wildcards" to ensure the correct ones are exported and that is about it. However, exporting too many symbols is a genuine cause of slowdown. Back then, there were usually export tables generated by a tool like `nm` or a Microsoft equivalent that would use the dllexport declspec.

Basically there isn't really a solution for old tools but it isn't that important right now.

### Binary search of hash table

The HT does not need to be a power of two in size. Usually prime number bucket sizes are prefered, but it isn't required. I can use modulo instead.

THe only issue is handling collisions, which create problems for cache locality.

bsearch isn't really that good either though. The C library will export at least 100 functions, and comparisons are not that fast. I would need, in this case, about 6 string comparisons. I doubt a hash table will underperform in this case. The only risk is the bucket sizes being suboptimal and causing clustering.

I could use ELF hashes but I don't know if there is a way to explicitly trigger it, since it is part of the dynamic linking system.

## Testing libc

This is probably the most important thing I can do.

Some functions do not need to be written in assembly, first of all. For example, strncpy because nobody should use unsafe functions like that anyway.

Null-terminating strings are just bad in general. However, C compilers, even the newest ones, are absolutely TERRIBLE at optimizing byte string loops. They either get clever with SIMD and generate bloat, or they generate essentially the same thing they would with zero optimizations.

C strings are generally slow and inferior. Well-written programs store their lengths if performance matters. Basically every modern language has moved away from them. I do, however, have a fast and tested strlen function.

> The code generation is not THAT bad, but assembly is always better. Aside from strlen and mem*, they don't need that much optimization, since C strings are bad anyway.

> Consider 3-space indents? I should look at examples.

I may consider allowing 3 or 4. No need to reformat every file though.

I have heard that VMWare and Powerpoint use 3 space tabs.

## printf changes

I should consider a Finite State Automata for the format specifier. This avoids the size overhead of the switch method.

Really? Mine is more complicated than the Musl version. It preallocates all data in a really complicated way because it has the requirement of being able to run in an ISR.

Many implementations of FILE use callbacks for things like write or putchar, so it is feasible for them to do that, but not really in my case.

However, a FSM may allow mapping to a set of end states, and if a failure occurs, I can possibly recover without memory safety errors.

The idea is that I can expect different possibilities at different stages, and then the flags actually change, along with information on the width of the data, as well as whether the maximum width is even known or not (for string).

It is a matrix and there is a dimension for where I am now and another for where to go next, until it reaches a trap state for error or completion.

This isn't really faster, but it has these characteristics:
1. More mathematically "pure"
2. Denser, may end up requiring less code
3. Allows handling user error more easily

It doesn't handle ignoring flags though.

Technically, it is still finite state, just more complicated, or it requires explicitly overriding something.

Is this really necessary, though? If I want to take a more tabular approach, that is fine.

# 11 October 2026

I can convert the switch to a table of operations to be done, which will include how to calculate the size (and a way to handle strings).

## Auto-align memcpy

It isn't actually that hard to do this, and it uses similar methods compared to memcpy.

The biggest problem is that both pointers can be misaligned, and at different levels.

I could start with byte copying, and then I can get the source to be aligned.

Copying large amounts of memory is a bad practice IMO but nearly all C programs use it instead of alternatives, and the compiler usually is responsible for inlining it. Sometimes it cannot do that.

Is it possible to iterate until both are aligned?

I can actually write the "fast" version in C with some inline assembly, since it is only worth it for large blocks, maybe about 128 bytes minimum. The common case can be in assembly and use a simple movsd/movsb.

Aligning just one of the pointers is actually an improvement, since it means one misligned access rather that two.

This is a difficult problem that I had to deal with when I was writing VGA graphics code. I think aligning just one or using an opportunistic alignment such as two bytes is a better idea.

## Emulation

I can use code from the project jemul8 to build an emulation harness. It has the necessary features for IA-32 emulation, although I do not know how well-tested it really is. jemul8 is written in Javascript and works on Node, and it isn't designed for cycle accuracy.

I can use it to make a Linux VM. It only needs to implement the oldest system calls. The earliest Linux did not even support mmap, but newer glibc implementations may assume it exists.

0.98 or so had mmap but 0.01 did not.

It shouldn't be that hard, really. Linux in the early days did not even have dynamic linking. THey actually retrofitted it into the a.out format until they finally did away with it and introduced ELF, but the idea of dynamic linking always existed in UNIX way before that. The dynamic linker is allowed to just be a program, so in theory multiple formats could be used in the same system.

The a.out format had many limitations and dynamic linking wasn't easy or anything.

DLLs back then were hard to get working and they also had to reserve ranges in the address space.

## Memory management (before I go back to emulation)

I have considered using a fixed number of paging tables. However, it isn't actually necessary to restrict how the address space works.

Allocating page tables requires having a pool of memory to allocate from. That would normally be in the first 15M.

Okay, but I don't ever want address space allocation to fail. 4M is enough to represent 4G but I have different contraints than modern kernels.

I cannot waste space and I also cannot have failures in certain places.

Okay, but address space allocation can always fail. If anything, this reduces the chance of it failing.

# October 12

No it doesn't. The theoretical worse case is needing 2x the number of memory/disk space that is available, but that almost never happens and less than that still covers almost all use cases.

Mapping things arbitrarily in the address space is good for systems that have multiple address spaces, but OS/90 does not.

I won't change this either.

## Emulation

It shouldn't be that hard, but I should list some of the things that will need my attention:
- How to connect the filesystem (most likely through `mnt`)
- How to handle fork and multiple threads
- What about floating point emulation?

jemul8 does not have any support for floating point. So I am not sure what to do now.

GCC most likely used floating point for calculations.

I can certainly add them and just use built-in float functionality. The only problem is the 80-bit format but I do not need to store it with total accuracy.

Then I need a program that does float computations to ensure that it is correct enough.

86Box does not use 80-bit precision by default, so it is acceptable.

Modern GCC probably has very few float operations now since it uses GMP/MPFR for better accuracy.

I could of course write my own emulator. It doesn't have to be that fast and only needs to support the most basic 386 instructions. It could even run on OS/90 itself.

I probably brought up the idea, but I cannot really be sure unless I do tests.

GCC itself is actually a good test. If I can compile a non-trivial program (thousands of line of code) and get exactly the same output as when I run it on Linux, then I can consider it a success. I could test tools like grep too. Such tools would excercise nearly all of the instruction set.

I technically do not need to support full instruction sets.

## Multithreading

Caling fork() does not need to be handled as spawning a concurrent thread, but it can work like in DJGPP. That is, mostly a useless placeholder but enough to handle basic subprocess execution.

The reason for this is that I am tired of not being able to just execute a 32-bit Linux program, and now I will be able to.

It doesn't exist, so I will build it.

## Filesystem

If I do need to support dynamic linking, there can be a virtual filesystem with the usual UNIX directories. I can copy it from the MINIX volume, but I don't have the tools currently.

MINIX is UNIX-like so things like permissions and UID can be preserved, although they won't mean much.

Unfortunately, the tool does not recursively copy. and there is no FUSE driver, and I don't have time to write one. So I will have to manually extract the files.

No. The output of the tool is simple enough to iterate through with a simple bash script to copy all files in a directory.

However, directories themselves cannot be extracted.

This won't be that important since there will only be a root user and everything will be owned by root.

There are additional nuances to consider, such as the envvars which are actually passed in a block of memory owned by the process.

File handles can basically be 1-1 mapped, whether they are DJGPP or not. Forking is a bit more complicated.

I don't believe call codes were changed but I have the Linux source code so I can find out.

The most important thing, however, is the emulator itself. It does not need to be fast, but obviously, thinking of ways to make it faster is interesting.

I may not need to support things like the address size prefix, GS and FS, LGS, LFS, and some other instructions.

Generally, every emulator will decode the instructions because doing that is very hard on x86.

However, I do not want to make things that complicated, or risk making self-modifing code impossible.

This project will exist for my situation. I don't have an x86 computer that I can use. My CPU is fast enough to run the emulator.

> That means I can use any language for it.

## The emulator

First of all, I need to correctly decode x86 instructions. Floating point is its own problem, and so are the 0F escaped codes.

Decoding can in theory be tested by re-encoding back to the original but I do not think it is necessary.

Every x86 instruction that matters is structured as:
```
[addrovr] [opszovr] [segovr] [rep] [lock] [op] {extop} {modrm} {sib}
{addr} {imm32/disp32/disp16}
```

Some instructions are shorter and use an absolute displacement. Whether it has a modrm form is up to the opcode alone.

I could try to generalize it so that an isntruction is described as being one-byte, having a modrm, and more.

## Why decode

There is no need for actual decoding because there are no longic units to dispatch to.

I will perform semi-decoding in real time, but it won't use a structure or anything. I know for a fact that Bochs does this. It has a generic function for handling "mov" and it can handle any kind of effective address since it just adds/multiples them together based on what the decoded information says.

It is convenient for writing a FAST emulator, but it technically isn't necessary.

Sure, but it makes the code less error-prone, and makes the emulator way more efficient.

## Memory mapping

4G of memory can be allocated, I suppose, but this is usually a bad idea. Nearly all emulators use some concept of memory mapping.

My emulator cannot be an exception.

Also, I am not going to be writing this in R*st because while the experience of doing it is great, there is no reason for it not to work under DOS or OS/90 itself, even if technically pointless (the emulator part can be avoided though). Memory safety is no issue and the conveniences of a more modern language don't actually apply to the situation.

Anyway, memory should use proper mapping. It does not need page-level precision but it does need to be able to manage ranges and also allocate them, similar to what a kernel would do.

> Use pages? It is simpler to actually perform the memory access, but there are issues with shearing on misaligned access.

Yes, I will use pages. Some of the memory will be mapped to external blocks. It can be the same as the native page size, the alignment won't matter.

Misalignment imposes a heavier cost than

# 13 October 2026

## Testing the emulator

To have positive confirmation of a working emulator, I can ask an LLM to generate assembly that excersizes the emulator if I can't find any code for it. If the output is the same as a real CPU or already mature emulator, I can consider it a success.

I want it to focus on handling of flags.

The tests don't have to be that long.

## The prompt

I am writing an emulator for the i386 instruction set. It will support a very basic 32-bit environment that may omit certain features such as address size overrides, segment overrides, far calls, and system instructions.

My objective is to write a excercizer program that tests the most sensitive parts of the design with no assumption of a working operating system. I want you to write them in small groups incrementally (as I ask for them) so that I can build gradually. One large test program would take too long to verify.

Here are some preferences and requests:
- Write in NASM syntax with the assumption that code is being assembled as a flat binary.

- Don't access memory not defined in the code itself.

- Test flags heavily and also cite what flags an instruction being tested modifies so that I can verify manually against the official specifications.
  - Consider using the `set` family

- Focus on branching, data moves, basic arithmetic, procedure calling, and complex addressing modes covering the basic forms but not necessarily every possible register or displacement. Try things like disp32, disp8, and no displacement addressing modes using the SIB byte.

- Don't use self-modifying code.
- Do not use floating point, SIMD, or anything that the basic i386 instruction set didn't have. Remember: i386 *ONLY*.

- No segment override prefixes for now. No address size override.

- Tests should always end with the execution of HLT.

- This is a very important part: do not worry about the result of the code, as long as there are no errors in it that prevent the code from finishing at that result. I will look at the general purpose registers after executing it on a mature emulator.

For this prompt, just generate a few short test samples.

## Continuing

I will leave that prompt there for later.

### Modrm handling

The mod/rm byte looks like this:
```
MMrrrRRR
```

The rrr is the reg, but it can also be an opcode extension, mostly for floating point or anything that takes only one operand. It isn't that relevant to mod/rm addressing modes, in fact, since it is optional and just used as an operand with a reserved location.

What this means is that there are technically 32 possibilities total. If I take a tabular approach, I certainly can, but I have to evaluate if it is worth it or not.

That, or just a flat switch/case.

The other thing to keep in mind is that while it is easy to generate effective addresses, getting pointers to use as source or destination requires undefined behavior, specifically misaligned access. The pointers can go to a register, or even aprt of it since only one reference will exist at a time.

IDK about that. Casting a pointer to a different type is dangerous.

It isn't dangerous on its own, but the pointer being misaligned and then dereferenced certainly is if not done manually with memcpy.

I cannot use std::launder for this because it still requires the object to be correctly constructed, or else UB occurs.

I can write a function to calculate the EA, but it could still be a register.

> For same misaligned load/store I can write functions for it.

### Sure about decoding?

It makes the emulator WAY faster. Like instead of requiring 500-1000 clocks to emulate a one-clock 486 instruction, it can take an average of 50 or so.

It is also a more "natural" way to do it, and in line with how the actual CPU works.

There can be a trace cache too which makes loop-heavy code (such as that found in compilers) way faster.

There is also threaded dispatch using an obscure GCC/clang extension, which can additionally avoid branch costs, although it means very little on ARM.

It still doesn't solve any of my current issues.

Yes, but the emulator becomes much faster. I think it is worthwhile.

A decoded instruction can look like this:
```
struct Decoded {
   Ophnd oh;
   union {
      U8*   p_u8;
      U16*  p_u16;
      U32*  p_u32;
      U8    u8;
      U16   u16;
      U32   u32;
   }opr[3];
};
```

However, if I use pointers to unaligned memory, there are potential issues, even though it is the prefered way.

In that case, use functions for it. The compiler will inline the load operations on systems that support unaligned access.

Or I can use a class type for it.
```c
struct Decoded {
   Ophnd oh;
   union {
      Mu<U8>   p_u8;
      Mu<U16>  p_u16;
      Mu<U32>  p_u32;
      U8       u8;
      U16      u16;
      U32      u32;
   }opr[3];
};
```

I think doing things with the efficient solution is desireable and it isn't technically that hard, since I will have to use "generic" procedures to implement most of the instructions anyway.

However, while decoding is slow, it is acceptable regardless. An emulator like Bochs has way less tolerance for this kind of slowdown because it has to simulate virtual memory.

It also hurts the cycle accuracy in emulators like DOSBox and 86Box, because decoding requires branches and sometimes cache misses, which are not deterministic.

It looks like my wrapper code actually does work. When passing a known unaligned pointer (without ABI assumptions intact) the SPARC compiler generates sequential byte loads and stores.

The code generated on optimized builds is also simplified by the compiler.

# 14 October 2026

## Problem with the wrapper type

I should just implement functions to access the member. The proxy object can be misused in type deduction in ways that contradict expectations.

```
*ptr
ptr.ldm()
```

## Memory and register EA calculation

While I have a function to calculate an EA, ...

I do need it, but really the idea was to return a pointer instead. That pointer could go to a register or to memory. In the case of LEA, it can be done by simply subtracting the base of the memory segment.

## 16-bit addressing modes

These are simpler because they never use SIB and have predetermined register pairings.

However, compilers abslutely have the write to emit a 16-bit addressed instruction for LEA. It is actually a good way to perform 16-bit arithmetic with 3 operands, even if restricted.

Unlikely but it has every right.

So I unfortunately do need to handle 16-bit addressing.

This does make decoding look like a good idea. It is much faster and eliminates the need to make decoding fast, which always has its limits.

No, I want it to be correct rather than fast. 50 clocks to emulate 2 clocks of a 386 is fine because my M4 Pro is hundreds of times faster.

My computer runs at 262x more clocks (at maximum at least) than a 386 and it also has several deep pipelines. It really doesn't matter. I will aim for correctness.

## ModRM/SIB table solution

The operand size and size prefix impact decoding in a significant way. Direct register operands require a different method of obtaining the pointer to them.

A "handle every case" approach would be 2 x 32 basically, but the operand size is something that is only relevant for the direct register.

16-bit and 32-bit access to the registers isn't a problem though. I will assume little endianness. Only 8-bit requires special treatment, and they can share the same table in principle.

The table would need flags for whether or not an SIB should be used (itself a lookup table, but a lot simpler).

Yeah, but SIB is such a special case that I can just check for it. Not sure why I avoided doing that. Then I don't have to access any tables.

If it isn't SIB, then I can deffer to tables. The use of pointers keeps it orthogonal.

There is also displacement though.

I think if I stick to a switch/case approach, the best way to do it is set some variables and then perform one single computation, which is similar to the idea of decoding, with the exception of direct registers.

# 15 October 2026

This is a waste of time tbh. I don't need it to develop anything since I can configure DOSBox to run automated tests. Also, I am not changing these functions frequently so if I can write a test program using them that clearly works, then there is no problem.

Automated test is a misnomer. They should be tested once and work forever.

> I should really switch to CRLF. GCC doesn't care though.

## Tabs and alignment

My argument against tabs and spaces both being used is that it ignores absolute alignment. However, this exaggerates the extent to which absolute alignment (or rather, columns) actually matter.

The "correct" method of indenting is tabs because they can be viewed differently and work across languages, and mean exactly the same thing.

The Linux kernel has an extreme tab size of 8, which is something I did try to emulate because it would be consistent with assembly sources. However, while assembly does have a de-facto "official" 8-space indent whether tab or not, it also has so many more lines, which makes the files take up more space.

From the perspective of mere space-saving, tabs are actually superior, and I can manually use spaces to relatively align, and tabs can also be used for the same thing.

However, if I want to be proper and not impose any tab size on other developers, I can use tabs for indent and space for alignment. If I need to change settings, I will, but that is the correct way to do it.

I have been using an indent of 3 for C files, but if I ever change my mind as I have before, I can just change one setting.

However, viewability in DOS matters, and some editors don't support changing the tab view size. Others default to 8 spaces.

I think spaces are better, because C allows it, and each language can have a "native" indentation. C can have 3 or 4, assembly can have 8.

# 16 October 2026

## The printf bignum idea

There are known algorithms that exist for this purpose. There is a dtoa.c but it is extremely complicated. I think it is over a thousand lines long and mostly consists of massive lookup tables.

The other idea I had was to use character or BCD arrays instead. The disadvantage is obvious, but it can in theory be converted to a string faster in the worst case.

My idea was to implement exponentiation by squares.

4933 is the highest exponent, so that means the complexity is about 12 multiplications in that case.

I think greater powers could be used.

The main problem is 12 x 4000 or so iterations are required in the multiplier.

This is actually really slow, but it allows for a correctness-focused approach. If I want, I can use 4-bit BCD but that require LUTs.

The problem with multiplication is that it isn't really linear complexity at all. It is actually n^2, although it is possible to carry more than just one digit, which reduces the subsequent steps.

Binary numbers have no such problem and are done in the hardware, so I suppose it is a trade-off.

There are algorithms for faster multiplication. Without them, it is actually REALLY slow to square the numbers, unless there is a specialized squaring algorithm.

Fixed point or bigint approaches require digit peeling but the calculations are much faster.

Additionally, I can basically copy the data from the floating point value into a fixed point representation with enough bits to store the number. It is slow, but it is also bounded.

The alternative would be an almost infeasable 12 calls to the multplication procedure that does not immediately take a lot of time but as we gain digits the numbers become REALLY big.

The multiplier is also not fast because it requires performing modulo. It can be strength-reduced, but it isn't fast.

Also, float support won't work outside of the x87 format in my case. I will convert everything to long double first, since it is used internally.

> Some implementations use a level of pre-generaton in the tables for powers in particular. Only an integer method can do this.

# 17 October 2026

## memcpy

ChatGPT says my implementation is correct except for a missing dec ecx, which I added.

Other than that, it is sound.

## The Old toolchain is broken?

Or rather, the assembler is. It complains about a "0xd" sequence happening several times that isn't even in the file. DJGPP does not complain.

The compiler is mostly working though, and the assembler is compatible. GCC tries to use whatever is available.

The only problem the DJGPP version reports seems to be the rep prefix, which requires an explicit suffix.

Alignments greater than 4 seem to be a problem with old toolchains, even in assembler.

Not really, the rep prefix is just done as a separate instruction, or spliced with a semicolon. Otherwise, it is exactly the same as modern versions.

## Other functions to test

> I really don't like LFN. I know OS/2 was technically non-compliant. DJGPP just used truncation until 1995. I could in theory implement the W95 API, but I would have to be compatible with existing LFN support, or... just support the short names? It also isn't compatible with other operating systems.

LFN is REALLY bad. I am not going to say long names are bloat or something silly like that, but it does make name lookups a lot slower, and creating new files requires iterating over ALL entries. Short names don't.

However, DJGPP is likely more functional with LFN support. More modern versions of GCC probably require it or name collision could occur if truncation were used.

Using a separate file for the names isn't exact perfect, though, since it requires an entire cluster, at least.

Is there some way I can lazily evaluate the short name?

Whatever I chose to do, it technically needs to work on other operating systems. If another OS or tool happens to change the name of a file, it will use the "proper" algorithm. The numbering actually is a hash on Windows NT when there are many collisions.

LFN is just a very bad hack that I probably have to live with. It isn't really that hard to implement, but it does require a very slow method.

To make it faster, I could add a hidden cache or something, to avoid filling the page cache with dents.

Maybe, but directories are not that large. They can have no more than 65536 entries. That means 2M to represent the largest possible directory.

Directories are not that hard to just fully cache in the memory, but this has obvious costs. Since not everything needs to be cached, I can use hash-based methods.

Solutions like that have the disadvantage of cache pollution for data that is non-temporal. This will be an important part of the page cache implementation.

> 26 September 2026 has a good explanation of how I may do it. An additonal note is that I can use a multi-level cache hierarchy. It does provably improve the overall hit rate.

LFN lookups do not need to be that slow, since we can just look for the short name, and it is likely that the LFN chain is a match, but not certain.

## DJGPP and LFN

LFN is supported by DJGPP. By default behavior is usually to truncate names with no other modifications to it. I am not sure if this is acceptable for building GCC or using the tools.

Probably not. While LFN is a really bad hack, I may have to deal with it anyway.

Unless I want to write my own overlay filesystem, but then it wouldn't be visible under DOS.

Even if I use the OS/2 method, it won't be compatible with existing media. There really is no choice.

I would design my own filesystem, but I don't really have the time to develop the tools for it. If I did though, I would have a name limit of 20 or more characters with case preserving.

## Problem with the C library

The C library itself cannot call things like memcpy because they have underscores.

I think a solution could be to have an object file that just defines symbols as aliases. Then I can use a pattern, wildcard, grep, or whatever on the output on NM, and use that to generate the symbols.

C library modules can call each other by literal name. No musl-style leetcode for now.

Is it really a problem, though? Most of the functions are write once modify never. Others are hosted functions based on calling a freestanding core.

# 18 October 2026

## Splitting the C library

Many C libraries use different directories. So I can have string, stdio, and stdlib.

So if I want to build a freestanding library, I can link against those.

Maybe, but that is usually done for organization, since POSIX libraries are more complicated.

The compile command can be freestanding or not. The compiler won't generate calls to functions that aren't used.

There will be two versions of the library, one with float and other without it.

Not sure I like that though. For printf, maybe. But most functions don't use floating point at all. The alternative is to add bloat into printf when static linking.

That, or I can segment it so that there is a printf with float and one without it.

Float is not allowed in the kernel since the context switching will not account for the FPU. The context will not reserve space for it.

The FPU context WILL however be saved by the kernel and not some other driver.

I think printf should be an exception. And regardless, archiving isn't slow or anything. I can archive the same object files, and if it's float-sensitive, it can be compiled

## Underscores in names and arguments

I do not like double undescores for function arguments. Generally, global identifiers starting with an underscore are reserved. Windows does this a lot for platform extensions to the C library, especially for UTF-16 and ASCII support.

DJGPP uses single underscores. Technically an argument is a local identifier.

FreeBSD does not actually include the argument names at all. This is no big deal since existing names are not exactly descriptive or helpful.

I will remove all argument names. But yes, underscores should be safe anyway.


## Support for C++

Support for C++ is a challenge because the ISO standard completely changed most of the conventions, which were never fully standardized. That also includes function names in the case of STL.

However, there are basic features. Marking functions as noexcept and extern C. I cannot provide cstdlib, cstdio, or any of those namespaced headers though.

I won't have many chances to test C++ support and there are nuances such as type-generic string operations that C didn't have until C23.

So for now, I may simply not bother with it at all.

## builtin functions

If a builtin does not exist, I can actually provide a definition for one in the C language. That way, I can just write the same code.

However, the C compiler has the right to use builtins the way it wants to.

## Extensions

I would like to document every builtin supported by 2.7.2.1. The extra 1 is actually not relevant to the features of the compiler. It was an emergency patch release to fix broken strength reduction, which in fact did not often speed up code because it used many registers and slowed down longer procedures.

Regardless, this is a super old toolchain but new enough to still support ELF without hacks (such as using a way newer assembler that didn't exist at the time). OS/90 isn't a time traveling project, however.

# 19 October 2026

## LFN requirement for build

I do not want lfndos to be a requirement. Really, I think DOS itself should implement LFN, and DOS 7 of Windows 95 does, but many others don't. There is lfndos but it forces the user to run another shell instance.

doslfn exists and is a TSR. These drivers in general are super dangerous to use. However, I think lfndos actually avoids direct disk access and only manipulates attributes, and also tricks DOS into allocating contiguous space inside the directory by creating dummy ones.

I don't know if DOS keeps entries contiguous or not. Perhaps it takes advantage of this.

But it may not really be that low-level.

LFN support would add like 2K to the kernel, so I am really not sure why they did it they way that they did.

Also, it is possible to perform plain truncation without the numeric tail as called in Windows, but it is necessary to add the tail otherwise.

Also, if the tail index is more than 9, we have to re-scan the prefix!

I really hate LFN and I would be fine with declaring it bloat or something. I could of course also just fail when too many duplicates exist but it isn't uncommon or anything.

I additionally dislike that it used UCS-2 but this made sense for Windows.

To give an example of the problem, I would have this:
```
SHORTNAM
SHORTN~2
SHORT~10
```
SHORT can be a prefix for something like ShortFoo which meant we have to assign an index based on that instead.

I believe the tail does have to be decimal but I'm not sure.

LFN should not be a requirement since it is unsafe when running OS/90, but that doesn't mean I shouldn't support it, because 8.3 is a rather severe limitation. It also could impede on compiling the GCC sources and any code that relies on long names with aliasing components. It is rare but it happens, and GCC code in particular uses a lot of dashed namespacing.

The problem can of course be solved with hacks but I don't see any choices here.

I really dislike it because it requires scanning nearly all the directory entries. I could add some shadow file with cached information.

Okay, but I have to scan the directory if I want to rename of create a file anyway. So this means very little. A directory will never be larger than 2M. It will not fit in cache entirely in this case or most of the time, but a substantial portion will.

# 22 October 2026

> Is there some way I can make anchoring and following native to the rectangle representation?

Yes, if a rectangle is changed, it can be anchored to the parent. Although, this requires basing it more on relative movements. Maybe it makes Rust bindings a lot harder without using wrappers of questionable safety, or reference counting.

Positions can be anchored to parent or anchored to each other, so if one is moved the other moves too. It could also work for Windows themselves.

Windows are just rectangles, and they can be cleanly separated from input events, but the reality may be more complicated. Movement needs to be an event.

However, the handling these events is less complicated because the window manager automates it.

There are also different types of anchoring. Centering is another featue, and includes relative measurements from the center.

> Can I use HN? Nothing is Pascal-cased in any of my code.

I can do that. It will possibly be useful for UI code.

## `strto*` functions

I should prepare a test harness and do some promper stress testing on this function. It is a very complicated function but very important.

## Why do I put brackets on the same column?

I understand it for the function scope, and I hate code that does hanging function scope brackets. If I read `int main() {` I basically stop reading.

However, using this for all brackets has the disadvantage of using a lot more vertical space. While the indent length is not prefered to be 3 spaces, which preserved horizontal space (and I am looking into PascalCase for variables), vertical space reduced. I end up with lines that just have indents and a bracket in them.

I could return to the K&R style. I think I got the current bracket style from the JSF++ standard.

Previously, I used the Stroustrup style for if and same-column for while/for, as I considered loops to be less frequently used and requiring more visual clarity.

I have always used the same line for the switch statement.

Anyway, I would say either K&R or Stroustrup styles historically have been natural to me, but it is ultimately the result of the code I was reading, which was also in that style, and the C++ book written by Stroustrup himself that promoted that style.

Additionally, I can ensure that there is enough space between lines on my editor to eliminate the problem of them being to squished, or use a font with serifs (as of now I am).

In fact, three spaces is nice because it breaks alignment with if-statement expressions that 4 spaces does not

The other advantage of K&R or Stroustrup styles is that it only costs one extra line for single statements.

# 23 October 2026

## strtol has problems

First of all, prefixes are supposed to work even if the base is specified. Octal requires no special handling but hexadecimal does.

I fixed it. The or 16 trick does work.

# 24 October 2026

## Filesystem and disk caching: how to test

I would like to prove that my caching is effective, but it will rely in the internal features of FAT, so I am not sure how to do it.

I could write something for DOS that takes control of the filesystem and disk caching (disk driver not needed).

That, or I can run simulations, or write the FAT driver along with caching components as a library (with entry points and callbacks).

If I do that, I can also use this FAT driver as a replacement for mtools or mounting the volume.

Additionally, I could also use macfuse and maybe test build systems in particular.

However, I have an SSD and it does not reflect the speed of real disks.

Maybe, but it does not have to. OS/90 will avoid seeking by caching and allocating contiguously when possible. Avoidance is much more important than trying to optimize seeking itself, since ATA isn't really even built around it. I know IRIX tried to use disk geometry optimizations but they let go of it once hardware evolved.

So I can have a FUSE driver or something like that for testing and evaluation.

## Testing 32-bit code

I can't be bothered to build DJGPP for macOS and it has bizzare compilation errors. Maybe they can be circumvented with source code changes and other things. The worst part seems to be when I try to build libgcc, where it cannot find includes, which is a very strange issue.

Obviously I could just find libgcc and compile the files, and use xgcc.

Then I would have to compile the libraries too. Not that great and the risk of failure is high.

So I will use my old Samsung chromebook for testing. It has a 14G eMMC storage and has coreboot (I actually disabled the IME in the firmware).

It is enough for testing purposes. I need to be able to run the Linux DJGPP compiler and run it in DOSBox. Running X programs should be doable with XQuartz.

I will use it as a server and connect to it through ssh or vscode remote. It uses very little power.

Or I could use my Raspberry pi instead. It should be 64-bit although there is little reason to use a 32-bit OS since it has 1G of RAM. That is actually less than the chromebook which has 4G.

I can use dosbox or run natively on the Chromebook. The RPI is restricted to dosbox or 86box.

Anyway, I need the chromebook to load an OS onto my SD card (where did I leave it? Does it even work anymore?).

It has 32G which is more than my Chromebook, so I will go with that instead. I would prefer a BSD flavor for minal resource usage.

## The interesting idea that I had

I had an idea for introspective self-emulation. That means I would be able to run entire procedures written in C and assembly and have a emulated CPU with accurate profiling for TLB, the pipeline (with forwarding), branch prediction, and more.

If only I had time... well I don't. But I could actually use AI to make it happen. I have a lot of documentation and knowledge and I will definetely not illegally obtain the i486 pipeline paper from the IEEE. There are also many aspects of this sort of project that I would not want to waste time on.

## Filesystem and disk

My idea is to implement a FUSE driver for testing, and write the filesystem entirely as a library. That means callbacks and entry points will be used to make the library highly independent.

An interesting fact about mtools is that it is actually a VERY old piece of software. It comes from a time when there were not FAT drivers for UNIX systems and it was often used directly on the floppy disk device. I believe it existed since the late 80's.

The idea will be to have a protocol for operating on different disks and requesting direct block device access. Then I can build caching on top of it.

# 26 October 2026

I can use qemu-user in a Linux docker for testing purposes. Core dumps can be a method of debugging but I think in this particular case I am fine with AI looking at the code, so long as I don't let it make changes.

I think the best way to "debug" is to use a slow but working implementation, and then scale it by building things on top of it. So assembly functions should stay simple (expect the really speed critical ones like memset and memcpy).

I have strcpy in assembly but there really is no reason, since C strings are slow garbage anyway, and there are better ways to de C string as well (like what the Linux kernel does).

## FAT filesystem

This will be the first thing I complete. FAT will be part of the kernel for faster boot times (it improves driver loading performance).

## Float in printf

It is possible to implement double-double arithmetic. Additinally, there is also 80+80 precision that is possible.

Can I use this to perform float conversions?

It takes 4933 bits to represent the largest long double. Doing digit peeling builds error that compounds and corrupts the results.

I can use a ~4933-bit integer and perform multi-word division using an optimal algorithm for that purpose. Trying to do it with single digits is REALLY slow, even with an efficient exponentiation function like the squares method.

I also considered creating a constant used for digit peeling by some effective number of digits.

That would be slow but not that slow, and could possibly be used to do modulo as well. Libraries like GMP do this, I believe.

The float is essentially already in fixed point form.

## printf

I should add the comma separation extension (after verifying that it can be done as intended). I can use the # modifier (considered undefined) or add a special comma one for clarity.

```
printf("%,i", 1000); /* 1,000 */
```

This is most important for decimal conversion.

# 27 October 2026

## What must be done

I need to change all licenses to ISC. The three clause is to restrictive.

```
Permission to use, copy, modify, and distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
```

I actually do not care that much about attribution. It is easy enough to determine of other people used my code, especially now that there is AI. However, it is not something that bothers me too much.

There is the 0BSD license. I can use that. It is basically a public domain equivalent, as it does not even require maintaining the notice at all.

As I said, attribution does not matter much to me. It is a pain for other people to have to even bother with licensing in open source software of a small scale like OS/90. It is especially true for the library, which basically consists of boilerplate that has existed for over 30 years.

I have not taken code fromm outside sources and will continue that way. This licensing causes no issues at all.

Linking against libgcc causes no problems, since it just means the program is dual-licensed. The user must comply with both. Regardless, I don't own libgcc so I cannot be responsible for providing the source code which I certainly do not claim to have written.

Technically it uses LGPL but it may depend on the version of GCC. And if I were to use clang (which is 100% possible), I would have a different but more restrictive license.

I don't think it really matters. Permissive licenses, copyleft or not, permit linking. The code is not hidden for any additional libraries.

I will begin the process of removing copyright notices, since legally, they are not required if there is a single license file.

musl for example does not use license notices.

What I WILL keep is the copyright notice, because that is legally important. The license header is not necessary.

## Reformatting printf

Not a huge priority, but I want to see what my code looks like if I revert to the K&R-derrived style.

I don't think it matters that much. These things just waste time.

I need to finish the freestanding C library. One of the things I have to do is test the strtol family.

# 28 October 2026

## Overflow check

First of all, the check must be done BEFORE multiplying anything.

## Checking overflow after mul and add

It is important to check for overflow for both the addition and multiplication. This also has to be done before it occurs.

This isn't true. Only multiplication matters since no carry with take place.

## Changing the overflow detection method

I have been doing it wrong, and the correct method requires an extremely expensive division. On top of that, a correct solution cannot take advantage of hardware detection which is 100% free and widely supported on GCC.

I only need two loops, which are unique to both 32-bit and 64-bit.

So I should add a flag for 32-bit and 64-bit. Additionally, I can use inline assembly for 386 builds so that all compiler can use the feature.

## Compiler configuration

I should use automatic configuration so that clang can be used as an alternative. In fact, I can make it co-official.

I don't know if clang can run under DOS. It is also possible that DJGPP is not fully standards compliance, but LLVM is very portable.

I wonder if anyone has done this.

I don't think this has been done. LLVM depends on a new version of Python. From what I have heard, Python is one of the hardest programs to cross-port and it depends on a previous version to compile correctly.

Open Watcom could work but requires a LOT of work. That is, unless I do what I am talking about here and verify correct behavior in isolation with proper tests.

The compiler is ultimately just an assembly translator, even if the executable format is not viable.

The problem with open watcom is that it does not optimize very well and does not give users the option between working on really old machines for self-host or being a professional-grade, modern compiler.

If I want to support, perhaps, DMC, which is actually still maintained, that is a possibility, but I am quite sure that has been converted into D which is fine but it does not run under DOS.

There is also MSVC, which could even be functional through the use of HDPMI. I would have to test this. I have also considered other super old compilers before.

The bare minimum is a compiler that supports 64-bit integers.

There are also 32-bit Turbo C++ toolchains out there was well.

The ultimate drawback is that these are DOS-like compilers so they use a different inline assembly syntax that is less flexible (not that I like using inline asm anyway, but still). They also may have bugs.

It is more feasible to make GCC 1.40 useable. I have confirmed that it represents long long correctly. The issue is that it requires the ELF format unless I write tools for the very obsolete a.out format, which actually is used for assembler output too.

# 29 October 2026

The door obviously remains open for something like that, but I will prioritize ELF because it is used by current toolchains and old ones too.

## Integer reader

There is a correct way to do overflow checking. One is to use a built-in function, the other is to do a really slow method that the compiler likely won't optimize.

So the approach will be:
- Inline assembly for i386
- "Slow" solution for the rest

It will be done as an in-place multiplcation.

## Issue with the parser

It actually has to recognize the entire sequence and return the correct end pointer even on overflow.

This is a simple test demonstrating this:
```
int main()
{
    char* c = 0;
    strtol("123456789012345600000000;", &c, 10);
    printf("%c", *c);

    return 0;
}
```

The end pointer is only equal to the start of the string if there is no match.

> Overflow check can be done purely in C for 32-bit conversions. Also, signed and unsigned require different checks, and also different instructions (but it can still be done in hardware for x86. The problem is with having to cast them to avoid UB)

It is basically a regular language that does not know what an overflow is.

Then I should probably do a total rewrite, and also document each important aspect of the standard.

## Rewriting int reader

The code is much better now. It handles edge cases properly and does autodetect correctly as well.

## Stength reduction table idea

Multiplication can be strength reduced. Whether this is worth it or not is a matter of debate.

I thought I was over this already. This ruins overflow checking and makes it almost impossible without the afformentioned slow method.

What I could do is strength reduce the divisions to make the 64-bit overflow check faster, but the hardware can already check for an overflow and also indicate signs. In theory, this covers every possible return value.

I still need 4 loops, but I consider this easier, cleaner, and faster than other solutions.

## Int reader loops and checked multiplication

There could be other ways to do it in pure C that aren't that slow. However, I want to do it fast.

The basic idea is to have an inplace multiplcation the simulates how ARM and x86 do multiplication. The overflow is reported after the fact.

## Why not ISC?

I don't know why I would explicitly forego attribution. I have spent almost 5 years on this project, so expect some kind of credit. I certainly don't want some dirtbag copying the whole thing early on and passing it off as their own. They could even use AI to obfuscate the origin of it.

So yeah, I will use the OpenBSD license. It is simple and to the point. Do what you want, just give me credit and maintain my copyright notice.

## Relocations in OXF

They don't actually have to be separated, since sections aren't moved at all. The entire executable is its local own address space. Every "section-relative" relocation entry can just have one single offset.

What this means is that I can actually use a linker script to merge all sections into predictable groups (it will have only a few types like with a.out) and then have stage2 do the rest quite easily.

The section can be something like `.prog`.

As for the utility itself, it should not use fread except for get the ELF file in memory, and maybe to avoid allocating excess space (headers and other useless info). I will probably incrementally write the results though. Memory mapped file also exists but

Adding a new target to BFD is too much work and not worth the effort.

Sections can be aligned by 4K but it isn't a strict requirement except if the assembler output needs it. The section will have a natural alignment.

If old toolchains cannot adapt then I won't bother with them, honestly. The assembler should ensure that sections it emits are aligned properly, although I don't think this will be a problem.

## Recap on OXF

It will be like a.out, only a few sections based on access attributes. Programs can still know where they are and access them, but sections won't exist any more than that. There can be naming conventions, but regardless, sections are ABI-sensitive stuff that most programs don't bother with unless they are only designed for one OS, such as Linux, FreeBSD, OpenBSD, etc, such as a dynamic linker.

Section alignment only matters between RO and RW sections, which must be in separate pages. Other than that it won't matter.

So TLDR:
- .text + .rodata
- .data
- .bss (not in the file)
- Symbol and string stuff (technically not distinct, more on that later)

The BSS won't be in the file but it will have a position in its address space, and it will be contiguous with the rest of the file.

Relocations will be grouped for maximum load performance. That means if they refer to the same symbol, they are grouped.

Rels can also directly reference the string if I wish. The purpose of a symbol table is to be able to search... yeah but we to map the name to a value.

What? It will be as we wrote in asm `call <"whatever_function">`. It is a string only. I have considered namespacing for libraries but it wouldn't be compatible with existing conventions.

The idea of linking against a dynamic library implies the need to have that library, which a developer obviously would, and perhaps the symbols are imported "from" the library.

Regardless, I don't want configure scripts thinking that it means anything to link a dynamic library.

Additionally, the linker won't be adapted to support this anyway. I don't plan to make my own linker since that is actually way more complicated than it looks.

As of now, the format is poorly defined and the documentation is out of date. It has good ideas, but nothing stable.

## Assembling a DOS stub

It does not have to be large. The only issue is the expectation that 512 bytes be reserved for the data, but I think I can get around that.

Here is one:
```
4d 5a 3c 00 01 00 00 00  02 00 02 00 ff ff 02 00
10 00 00 00 00 00 00 00  1e 00 00 00 00 00 00 00
0e 1f ba 0d 00 b4 09 cd  21 b4 4c cd 21 57 69 6e
64 6f 77 73 20 70 72 67  21 0d 0a 24
```

Only the e_lfanew offset needs to be patched.

# 30 October 2026

## OXF

OXF needs to have a header. It can be anywhere in the file if there is a DOS stub, but drivers and libraries won't have that.

## strtol

How can I handle overflows correctly?

For 64-bit it isn't possible. For 32-bit it can be done in C, but it can also be done in assembly with basically one additional instruction.

Signed multiplications can be overflow-checked by the hardware. Additionally, they don't need to be double precision. x86 has the imul instruction in 3 operand form.

> Try coding the loops as separate functions. Easier to use inline asm.

IDK why I said something about imul 3 operand form. All multiplications in x86 are double precision.

## Back to OXF

Having a standard is not that important. What matters is that the OS loads executables generated by oxfutil. It will have very few structure definitions because many of the records are variable length.

## strtol

I am fine with it not being portable. I can use docker to emulate the i386.

## The testing environment

I have considered using docker as the main development environment but it isn't necessary. If I need to run 32-bit code I can do it that way. I can work on programs until they function correctly, and then bring them back here.

The only downside is that I have to statically link every binary, which is okay.

I will write 4 loops entirely in assembly (including error checking) so that I use the flags.

In theory, a chroot could provide a full 32-bit emulated environment along with the dynamic linker.

I wonder why UNIX has always used a dynamic linker program. Windows just makes it part of the system, and nearly everything is a DLL, including C and C++ libraries, COM, Win32, and more. Of course, UNIX has this too, but it is an interesting choice.

Windows does dynamic linking in a DLL, not as a kernel service. For OS/90, what will be done?

I think using a program for it is slower and probably bad for startup times. I could lose what has already been gained by OXF.

## The old way of overflow checking

I keep on forgetting why I did things the right way before. Even things like this 0x corner case were already handled correctly, although not deliberately.

They way I did it was to store the previous 64-bit value, perform the multiplication, and see if it increased. For bases 2-36, this works perfectly.

It it did increase, we have a wraparound.

It isn't that fast but it isn't actually that slow either. It also uses less code.

# 31 October 2026

There are 8 scenarios.

No, I don't have to do that. I can also use an AND mask to ensure the wrap behavior for the appropriate type.

## Using a table

There are 8 scenarios and they all involve checking the accumulator against a bound, which is selected based on the negation flag.

Two's complement indicates negativity with the top bit, so all comparisons can be fully unsigned.

So if we negate 0xFFFFFFFFFFFFFFFF for a 64-bit signed conversion, will check if the magnitude we parsed is larger than 0x8000000000000000.

The math should check out. However, note that the negation plays a role here, since INT_MAX and INT_MIN are not symmetrical.

## Reconsider development on docker?

Doing this means I reduce the development environment to something that can easily be standardized and used by other people. They can get a docker image that installs everything, and connect their workspace there.

The only issue is that XQuartz looks visually unappealing and does not work too well.

Yes, it is quite annoying. Going into the activity screen (gnome calls it that) causes it to stay where it is, which is a disturbance.

Other than being able to get ia16-gcc to work easily (didn't I have problems? Even then, it can be built from source with no problems), I don't see any real benefits.

The dependencies for development are:
- gcc
- bochs
- jwasm
- POSIX shell
- Make (preferably a newer version)
- Probably a few coreutils

jwasm is capable of replacing GNU AS. It is based on the open watcom assembler, and I am already using it.

It has a less sophisticated test suite which is one of the reasons I have avoided it.

There is the project toybox, which I think could feasibly compile under DOS with DJGPP and provide a very minimal set of coreutils with just POSIX features, although OS/90 is not POSIX compliant and certainly doesn't plan to be. I have considered doing so though, but I cannot immitate things like the multitasking, forking, and whatever else. It would require considerable effort.

However, DJGPP is very significant because without it, OS/90 cannot bootstrap, so it is fine to require pure DOS tools.

If my shell interpreter makes enough progress, I could both use it as my daily driver (will take some time before that is viable) or as part of the build system, and perhaps phase out any POSIX shell dependency.

I will need tools like ls, grep (maybe), rm, rmdir, things like that. I don't plan on relying on the DOS shell.

## string.h idea

I can have an LLM write a single stress test in the same way an emulator may perform one.

Basically, we don't care what the output is, only that the result is one thing on an already compliant or correctness-driver implementation, and then we hope to get the same results.

This can also be combined with fizzing, so long as the seed is reported or set for reproduceability.

Optimizations or builtins should also be turned off.

I should use a coding agent for this so that it can spawn subagents.

## Testing strtol

I should actually write tests for those specific functions by writing their actual implementations with `_read_int`.

The test bench can work exactly the same but it can run the functions that will actually be used, instead of just my function.

The test method may have to change though.

Only a little. It will have 4 versions, basically. The C99 ones are not too important.

I will just use a simple test harness that always provides the end double pointer and checks the value written.

It is much better to test `strto*` rather than just `_read_int`. Nothing is lost from doing this.

If I test it on macOS, maybe FreeBSD on docker (if it works, I think jails don't), and of course Apline (musl) and Ubuntu (glibc).

macOS libc is drawn from BSD sources (I think mostly FreeBSD and earlier versions).

DJGPP may have dodgy compliance and has not fully adapted to C99. I may do more work to test the library and report issues to Delorie. I have actually found one with printf.

DJGPP is actually a sort of companion project to OS/90, since it will be the operating system that Delorie didn't get to make. I would contribute to DJGPP in any way I can, since it makes OS/90 better as well.

## printf and the float formatting

I can, at least in theory, allow for float support to not even require FPU instructions.

Yeah, but it won't occur in the kernel so it is irrelevant.

Basically, the options are to have an insanely slow BCD-based system where I try to convert the exponential form encoded in the float into something else. That requires MANY multiplcations and a lot of memory. Completely useless and does not justify any of the inherent costs.

The alternative is to perform a stength-reduced divide and modulo loop. That has the challenge of whether it is in-place or not, or whether it requires shifting.

To put it simply, it will be based on the magic number thing. That can provide the division. Modulo is another issue, and I don't know how both can be done.

Fixed point arithmetic would be a good idea to have as a library. It will help with a standards-compliant strtod.

### The magic numbers

There is a concrete formula for getting the number that when multipled, it gives us the right answer. It is a form of multiplication by the inverse.

Modulo is an inherent part of division as an idea, so I am not sure how that will work, but I know compilers have a way to do it.

Technically, they can both be done separately.

There are 4933 digits in LDBL_MAX. That means about 549 iterations. but closer to 1097 if I do both separately. This is why I need to find a method that does both module and...

Actually, if it is fixed point, the modulo can be inherent in the number itself. I can have a fractional part that I copy and convert it to a proper whole number. No modulo required.

Yes, there are recursive methods for this, but they have disadvantages that I won't get into right now, mostly complexity.

The multiplication sounds bad, but it...

No, it doesn't really decrease in complexity.

What? It literally does. The number becomes smaller, so it has less limbs implicitly.

What matters is that it is correct. However, making it run faster over time is critical, since it halves the total time. At the very least, avoid multiplication.

The number of bits needed is `16384.32`, or 4104 bytes. Technically 16384 in the x87 float format is not a valid exponent, so this is enough.

The x87 80-bit float is interesting. It is very IEEE-like, but it has a different way of conveying subnormals, which are actually another thing I forgot to mention.

Technically, subnormals are so small they practically don't matter. They are essentially zero, and many optimizations and hardware isntructions treat them like this.

Subnorms actually have major performance issues on some x86 systems, and it was probably really bad back in the day.

They are the only numbers that don't follow the "normalized" scientific form. They both have a very low exponent and they also have leading zero bits in the significand.

Printing them as zero is fine and many compilers will just do this anyway the moment optimizations are turned up.

However, it is possible to handle them correctly. The solution to it being very similar to handling less than zero extrema.

It would instead involve multiplying in a similar way, but by a 32-bit value onto the fixed point value. I can safely extract 9 digits on each iteration for both.

The problem is getting this magic number.

It should be in the same pattern that compilers generate it in, but it needs to be shifted to work with the fixed point.

It usually requires shifting as well, though.

In fact, I don't think there is a single number to multiply by the inverse.

It would possibly require shifting as well.

## The multiplication constant

If I use it, it will have to use some degree of unrolling and not actually encode a massive constant.

That, or make it work as part of the loop, which would include the shift. That may require doing a multi-resolution shift, which is possible in C.

My concern is that the C code may not be as fast as it can be, but the algorithm should be fine.

There are fast ways to do multi-limb multiplication but that is something I can add later. (ChatGPT calls it a limb for some reason. I guess that is the technical term, since they aren't digits).

So there is no need for a literal magic number, it is just encoded as part of the loop, which may be partially unrolled.

Maybe, but I don't think the multiplication and successive shift (and maybe starting one?) can be chained. It may require multiple iterations.

# 1 November 2026

First of all, how does a chained multiplication work?

If I do a 32-bit multiplication, there is always a carry (assuming the input high half is zero, which it should be). This can be done in C with a 64-bit result.

Is it actually linear complexity?

No, it isn't. Each 32-bit part is is essentially a digit, and yes, it has a multiplicative carry. The long multiplication algorithm is O(n^2). There are fast ones out there. A linear one does not exist though.

The Karatsuba algorithm is one option. It is O(n^log2(3)).

There are 4,104 dwords. In the worst case, it will take:
4104^log2(3) = 648....

That is not that great.

I can do it with 64-bit quantities, though. It requires more steps but reduces the recursion. The compiler already handles that too.

So that would bring us to 324 iterations, but I don't know yet if it requires carry as a concept.

It requires copying and non-tail recursion, so it will probably use a lot of stack space. That might make it impossible to use.

Does it actually require copying?

Yes. Most examples I have seen so far rely on taking 3 temporary results. This is done recursively.

If I am trying to divide by 1,000,000,000, what can I do?

I can possibly rewrite the operation with shifting and adding, or maybe subtracting, with some temporary results used?

While a right shift is basically a division by 2, it does not help with division by powers of 10 at all. It isn't like multiplication that allows adding repeatedly.

What? It is possible to use subtraction for division, it is just really slow if done naively. Division by subtraction is a useable method.

I don't have to precisely use that multiplier though. However, it is desireable to do so because it greately decreases the time complexity which is already high.

We are of course talking about worst cases here.

Space complexity and stack usage will be major deciding factors here for the worst case. However, the worst case is not nearly the common case. The modern algorithms used by C libraries are intended to be generally optimal and so they use a lot of lookup tables. dtoa.c is one example. It uses somewhere near 64K of just lookup tables. OS/90 just needs to be correct and reasonably fast for practical use cases.

## The idea for division

Rather than use strength-reduced multi-limb multiplication, I can use shift and subtract methods. This was used by the 486DX to do float division.

I want to divide by 1,000,000,000 to extract 9 digits at a time.

Is this safe? It should be.

I can divide by anything, technically. Strength-reduced division can technically be used to convert more than just that, but it adds some dangerous corner cases.

x86 and most CPUs can divide a 64-bit value into a 32-bit result. So that means a recursive method can be used. The performance of it would probably not be too impressive.

However, I can convert 10 digits since the 64-bit value of 9,999,999,999 can be converted at no cost.

That means I can convert 10 digits at a time.

The only problem is actually dividing by that many. I think 1B is enough.

## Shift and subtract

A division by 1B can be expressed as a series of shifts, subtractions, and maybe constant factors...? It is the same principle for multiplication that works for any radix.

If we multiply by 10, it is equivalent to `(x << 3) + x + x`. Many compilers will emit code like this. In x86 this can be done like this:
```
lea eax,[ebx*8+ebx+ebx]
```

Those addition parts can be optimized by multiplying them into a group. The above `x+x` can become `2*x` as an example (not that I would do this).

To divide by 1,000,000,000, it would still require a lot of intermediary calculations.

ChatGPT says I can do multiword division using a simple loop. It gave an example.

This is the exact code that it generated:
```
#include <stdint.h>

#define LIMBS 513

uint32_t divide_by_billion(uint32_t *number)
{
    uint64_t remainder = 0;
    uint64_t dividend;
    unsigned int i;

    for (i = LIMBS; i-- > 0; )
    {
        dividend = (remainder << 32) | number[i];

        number[i] = (uint32_t)(dividend / 1000000000ULL);
        remainder = dividend % 1000000000ULL;
    }

    return (uint32_t)remainder;
}
```

This means 513 double words.

Really it should be 512, since this already has a remainder.

## Is it fast enough?

The problem with extracting 9 digits is that it cannot be strength reduced at all.

Only 100 can be strength reduced and it generates code so bad but technically still faster. Anything requiring a 64-bit division with a 64-bit result is infeasible.

A 64-bit number divided by 1B is more than 32-bit.

An alternative is to actually use floating point. I have talked about this before. It is actually really bad for performance but it is faster than libgcc. The x87 FPU can perform division way faster than libgcc.

It is up to 90 clocks on the 386 and faster on later processors. It is quite bad but at least possible. The x87 format can easily store 64-bit values.

Multiplying by the inverse is not a good idea unless the digits have lower precision that the float itself. This is also possible if I use doubles.

I really have to use fixed point externally though, since I need to convert directly from the bit representation.

That could be done (it has a cost, though, and is really slow on the 386).

A smaller divisor could be used. Maybe there can be 16-bit divisions.

The compiler does not seem to understand the idea that after dividing something, the result could fit in a narrower type. This is to an extent because the standard works like that.

If we look at the code:
```
number[i] = (uint32_t)(dividend / 1000000000ULL);
remainder = dividend % 1000000000ULL;
```

The long division is unavoidable. It can always have a oversized result. There are ways to do this fast, but the algorithm in the worst case is bit-bounded unless it uses really large lookup tables (like in the CPU itself).

So yeah, I think using long doubles may be a good idea. A regular double can be used too.

## Switch statements

I found out that the brackets can be omitted with switch statements. I am not sure if this is standard or a GCC extension, but clang implements it too.

Here is something I saw:
```
switch (x)
    default:
    if (prime(x))
        case 2: case 3: case 5: case 7:
            process_prime(x);
    else
        case 4: case 6: case 8: case 9: case 10:
            process_composite(x);
```

It is standard, and can be used more generally.

While the above example is extreme leetcode, it does show something that switch/case is capable of. It is basically a goto label.

Omitting the braces is mostly there to simplify the grammar. Any test suite will ensure that this works.

# 2 November 2026

long double would immediately be an improvement. For testing on ARM, I can use 128-bit float. The C standard specifies _Float128 and it is available on ARM.

The problem is the frequency at which is is used. Perhaps a solution that avoids it is better?

ChatGPT said that division by 1B can actually be expressed as a shift and a division by a smaller number.

It does not help very much.

## Alternative methods

The code can be made to use only 32-bit divisions, but it generates bloated code even on newer versions of GCC.

While it is very slow on the 386, the 486DX runs at at least 25 MHz and has cache. It also runs many instructions faster and has a pipeline.

It will take at least 100 clocks on the 386 to do the more optimized method. This is completely infeasible, and floating point would actually be faster.

Not really, since it requires two flops, one for division and one for remainder.

What? Not really. It can be followed by a copy and multiplication. I would have to write it in assembly to be sure about any of this, but I have zero experience with the x87.

Precise integer arithmetic is probably the best method.

## It works!

I guided ChatGPT through some optimizations are got this:
```
static uint32_t divide_10000(uint32_t x)
{
    return (uint32_t)(((uint64_t)x * 879609303ULL) >> 43);
}

uint32_t divide_by_10000(uint32_t *number)
{
    uint32_t remainder = 0;
    uint32_t dividend;
    uint32_t quotient;
    uint32_t value;
    unsigned int i, j;

    for (i = LIMBS; i-- > 0; )
    {
        value = number[i];
        quotient = 0;

        for (j = 2; j-- > 0; )
        {
            dividend = (remainder << 16) |
                       ((value >> (j * 16)) & 0xFFFF);

            {
                uint32_t q = divide_10000(dividend);

                remainder = dividend - q * 10000U;

                quotient = (quotient << 16) | q;
            }
        }

        number[i] = quotient;
    }

    return remainder;
}
```

I tested this on a 64-bit number and it trapped the digits correctly. The code generated looks fairly optimal too.

The next part is to convert the digits. This is corner case sensitive and my last attempt at this idea was actually wrong and required "fuzzing" to detect.

A lookup table is unthinkable, because the access latency would become quite severe.

Really though? On a 386 the latency is basically nothing. It is almost as fast as the CPU, mostly because RAM wasn't that fast back then. It was only faster than storage by a small factor but with random access.

On 486 and pentium, the latency isn't that bad. I don't think it is even 10 clocks. The cache reduces the penalty.

The issue is with misalignment, which is slow. I also have to deal with leading zeroes.

## Bit blitting

Copying the significand into the fixed point representation requires a bit copy, not merely a byte copy.

What?

No, it will just be copied directly at the end. It is either 52 or 64 bits. Double actually has an implicit 1, while x87 uses an explicit first digit. I will make it work for both.

It is in fact a byte copy. Effectively a reverse zero extension of the significand.

## Small extrema

Whether I want to handle denorms or not is another topic. It isn't actually hard. We add more bits to the fixed point number and just normalize it.

Technically, to be standards compliant, I actually need to implement that too. It isn't hard though.

This unfortunately requires O(n^2) multiplication. The worst case is several hundred thousand multiplications. This has to then be repeated.

This is extremely slow. Is a division by the inverse theoretically possible.

ChatGPT says that for small multipliers it is actually possible to use carry propagation. So that makes it feasible.

I will integrate these functions into a library for fixed point arithmetic. They will be useful for strtod.

strtod will probably be full of corner cases and other problems. The best way to approach the standard behavior is to store the float in its exact precise form. I can convert every digit that could possibly be significant in the result (in the event of extreme inputs).

I may implement this as a header only library that could also be "instantiated" if needed. It should not need much memory usage.

# 3 November 2026

## Optimizations for the conversion algorithm

I think ChatGPT got confused when I said something about leading zeroes.

By that, I would refer to not bits, but leading dwords in the array.

For multiplication, nothing can really be done. But for division, I should skip any zeroes because they will not contribute to the result.

I am not sure what the concrete numbers are.

In theory, this could be a lookup table to avoid iteration.

It could also work for the multiply loop. A LUT can be generated in Python.

It would have to be based on an "upper bound" or something. I don't need t skip all zeroes.

An LUT would be quite large though, maybe 2K bytes. I can just use iteration.

I can also use "tracking" of the zeroes to make it basically free.

> Try to use less functions. The code for division can be used inside the converter.
> Do I have to do that? I can always keep a pointer and check these incrementally.

Multiplication also accumulates zeroes at the least significant bits. Not very fast, but it makes a difference.

## Further improvements

The multiply loop for the fraction will use a higher multiplier because I will use the "zero limb propagation" to improve the performance over successive multiplications.

10,100,1000, and so on accumulate trailing zeroes.

Does this actually work for multiplication?

Yes, it does. That is why things like multiplying by 0x01010101 work, and why changing one of those bits to zero also does.

## How to split fraction and whole

There must be two functions for double and long double.

It does not strictly need to work like that though. My goal is to provide bits where the float does not have them.

However, I do need to implement component splitting. On x86, I only need one.

Well, in that case, I can in fact just write one. But the x87 format has some special features.

## The x87 format

It has an explicit whole component whereas the double format has an implicit always-on bit.

TBH the x87 format is kind of easier. It can in theory have bizzare forms that are technically still valid, but the FPU basically eliminates them during load and store operations.

Wikipedia has a table of special values. There are pseudo-normals for instance, although x87 doesn't actually generate them. There is inf and NaN which are special cases of the exponent field.

There isn't any "splitting" expect copying the significand. For x87, there is the integer bit. It is always added to the value.

If the significand has bit 63 disabled, it is a denorm.

# 4 November 2026

## x87 format

It is non-negotiable to use bit-level hacks. It is 80-bit so it must be packed or copied into a structure (preferable).

I will test this on qemu. Does it have accurate emulation?

Yes, qemu uses full 80-bit softfloat emulation. So it is viable for the conversion routine.

If I want portability, I can always do another routine for double, but only long double actually matters. It is what x86 uses internally. C89 always had the long double type.


# 5 November 2026

## "Splitting"

The x87 format is essentially a 1.63 fixed point format. It is then raised to a power.

That isn't what I want though. I would prefer to have the fraction where it should be. The format is not technically fixed point, but an integer representation.

The whole component includes the integer bit for all normalized numbers.

Why don't I use a fixed size array? Slightly over 4K is not a huge problem, and VLAs are less portable. It does make it possible to perform one single unconditional copy of the entire mantissa into the representation.

That would be about 4933 characters for the string buffer, but it only tkaes 512 limbs to store a normalized value.

For a denorm we need two additional ones.

It can be copied into a direct fixed point representation since I can use two limb arrays. No.

## Extrema and small numbers

If the exponent is in the range `[-63,63]`, the number is not extreme. That means I can perform an optimized conversion for the common case. Both components can be made to fit inside 64-bit integers that can be then converted.

The logic is still basically the same. Even fractions have the J bit enabled.

It doesn't mean anything. It is effectively just part of the mantissa. THe difference from double is that it is explicitly encoded and the exponent is adjusted for it.

It does not mean anything that the number is `1 + frac * 2^exp`. When we convert it to the base-16 format, that bit is always the first.

The exception to the normalization rule is obviously zero. If not normalized, we can just conceptually normalize it (counting leading zeroes) and place the rest where it should be.

So it should not even matter. Any positive non-zero number will have the integer bit turned on.

The closest approximation of pi is:
```
4000c90fdaa22168c235
```

* Exponent: 1 (biased from 16384)
* Significand: 1100100100001111110110101010001000100001011010001100001000110101

The 3 in 3.14... is the leading 11. One of those bits is the so-called J bit. It is actually more logical than doubles, which is why I intuitively chose to implement long double first.

Basically, if I want to interpret the exponent as the location of the dot, it is offset by 1.

For the number 255, I get the mantissa `ff00000000000000` (tested on x86).

The point is that it is quite simple. 0.5 is `8000000000000000`.

# 6 November 2026

A function is causing a segmentation fault that shouldn't be. It crashes on entry, before it even touches memory.

Maybe the call stack is corrupted? I would not assume miscompilation first.

No, it was a mistake, now fixed.

## Fixing it

The multiplication algorithm may very well be wrong since it does not return reasonable results. I do not remember testing it, although the division one certainly works.

If it is wrong, I will cerainly fix it, since it will break the rest of the algorithm.

It seems to be correct.

It doesn't seem to be trapping the first digit.

In that case, it may be due to incorrect copying, since the double format has the implicit bit but x87 does not. The invisibility of that bit is the reason why I cannot seem to trap it.

However, the algorithm is right. That isn't the issue. It is probably due to the copying being wrong.

That is probably the case.

None of the limbs are non-zero. I need to review the code.

Bit copy is correct, I just tested it separately.

## How to copy correctly

First of all, I need to filter the fraction component. I have a case where it is too big and so the fraction is zero. What about a fraction that is very small?

What I shift from the significand, I must give back to its position.

Okay, I can said insane nonsense that contradicts correct things I have said before. To be clear, every normal nonzero has the J bit enabled. It is practically irrelevant except so far as the decimal point being offset directly after it. I have demonstrated this and tested it too. It is actually an easier format to understand becuase it does not have the implicit convention.

That means it is CRITICAL to not mask or remove the whole bit. Doing so will destroy the number.

The solution is to split. Then the normalized value can be copied easily. But split the number into the whole and the fraction. Then there are more guarantees to work with, and I don't have to check things.

There are extrema in which the exponent tells us that one of the parts is zero. In that case, we set the significand to zero (the rest should not matter at all).

It should be possible to do it with float itself. The extrema are two cases but for the rest, the integer component can be represented in 64 bits. Can I use subtraction without loss?

Okay, but do I really even need to care about non-extrema at all? I should be able to use trivial digit-peeling solutions if the number is non-extreme, and if it is, the number has only one meaningful component that is normalized by hardware.

I hear that some algorithms use division by 5. This makes sense because it can be then converted after. If base-2 can be converted to base-16, then the same principle should hold for base-5 to base-10.

I tested this and confirmed it is true. I can generate BCD and then iterate over them to accumulate the components. It loses no accuracy and generates to decimal trail.

An example of this affect is the following:
```
printf("%.10f\n", 30332133.0 / 10);
```

No it does not work. Counterexample:
```
printf("%.10f\n", 30332133.0 / 5);
```

The whole component is just a 64-bit integer and can be casted.

It is multiplication by 5 that works without loss.

# 7 November 2026

Why bother though? The operations should be without loss.

I would need a concrete example.

Example:
```
printf("%Lf\n", 0xFFFFFFFFFFFFFFFFp0L);
```

This number is printed exactly. It is the largest unsigned 64-bit value.

What? I was over this. The whole component is just casted.

I am talking about the fraction. Is there inaccuracy from multiplying?

The answer is that there shouldn't be at all, so long as there are bits to represent it. If there is a whole number component, however, there will certainly be loss.

The operations on x87 are based on IEEE and they are essentially binary multiplications.

However, I probably don't have to digit peel using float anyway. I can use simple shifting.

For extrema, I can rely on a normalized integer or fraction being copyable to the big integer.

Can I losslessly subtract the whole component and just have the normalized fraction?

It should be completely without loss. I can ask an LLM about it, but it is basically just binary subtraction that should result in zero, and the normalized result will be successfully split.

There is never a need to convert both the fraction and whole because extrema have the decimal point outside of the number itself.

Splitting only matters if there are both components, and only has to be done for extremes.

## Multipying by 10, does it work?

I may ask ChatGPT about this, since I am quite sure that splitting works fine.

Is multiplication by 10 accurate?

As in, the bit-relative movement of the dot? Probably not.

If I split it though, I can perform chained multiplication with fixed point, but in a more restricted context.

IDK, simple digit peeling is concerning and could have off by one corner cases. It is usually better

Multiplying be a whole number should incur zero loss, but there could be a case where it does not.

I can subtract what is being peeled to never lose any bits. It is, however, not very fast.

I can also perform multiplication by 10 with carry propagation to avoid any flops at all. It requires 3 DWORDs or 12 bytes. It can even be done within the registers. The code I have can be adapted to it.

Once splitting is done, I can easily fit it wherever.

Actually, there is no need for carrying out to another one. THat is done by the procedure.

For integer conversion, I should mention that it is possible to do it for 64-bit and 32-bit conversions. Only being able to return a 32-bit result is more of an architectural limitation of x86 and can be bypassed by using long division methods, since the divisor is still 32-bit.

It isn't that important right now, though.

I can use repeated multiplications by 10 to peel the digits with no risk of loss using multiplicative carry. This phase is not concerned with precision and only exists to accurately stringify the values.

I also do not need to allocate memory for any of these values. In fact, the result can be in the output structure.

Also, any memory allocation should be eliminated from the interface. There should actually be an dtoa function, along with perhaps ldotsn for scientific notation. If memory is allocated, it should only be temporary.

The new structure will be:
- convert_average
- convert_small
- convert_large

## The multiplication loop

I will convert each digit, but this requires a different method of conversion.

It isn't a big deal. I would allocate a sufficiently-sized buffer and start writing things relative to the center.

The fraction converts forward, the whole converts backward.

I should actually use two buffers, since I need to anyway. They should both be 20 bytes including null-terminators (then I use strcpy or strcat, it isn't that performance critical).

The actual bound that goes out of range is 64, since it would require 65 bits to store everything. I should mention that %a does not give the real binary exponent.

## The data flow

It will be like this:
1. The float
2. The temporary character buffer, and pointer/size (or maybe ptr span) for both components
3. The final output to the printf buffer

The second is easier if I condense the whole process into one function. I should probably use sizes so that memcpy can be used.

It is possible to know how approximately how many limbs and how many charatcers are needed, but I want to focus on a correct solution before the efficient one.

If I output a decimal point in the intermediate format, it is fine, since it makes it easier to handle %f. For %g I think I have to count digits before the decimal point, so I should use the standard decimal format but with leading and trailing zeroes possible.

Each printf conversion type has non-trivial rules that I want isolated from this.

## Continued

The number can have leading or trailing zeroes, and it will have a period. This is important for converting to exponential form, and also for rounding, where a zero must succeed a precise value to decide if rounding is correct.

Rounding in base-10 is not the same as rounding is base-2. It requires iteration too to perform an addition with a carry.

Is there another way to round? No.

Rounding is required by the standard. I won't bother to consider fenv since glibc doesn't do it either.

## Are my assumptions valid?

Consider:
```
printf("%.80Lf", 789.55L);
```

My float formatter does not print this exactly. glibc outputs this:
```
789.55555555499999997870474999217549338936805725097656250000000000000000000000000000
```

This is much longer than what I got.

I suspect there is something wrong with the fraction extraction method. It should be without loss of any kind.

Maybe, but that number is very long. The tail is 52 characters which far exceeds what a 64-bit value can represent.

I think the problem is tha this number would be considered extreme.

It wasn't though, and I could not have converted it correctly.

I think the root of the problem is that 0.5555 is not accurately represented in the float value.

Well, mine is not "wrong" but one must understand that the decimal digits that the number should be converted to don't actually live in the significand in any way.

It is just an approximation of sums. 1/1, 1/2, 1/4, 1/8, all multiplied by the bit and added together.

Do these numbers incur loss in decimal?

They do not. They are all stored exactly, and are representable exactly in decimal form.

The solution could be to add more bits.

It doesn't seem to work, and it actually shouldn't either.

So what is the solution?

I don't think the approach I came up with is necessarily "wrong" but it overlooks the important property of base-2 to base-10 for fractions.

I can of course give up, since it may take a lot of memory to perform for values that are not even significant in calculations.

Fixed point isn't the issue here. What needs to happen is addition with carry. That means precision will be important for performance. We cannot feasible convert the whole number since that will be quite costly.

How do I even do that though?

Whatever I do, I only have to do it once. I could even cache these values.

> Reverse the bits and reciprocal?

Reversing makes no sense, but I suppose I can perform a reciprocal operation on the sum.

Is the idea to somehow turn the fractional component into what it is read as?

I could divide 1 by the significand, but that is already what it represents, and will just be the same as fixed point.

This has to be done correctly.

## strtol

I should go back to this function. For printf, I think the whole is more important than the fraction, but if there is an reasonably simply way to get a proper decimal result, I should do it.

Writing a C library in general is not that hard in 2026 because of genAI but also because there are countless open-source implementations of it, and the C language and library standard are over three decades old. It is basically boilerplate that has been done countless times.

POSIX is more complicated because it has regular expressions, but those are such an old technology based on very fundamental computing concepts. What benefit comes from doing them again? Nothing, besides at least having them.

I considered simply porting a library like newlib for example. In fact, I can always do so since it will obviously be more complete for porting certain software.

In theory, musl can also be ported with significant changes and partial UNIX compatibility. I believe it works on macOS and BSD.

The point is that writing a C library isn't very interesting and has been done many times. But it is necessary for OS/90 and its goal of originality.

Ultimately, we are all bound to externally-imposed standards so it is what it is. Once that it done, creativity decides the rest. And I have had quite a time that I do not at all regret trying to piece together the standards that made DOS and Windows.

# 9 November 2026

## GOT IT

ChatGPT found that the error was in the loop iteration statement. I wrote it as a termination condition instead of the continuation one, for some reason.

However, the results look completely correct. The only thing left is rounding.

Rounding is required by the standard. It is technically different between exponential forms since the decimal point is placed differently.

The one corner case for the exponential form is 0.0 but that is all. Any other nonzero can be normalized and then rounded as needed.

## Next step

I need to get the large integer formatting to work.

Numbers are generated but they seem to make no sense.

It was a misintepretation of the offset that I should copy to. I added -63 so that the base bit is the actual start of the number. I should probably do the same when I get to small extrema.

I validated the whole thing, and LDBL_MAX and DBL_MAX are both printed correctly!

The next step is to print the fraction correctly for extrema.

What is the location of the fraction?

The problem may not be that. The fraction requires a lot more digits for safe conversion, so it looks like a stack overflow.

It requires WAY more characters. About 16,400 characters are needed.

However, this is only needed if the type given was long double. If it was originally double, then we do not need nearly that many.

Floats can be way smaller than larger due to the scientific format they use.

# 10 November 2026

## Where to copy the float fraction

The number 0.015625 is considered extreme and is exactly represented.

What does the exponent represent? In this case it is -6. The significand is 0x8000000000000000.

> I have some regression issues. I may need to start doing version control!

Okay, I modified the wrong thing and it broke integer formatting, now it is fixed.

The conversion LUT appears to be wrong or the code using it was. I fixed it.

Do not guess it. There is a correct formula.

First of all, we want to offset based on the last bit.

# 12 November 2026

## strtol

How can I detect overflow before it happens?

It can be done by considering anything too long to be an immediate overflow, less than the maximum to not be one, and equal to max length for the base to be possible.

If an overflow may occur, then I have to check it in a certain way. I could use repeated divisions by the base, but this is extremely slow on 32-bit systems.

The better way is also slow but digit bounded. Basically, perform a lexicographic comparison with some precalculated strings, but binary and hex can obviously be simplified since they are repeated. In that case, I simple check if they are all 1 or F respectively.

This is annoying but actually makes the loop faster and branch prediction improves.

libc will almost always be dynamic linked. In fact, some Linux systems and also Solaris discourage or even prohibit the dynamic linking of the C library, although there are technical reasons. For glibc, the main issue is that it may dynamic link iconv for locale support.

Libraries like musl and bionic are designed to support static linking well and are designed for efficiency.

OS/90 will almost always dynamic link the C library, except the freestanding kernel part. I won't have the debate about how to name functions here.

Well, technically, if dynamic linking is the only option (as it ought to be, honestly, since static linking is simply wasteful), then I don't need to care about making the freestanding environment actually compatible with C, since the C standard defines the difference.

That, or I can have the kernel link itself, but that wastes space.

My other idea was an object file with just alias symbols.

I won't do this. The C library should aim for correctness and stability.

## string.h testing

Claude generated a long stress test file. I will give it a try at some point.

# 13 November 2026

However, it uses some extra functions.

## Results

I got the CRC-32 hashes of the buffers. All were zero initialized.

amd64 glibc: `92C1F218`
macOS libc : `92C1F218`
Old DJGPP  : `92C1F218`
i386/glibc : `2FFF7F66` (using qemu-user)

I have no clue why i386/glibc return that instead. I zero filled the buffer but it seems that it is done by default anyway.

Whatever could have caused it is irrelevant, I will go with what the majority are returning for that specific test.

This requires many more functions to be implemented and tested in isolation.

It is unfortunate that I am writing a C library and not an OS.

Static linking is an even worse idea when considering that CPU-specific optimizations must be avoided, or I would have to recompile entire programs in releases. I would prefer programs to work on 386 and above and the base system can be optimized.

The OS/90 base system is basically:
- Loader
- Kernel
- C runtime

Drivers are technically not needed.

I do need the dynamic linker. That can be a special program so that the kernel doesn't need to know about that.

Windows implements it in a DLL.

This is something I have not thought of before. The kernel can perform the tasks associated with DLLs.

There is, for example, the dependencies of the DLL. The correct way is to handle it as any other ownership problem, and that is a directed acyclic graph. RC can be used too, but can have problems with strong reference cycles that cannot be permitted.

That means if two DLLs depend on each other, they can be removed.

I can use a matrix to maintain the edges. It can be purely bit-based.

If I allow 512 modules, I can represent the edges with only 4K of memory.

That actually exceeds the maximum number of files under DOS, although the FS won't have such a limit, technically. So 256 is more reasonable (and easier to allocate). That is 1K.

To decide if a module should be unloaded, I can look to see if it has any active connections and remove it in that case.

There is one additional thing to consider, and that is other nodes being deallocated as a result of that. This may require recursion.

Then I will have a table of entries for the modules themselves.

In OS/90, everything is a module. They can include each other. An executable is just a DLL that exports an entry point, although this requires special handling.

## POSIX compatibility reviewed

OS/90 will be able to compile itself, but it is an appealing idea to have programs like grep, bash, and more run natively. This requires a high degree of POSIX support. It can actually exceed DJGPP since it will be a multitasking system, and it can also support pthreads.

This can make OS/90 a drop-in replacement for DJGPP. In theory, it could even be used to run one single program, as a bloated DOS extender, basically.

It is not easy, though. It requires implementing things like glob.h, and possibly regular expressions.

Yes, POSIX comes with a regex library. I don't have time for that.

DJGPP can port UNIX programs to DOS, I will ensure that they can run.

# 14 November 2026

## Module dependency

> Is it actually acyclic?

No. It is directed only. Obviously it is not a DAG. Maybe xor ownership like in the Rust borrow checker is DAG, but this isn't. They explicitly go in circles.

Should executables actually be modules, though? In some way, they can be. But they do not necessarily need to exist in the graph. Every time the DLL is dereferenced (on program termination or explicit unloading for rtl), what happens?

Yes, it definetely needs connections so that we can see the module dependencies, even if executables are probably not depended on. Technically, they can be, so I could make executables also perform the task of libraries. USER.EXE is one example in Windows. It is actually a library.

When a module is unloaded, it stops depending on any other libraries it previously depended on. Unless I traverse the dependencies and make it depend explicitly on them, this may be complicated. Making every indirect dependency explicit is not a bad idea but may be problematic when libraries start doing runtime linking.

What does a directed connection mean? It can be "depends on" or it can be "included by". They should be interchangable.

Modules should not reference themselves. This serves no real function and would not be allowed by the clients.

> It can serve a function. If a module wants to unload, probable an executable, it can create detatched portions of the graph.

Why should there be circular dependencies? This makes it way harder to unload modules. They should be eliminated.

If A depends on B and then B depends on A, it should be stored as A depends on B.

Is there a way of detecting cycles?

There is no need. I should be able to collect and unload libraries when they stop depending on each other due to being unreachable.


## Recent Changes

- strcspn added and tested
- ctype.h split into separate files
- ldiv and atol written as simple assembly aliases
- atoi and atoll return as independent functions

I have been working on the int reader too.

Using multi-precision arithmetic is fine for read int. It reduces the size and complexity. I can do it with helper functions.

## read int

I have 25 test cases for strtol and the others passing. Both the glibc version and mine pass these tests.

# 15 November 2026

I am not done testing it. 25 cases is not enough. I will add many more before I integrate it with the repo.

I added 10 more tests and they pass for glibc and OS/90.

## Should I use restrict in headers?

It is technically a macro that may or may not be defined. The possibility is that it improves compiler diagnostics in certain cases.

I guess I will keep it, although it makes headers hard to read.

## Hiding definitions in freestanding

In freestanding builds, nothing outside of cbase will be available. In such a case, I can tolerate an undefined symbol. So I think avoiding definitions is not needed. I highly doubt even the BSD headers do anything like this.

The alternative is to have hidden headers for both, but I won't bother.

If someone wants to use something like `_Exit` or strtol, they should provide the necessary support for them to work. The definition does no harm.

But the object files never get linked from crt.

## How to do files

I want to be able to write freestanding stdio routines and test them with any concept of a file, which can include memory buffers. I can also support the memory stream functionality of POSIX.

I will only implement a very small subset of POSIX functionality. I will say this, regex is a very fundamental feature and not THAT hard to implement, but I have to keep in mind the complexities of however regex.h does it.

Regular expressions are a left-recursive language and can be compiled into an FSM (usually NFA).

### File IO

FILE will have to include some fields required by the standard. Most implementations use callbacks for read/write/seek.

This makes sense because POSIX has memory streams, which have a different method of doing that. There is also the buffer. I think 1K is the common size. There is a default size specified by BUFSZ.

> Some headers may implicitly grab the FILE definition without including stdio. That is something to be aware of. I may need a header for that.

### ungetc

This function was originally designed to implement scanf and other lexer-like functions.

Basically, it allows one character (at least) to be put back into the stream. The effects are discarded by file position calls.

It is necessary because it is necessary to look ahead at the next character when parsing things like numbers. However, we don't want to have already read the next character after it, but allow the loop to handle it.

# 16 November 2026

## The filesystem

OS/90 will absolutely need a filesystem and also a VFS to manage block devices. It will have to use DOS network redirection and patches on the CDS array in order to function correctly.

However, I need to be able to test the filesystem as a library.


## Header library?

I can make fat.h a header library. It can be used to build something like mtools and easil integrate with other projects that require FAT access. It can also work in other people's operating systems. The caching will also be specifically optimized for FAT, which is good.


## ATM (quick note)

I want it to be portable to UNIX so that more programs can use it.

## FAT

The DOS interface uses 8-bit characters for LFN. These can be codepage 437, and they must be transcoded to UCS-2 characters.

UCS-2 is 16-bit only. It does not have surrogate pairs or multi-word sequences.

# 17 November 2026

## The purpose of path cache

What operation does this optimize?

There is the issue with the CDS. It is always a full path. There is no reason for an OS to ever hold an absolute path (in my opinion), but DOS unfortunately uses full paths.

This also imposes a limit of 64 characters.

To what extent can I avoid the CDS entirely? If I use network redirection, it should be possible to trap every access, including updates to the current directory. There is an internet callout for this purpose.

Maybe, but some operations may explicitly operate on the CDS. I could bypass the null termination, but this may cause issues.

That, or it may use the DTA address, which is just the implicit address operated on by the FS call.

However, the calling contract is a 64-byte path for the old DOS calls. The LFN version can go further. The call will simply have to fail if a 64-byte path cannot be constructed.

The LFN-compatible call allows for a proper context to be maintained.

The CDS would have to use normalized 8.3 names.

Regardless, I have to maintain a state for the directory. The Correct way to do this is the cluster only.

Changing dir is completely reliant on the dscache though. The only purpose of caching paths is to optimize the calls that specifically do that.

There is another use case, which is full paths that are found in the environment.

I don't think it is that important. The LFN API will be in the VFS layer and it will use relative paths. Chdir is fast enough (uses the .. entry).

## Absolute paths

Some build systems rely on this. I won't store any absolute paths because it takes up so much space and is rarely needed at a given point in time.

The most common operation is to convert a full path to a cluster.

However, it is one isolated case.

Perhaps, but avoiding directory traversal keeps the cache clean.

What? If I want to perform the realpath operation, I traverse up to root. If I am going from absolute to the cluster itself, then I start from the root as one may expect. The problem with this is that it is slow.

## Is swap-top any good

I want to use this trick, and I probably will in the memory manager, since it provides an extremely fast way to allocate chunks..

Why do I need that complicated solution for VFAT?

I can just move other entries ahead of the current one to the end of the directory list.

> Note that short names cannot start with space. That means the first character cannot be a space.

Compliant FAT utilities and drivers will always use name[0] == 0 to indicate that all subsequent entries in teh directory are free. Embedded spaces in the directory can be eliminated.

There is another issue though. While swap-top can be enabled by reorganizing the directory, renaming creates a challenge. The name extension precedes the main entry.

To avoid all these issues, I can also perform a total move of every directory entry, but this is VERY slow.

A long name takes up 1,632 bytes of entries. Each tail provides only 5 bytes of data because they use 16-bit characters.

It is so bad. I will avoid this entirely and just use short names and LFN will be provided using the OS/2-style approach. This will not collide with existing software. This is objectively faster and more efficient.

The ordinal numbers are still an issue but unavoidable anyway.

I can do this, but it isn't compatible with existing drives unless the LFN chain is destroyed or regenerated, but it isn't interchangable. Users often install software with LFN enabled, and that can be problematic.

What I said is inaccurate, the name in the LFN entry actually contains 11 characters. This isn't too bad.

I think compatibility with existing software means I have no choice.

The only time compaction is something to consider is when deleting an entry or renaming a long name. Swap-top isn't reliable because LFN names are variable length. In those cases, I can perform copying.

It is really bad for cache. I need to do better.

LFN is already broken to a certain extent, because if the driver is not loaded, the LFN chains can be damaged. Conveivably, a FAT driver could also reorder the entries as well.

# 18 Novemeber 2026

## LFN

Is compatibility with common software that important? OS/2 used extended attributes for names.

Interchange of files with differences in LFN configuration are always a problem. The only question is whether what I may do causes more issues.

LFN is basically required for building GCC. Maybe old version could handle truncation, but modern ones cannot.

Also, swap/top would destroy any existing LFN chains.

The operations that cause the most trouble for LFN are renames and deletes.

Why put LFN entries first? Why not last?

Doesn't help much.

I can handle incompatibility by allowing true LFN to be converted into the form used by OS/90. But like I said, this is incompatible, and fails with external media. I have no choice but to use true LFN, which is garbage but still the official way.

Maybe, but floppy disks were basically never VFAT since they were formatted before Windows 95 introduced LFN.

Just implement LFN.

For optimal space allocation, I can keep a list of the directories to find places where I can insert LFN entries.

Why avoid linear time allocation? I already have to scan the directory entirely. Yes, every single entry. I can afford to allocate space in the dents.

Fragmentation becomes a problem with LFN, but it is actually manageable.

There are 13 characters in a single LFN entry. That means it takes 20 entries or 640 bytes for one file. I should not use alignment or actually reserve that much, because the cost is massive.

> Does not following the standard matter that much? OS/2 didn't use it but it supported the LFN API. OS/2 also used HPFS. I am thinking mostly of the inability to use software installed with LFN turned on. It is an inconvenience for the user and I would rather it be mine instead.

If PATH_MAX gives 256 characters to the path without the leading slash, is there any reason to support such long names?

If I allow 15 LFN entries followed by the dent itself, I can align them by 512 bytes (sector size). This limits them at the software level to 195 but I don't see it as a serious limit and it will just give an error anyway, unless I do truncation (BAD).

This means that every LFN entry is aligned at 512 bytes in the directory entry, so I can easily know if I am looking at one by checking the leading entry.

This makes renames not an issue, but deletion still is.

Deleting leaves a 512-byte hole, so what can I do about that?

512 bytes per files seems like a lot.

# 19 November 2026

## Memory traceability

Memory blocks should be given names like the DPMI 1.0 shm API.

This is purely for convenience, so that users can see what is consuming the most memory.

I will have malloc in the kernel, and it will provide certain alignment guarantees.

The issue is generating this string. I may want to have the string change depending on the PID, program, etc. This can be done with printf-like options, but it cannot depend on any arguments since there aren't any.

For example
- `%i`: thread ID that allocated, or 0 for kernel
- `%m`: module name
- `%s`: section name

But how would these be determined?

> I can also use address space manipulation but for the directory if I want to avoid copying. Aligning long entries has its benefits but it hurts cache locality substantially and may require more seeking. Most of the data inside the cached sectors will be useless.

> I hate LFN so much. It should be avoided. The alternative is to either invent a new OS/90 filesystem (I still need fat anyway), but I still have to use FAT at some point so there is no reason.

Using an alternative method can work but is incompatible with existing software. This may not actually matter since OS/90 can actually be used to build OS/90, which includes GCC. We need a previous binary to boostrap the system.

I can also develop a driver that implements my version of LFN and have it run on DOS. Again, not compatible, but it won't matter if someone just uses that, even on DOS, so any files they have installed will conform to my format and work for any DOS software.

The names of the files would follow the truncated numeric tail format. The number used actually doesn't matter.

The tail can identify an index into the LFN table. However, I will intentionally damage existing LFN names.

## Am I happy with printf?

Most implementations try to be "proper" and they have a concept of a FILE just being a place to put characters to. This is fine, and OS/90 will use that too.

# 22 November 2026

The 512-byte name thing isn't that bad, actually. It isn't much compared to the file itself in most cases. How large in an inode on most UNIX systems?

They are probably about the same size.

Technically, inodes and the NTFS equivalent are not possible on FAT, since defragmentation can change the cluster index. It is close and DJGPP models it this way, but they aren't the same, because inodes are idempotent for the duration of the file's existence.


# 30 November 2026

## Running tests

I need to make testing more automated. There should be one script that runs every test. I can also make tests a requisite of a successful build but that isn't usually done on big projects.

Normally, there are bots, which can be AI agents, that run tests in a loop in case one developer causes problems, to avoid broken releases.

I am interested in having a test harness that works like this:
```
./strtoull "18446744073709551615" 10 $ULLONG_MAX   0       20
```

Or I can read from a CSV file. Regardless, if I can separate tests from code, it would be interesting.

One problem so far is the whole naming thing.

I can actually use an auto-generated header file and a list of functions. If I add or remove one, I will rebuild the C library.

Anyway, testing by building the module as a program is very easy to do. It just doesn't fit every situation. For example, the string functions.

In that case, the integrated test suites are just fine, and they work the same.

Also, function naming can be avoided as a problem with the header solution I mentioned. The function list will be hand-written. If there are functions there that don't have a file associated with them, I can output a warning or error.

## Building and running

I would prefer to eliminate the idea of running anything on macOS. It should only every build and run on a system with a 32-bit userland, emulated or otherwise.

I am fine with using a 64-bit cross compiler to build 32-bit code. I also need the ability to compile freestanding and Linux hosted code.

I will start developing on docker exclusively going forward.

I would like to, but bochs is not very usable. So I can instead use docker for the build system.

However, I cannot run commands directly on the container.

# 1 December 2026

## Why other compilers are problematic

The #1 issue is the ABI. Problems include:
- Passing and returning float differently
- Using registers to pass and return structures or using a pointer
- Structures may have inherent alignments like 4 or 8
  - In fact, there are compiler options that affect this in Watcom
- Bit fields are totally non-trivial although not that bad
- Old compilers often lack compatibility with different ABIs

Watcom is by far the most feasible because it has extensive ABI interoperability. It behaves like a Microsoft-like compiler.

It allows creating a calling convention at compile time that is exactly like the UNIX ones using pragma aux.

However, structures and bit fields are not the same and there is no way to make them SysV-like.

There are other old compilers out there, such as old versions of Amsterdam Compiler Kit, although I am not sure when they added 386 support, and it probably lacked many extensions.

# 3 December 2026

## Freestanding compilation for tests

I should be able to call everything without changing the names. To run automated tests, I could use a freestanding compilation.

Text output can be done without printf.

That means I can test printf using the custom memcpy.

## The idea

Using a freestanding environment to test OS/90 libc is very interesting. In theory, it could even be adapted to i386 Linux, though I would rather someone else do that.

OS/90 libc has value for Linux and other operating systems, although likely as a strictly static linked library. It is very minimal compared to other implementation and will likely be comparable to something like musl or uclibc.

If I could compile Lua, nano, vim, or some other large project with the OS/90 clib it would be a very good way to test it.

The problem with it is that it's fully ABI-incompatible with glibc and musl, so other dynamic libraries that use definitions like `FILE` will completely fail.

However, the idea of using a freestanding emulated environment works fine for me. I won't use it as a workspace, but to run automated scripts. It keeps most of what I have except printf (which cannot be debugged by itself).

## ABI concerns

Why would it ever be a problem? FILE is always accessed through a pointer. It has changed in glibc before. I presume it changed with C95 when they added orientation.

# 4 December 2026

## Header files

My header files will also be tested.

The issue so far is that I cannot test printf using printf in the environment.

That isn't entirely true. I can use basic functionality. It is just a function call. However, it needs a support function to output to the console, which makes it non-portable or dependent on another file.

I would write a library that makes direct Linux system calls for testing only. It can have routines for printing integers.

## Big integer arithmetic

How is this going? I had it partially working and then started getting strange results.

printf needs floating point support and full compliance.

## What is next?

I need to set up the clib testing. There are two parts to the C library. One is cbase, which is an archive that is linked to produce the DLL and the kernel library.

The kernel does not allow floating point. Anything that uses float will have to be built differently or not at all.

## printf

I don't like how big printf is. It is a very important module to optimize because it will be part of the kernel (size importance) and also is used heavily by hundreds of common programs (speed).

A modern compiler generates about 5k. An old one is about 6K (I think?).

It really isn't that much. Size optimization lowers it to about 4K. That is barely anything in the grand scheme of things.

### Test bench for it

I don't like having it in the code too much. A script can hold the tests, but they do depend on definitions with some arithmetic... so no?

Integrated tests are a good thing and should not be avoided. Rust, D, and Zig both adopt this because the tests ARE documentation.

The C library is special because it is meant to be very stable.

## The culprit

The switch/case table is terribly optimized! 91 entries, for a total of 364 bytes!

It isn't that bad compared to the rest of it but it basically does nothing useful and wastes a lot of cache if anything.

The alternative is to use a state machine style approach.

The grammar of the printf format is a regular language, and can be expressed as a DFA or regex. It goes like this (not regex):
```
[space][+][-][0?][padding][opt-dot?][precision][length-mod][]
```

Anything else is technically UB, so I don't care what it does.

This can all by done with if-statements, is just as fast, and the compiler can generate good code easily. Plus, no loop!

None of those elements will appear out of order, so the loop and switch/case is pointless.

I will push changes so far and begin a partial rewrite (some things will be reused).

I have to correctly handle flags being in different orders. Perhaps with a goto. For example:
```
% +i
%+ i
```

Both should be correct, although space doesn't do anything. I have plenty of test cases that harden against non-standard behaviors.

The result will be smaller code that is likely faster too, and it will be easier to understand. if-statements are fine. Use the tool that completed the task.

## Success

All 132 tests worked. I only had to correct one issue.

## Other ideas for printf

Why do generators always output at least one zero?

The way that printing nothing is handled is very fragile and probably best avoided. It is a hack I introduced to pass certain test suites.

In fact, the current method is totally redundant:
```
if (HND_NOTHING_WHEN_PADD0_AND_VAL0(fr->fmtspec) && fr->val.ull == 0)
{
  first_char = b + SIZEOF_B;
  goto end;
}
```

Is it though? It is more an issue of the default padding.

Also, handle nothing is a strange idea because the %i modifier just prints the sign when the precision is 0. That means it needs special handling.

It is more about handling a required edge case. For octal, it uses the # option to print zero even if precision is zero.

So I can either do one check or I can do multiple.

## Missing tests

I don't have any that test `%.*s`.

I added some. Now I need to reformat Claude's comments in the test cases.

# 5 December 2026

I want to make the operating system, not the C library. However, one is a prerequisite.

## Organizing the C library

Most C libraries use multiple directories. Nearly all in fact.

Usually it goes like this:
```
stdio
stdlib
string
regex
dl
```

glibc and musl do this. What about watcom?

Yes, it looks like that too.

So I should consider using subdirectories.

## stdio

stdio does not actually require an operating system or system calls because C defines `FILE*` as an abstract data structure.

However, creating and accessing FILE objects requires memory allocation in practice, which requires an operating system.

If I call printf, where does it go? Or fopen, where does it get a FILE object from? This has to be defined by the OS, but is irrelevant to the stdio implementation. There is only the basic structure.

There are embedded C libraries that allow calling printf. The user has to decide where the output goes, which can be a UART or text terminal.

## Structure of FILE, ungetc

So far, I have this:
```
typedef struct {
    unsigned long   __fpos;
    unsigned        __eof:1;
    unsigned        __enbuff:1;
    unsigned        __iobuff:2;
    char*           __buf;
    char            __pushback;
    unsigned short  __dos_handle;
    unsigned long (*__op)(unsigned, ...);
} __FILE;
```

I wrote it without thinking much.

### The ungetc function

ungetc does the opposite of getchar. It puts the character back, such that a subsequent getchar will read it. It is used for lexing inputs, where peeking ahead is necessary.

Does it affect other functions?

For binary streams, it decrements the file position. For text streams, it is unspecified until the pushed back character is read.

Technically, this doesn't mean that much.

The pushed back character is also discarded by repositioning calls.

Does it affect the other calls?

Yes, it does. fread is affected by ungetc. One can think of it as being an extension to the buffer.

Does the standard concretely define the buffering types at all? I think Windows doesn't support line buffering at all.

No, it just says what is intended, but it does not require the behavior. stdio can work in systems that don't even have actual files.

_IONBF can be "flush immediately after write". However, it is allowed to be passed a null pointer as a buffer.

## `__restrict__` should be pruned in headers

It adds very little and makes the headers harder to read. Non-essential restrict qualifiers should be eliminated.

For the function signature it adds next to nothing except maybe compiler warnings. It also has zero impact on code gen for callers.

So some functions will keep it but if it impedes on readability, I can remove it.

Maybe, but is that compliant with standards?

I will instead remove argument names.

# 6 December 2026

## C library

How do I handle float-dependence?

### The idea

I will use external functions for everything float related. printf itself will call them. That means float formatting for hex is also done outside.

One folder will contain anything that is float only.

If float is disabled, the calls will be replaced with dummies that do nothing.

strtod and strtold will have to be in this folder.

## How to move on to the kernel

printf is already production-ready for systems development. It has improved with the new test cases and faster reading of the format string.

The string and memory library is another issue. Some functions are tested and working, especially if written in C, and the assembly ones are mostly not.

Claude wrote a stress test program, but it uses some functions I have not added yet. They have to be.

I don't currently have memmove.

## memmove

The idea is to fall back to memcpy if the overlap is not a problem and maybe use a different slower method otherwise.

Non-overlapping copy is the same as memcpy.

If we copy the block forward, we have to use backward copying to avoid overwriting the source.

If we copy the block backward and it overlaps, we should be able to use memcpy, even if technically undefined.

Detecting the overlap and also the type is expensive, but memmove is expected by developers to be slower.

## ATM

I have a lot of different ideas for ATM. I should probably write them all down in one document.

One idea is to use immediate mode and other means of making TUI programming more convenient using the performance savings of a TUI. Internally not much changes.

I also want it to work on the UNIX terminal.

# 7 December 2026

## ATM continued

I would just use retained state. Immediate mode is slightly experimental.

More thinking will be required.

```c

static void program_main()
{
   struct desktop_win* dw = 0;
   struct client_area* cl_area = 0;

   dw = deskwin_create(10,10, 30,20, DW_CLOSE | DW_MIN | DW_MAX, "Example");

   cl_area = deskwin_get_client_area(dw);


}

int main()
{
   atm_init();
   /* These may need to have a hierarchy, like a tree,
      so that they initialize correctly. */
   register_main_loop(program_main);
   atm_fini();
}
```

I will use retained state. It is easier to optimize.

ATM will take inspiration from JavaFX and include things like:
- stack pane
- grid pane
- anchor pane
- anchoring in general

I can also use some kind of DOM-like object model to add appendages to window or rectangle objects. It could in theory be serialized from the disk like resource files.

This can include interfaces with stable ABI.

# 17 December 2026

## Overlay filesystem

I can support the most basic form of FAT and use an overlay filesystem.

Names can reference inodes that are index by something resembling the $MFT in NTFS. I can also hash the real name of the file into the extension using base36 encoding.

I would prefer a different encoding with at least the 16-bit range so that I can use CRC-16.

# 29 December 2026

An overlay filesystem is a better idea. LFN is widely supported but is very inefficient due to the 16-bit null-terminated encododing.

The hypothetic structure would include:
- inodes for unique identification
- Real file names stored inside a file in no particular order
- The physical file names can be encoded as hashes for faster lookups.
