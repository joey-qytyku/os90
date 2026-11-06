# Journal Volume 2, September 10, 2025

Feb 24, 2022 at 3:54 PM was when I made the first commit (this date is very ominous). The actual name OS/90 came at least weeks before that. I had my first and oldest laptop back then and I haven't checked when the files were created yet.

Over 3.5 years of development. At this rate though, I think I have a good strategy and know much more than I did before. I hope I can release a finished product of some sort before 10 years or something.

Not that it really matters much. OS/90 in its current planned form is really nothing close to how I could have imagined it during junior year of high school.

I was actually 16 when I started this, and did OS dev and assembly stuff when I was 15.

## Continued

> I respect TempleOS, but OS/90 is the DREAM, remember? I need 256 colors for that, right?
> I opened a very old 90's thinkpad and the operating system on it looked kind of like minecraft. The cursor was similar. The windows and everything had this textured dirt and stone color.

### Text mode cursor?

I am not sure where this is actually stored. In graphical modes it does not exist, but still needs to go somewhere.

The CON device may use some kind of information field for this.

No, actually, the CON device really just calls INT 10H or it is not even the target of the operation due to redirection.

The BIOS stores the cursor location (where the next char is printed). It can be moved too.

INT 10H and other things will be captured so I don't think this is a problem.

Windows handles CON potentially returning two bytes when ^P is pressed, which has a race condition problem. I would prefer to not use real mode code at all for CON if possible.

I could allow drivers to be controlled by protected mode using a callback for the strategy/interrupt points.

## CON device in detail

DOS is allowed to call CON whenever it wants to. Same logic as with other things. DOS does not need to use its own public interface.

Consider something like the infamous critical error message. DOS is allowed to write to the CON device by just sending a data packet to it.

I think it was mainly a problem for Win386 where it had to manually enter a critical section on behalf of the program and disable IO emulation so that it could execute an INT call. CON did not do this, so there was some internal interface and a VxD that handled all this.

Handling an INT while preemption is disabled is actually possible and necessary. I have debated how V86 will work, but it is necessary to hook and capture INT calls even if preemption is disabled and SV86 is running. As long as non-reentrant MT-unsafe RM code isn't running, there is no real problem.

The only problem with CON is that ^P sends two bytes, the first being null. On windows this created an atomicity problem that had to be fixed manually using some hacks in the driver itself.

FreeDOS CON does not appear to use any such interface.

Not really a big deal though. I can fix any issues later since it is a minor problem.

## Testing strategy


# September 14

# November 4

I am back now. I am interested in working on the FAT driver.

## FAT driver

There needs to be a uniform block device interface, because INT 13H isn't portable for testing purposes.

The basic and minimal set of FAT operations are perhaps:
- DentsFromAbsolutePath
- DentsFromDentRelativePath
- ClusterChainFromDent
- ReadSectorsFromFile
- WriteSectorsToFile

- CountClustersOfFile
- EnumerateClustersOfFile
- FreeClusters
- FindFreeClusters
- ReserveClusters

- LongNameToShortName

What I would change is the Dent stuff. A directory entry is more complicated than that when LFN is considered, which takes up multiple entries and uses a strange encoding.

It is better to handle paths by directories alone, and get the directory entry.

The caching will be based on hash tables for each large directory, with LFN names being kept separate. Paths can also be hashed as well, but ONLY the directory paths.

Using an RBT is more work but also works well, and provides sorting.

Lexicographic comparison can be done between 13-character fat names my checking the lengths first.

I could also use a B+-tree based on 4K blocks. It is not THAT hard actually. A dent is 32 bytes on FAT, which means 128 keys, but I need more space than that for node information.

Also keeping the variable-length vectors sorted is really hard, unless I keep references. Hashing the strings might also help with faster comparisons.

Hash tables are not perfect either. The number of buckets is the largest determinator of performance. CRC32 does really well with FAT names.

It is hard to handle bucket load with the OS/90 memory manager. It requires sparse memory or wasteful pre-allocation.

Technically a B+-tree (used for any string keys) does not use the same structure for leaves and middle nodes.

I think it is better to focus on the functions the FAT driver will be built on.

### Basic procedures

Block device:
- int ReadSectorsFromDrive(uint partition, void* buffer, uint nsectors)
- WriteSectorsToDrive(uint partition, void* buffer, uint sectors)


Cluster operations on CHAINS:

- CountClustersOfChain

- EnumerateClustersOfFile
    - Get a list of clusters used by the file

- AllocateChain
    - Get new clusters as one chain

- ResizeChain
    - Resize to zero deallocates
    - Implicitly allocates and joins chains for extensions

- AllocateLinear
    - Reserve a linear range of clusters for contiguous allocation

> The file allocation table is 100% in-memory, but regions that are modified are flushed to the disk after major allocation operations.

Operations on files, using dents.
- int ResizeFile(DENT* d, uint new_size)
- int DeleteFile(DENT* d)
    - This invalidates the directory entry and frees the cluster
    - Creating a new file in a directory handles the rest
- CreateFile(DENT* restrict dir_dent, const char* name, uint bytes_initial, uint attr)
    - This one does require the dent of the parent directory holding the file
    - Automatically handles truncation of the directory by checking the clusters

IO operations, sector based, using in-memory directory entries:
- ReadSectorsFromFile
- WriteSectorsToFile

- DentsFromAbsolutePath
- DentsFromDentRelativePath

Ultimately directories are themselves files, so they are a higher-level set of operations. But there is the issue of allocating and deleting entries, and extending/truncating the directory.

I have no plans to support sector sizes larger than 512.

## Block device interface in detail

The MBR can get quite complicated with LBA support added, but I have some documents on it.

Block devices get way more complicated when there are fixed disks coexisting with removable ones...

Go back, I certainly talked about the issue.

So I did read about this. DOS uses drive letters and not mount points. That means each blockdev driver needs a drive letter.

There are drivers which take over a legacy device, such as IDE. The issue is that non-PnP computers can have an ESDI, SCSI, or IDE disk controller. This gets a registered driver within DOS which basically just calls INT 13H, but it may not even get that. I am not sure.

But if the drive letter exists at all, it basically already has a driver.

I wrote earlier that certain drivers have to be forceably ejected because they inherently interfere with certain configurations of drivers and hardware. For example, OAKCDROM cannot be installed as a legacy driver if the CD drive is not on a separate ATA controller and separate from any IDE drive, as the BIOS cannot share either when using only real mode.

Basically, there are drivers which cannot coexist with protected mode and must be ejected explicitly, but the user should at least know about it.

The BIOS is also capable of detecting the disks individually, so I can identify if it is an IDE drive or SCSI, but this interface was only adopted in 1998 or so. Most IBM machines with SCSI drives will not have it.

So far no major issues.

But there is the issue of reclaiming the drive letter. Without being able to identify the type of drive, it may be necessary to make some assumptions or at least ask the user for information.

> There are ISA cards that add SCSI ports

Any drives that are removable in the DOS context will not work correctly though. The network redirector is used by MSCDEX and that interface needs a proper driver to virtualize it, and in that case it would not work well with existing networking support.

This is not that bad because Windows for workgroups also used protected mode networking.

MSCDEX and other TSRs cause problems because they can be unloaded even though they are shared between VMs.


# November 10

Tomorrow I have to show up at that meeting at 4:30 PM at IDC 114.

## Implementing the scheduler

I already have described the trick I use to speed up context switching, but it is actually not enough!

The BDA has to be modified because some programs use it to manipulate the cursor (technically incorrect but still) or at least access the position. Certain text editors also use it to get the screen bounds, such as FreeDOS edit which can run in any text mode.

It is glitchy though, but some programs do use this. Plenty also check the keyboard flags to check if special keys are pressed. IDK about direct buffer acccess but I doubt that.

This will probably require a thread-local context, or better, a process local one. But it still needs to be memorized in the task block.

The BDA is actually really large. Not all of it needs to be copied though. Only the relevant portions. And I do not think virtual memory is viable for it at all.

The BDA is very early in memory, at address 0x400. But there is data after it which cannot be safely mirrored since DOS is allowed to do whatever it wants with it.

Being able to swap it out is contingent on DOS not using it for mutable data.

The IVT and BDA go up to 0x500. This is ONLY 2048 bytes, not the full page that is needed.

I tried this with FreeDOS and basically, IO.SYS places all its drivers right after the BDA. Unless I want to steal memory from DOS and reimplement the drivers, copying is required.

I can of course also copy the drivers, but they are not at favorable boundaries and not separated between code and data.

So this is basically impossible. The issue is that the BDA is actually really large. Some of it, however, is just common BIOS junk. Many are totally incomprehensible and never used by normal software, just the BIOS. Others are for devices which have to use 32-bit drivers anyway.

Here are the relevant portions:
```
MEM 0040h:0010h - INSTALLED HARDWARE
MEM 0040h:0012h - Convertible - POST STATUS
MEM 0040h:0013h - BASE MEMORY SIZE IN KBYTES

MEM 0040h:0098h - TIMER2 (AT, PS exc Mod 30) - PTR TO USER WAIT-COMPLETE FLAG
MEM 0040h:009Ch - TIMER2 (AT, PS exc Mod 30) - USER WAIT COUNT IN MICROSECONDS
MEM 0040h:00A0h - TIMER2 (AT, PS exc Mod 30) - WAIT ACTIVE FLAG
MEM 0050h:0000h - PRINT-SCREEN STATUS
```

The total amount of relevant data is actually way smaller.

Actually, there are more things, such as the VGA info. But still not that much, I think.

The keyboard buffer will almost certainly never be used. Some programs may try to manipulate it, but that is a very bad idea and I cannot understand why anyone ever would. It is also 32 bytes so I don't want to copy is.

There is more:
```
{// 12 bytes, 3 DWORD copies.
  40:10  2 bytes	Equipment list flags (see INT 11)
    40:12	byte	PCjr: infrared keyboard link error count
  40:13	word	Memory size in Kbytes  (see INT 12)
  40:15	byte	Reserved
    40:16	byte	PS/2 BIOS control flags
    40:17	byte	Keyboard flag byte 0 (see KB FLAGS)
  40:18	byte	Keyboard flag byte 1 (see KB FLAGS)
  40:19	byte	Storage for alternate keypad entry
  40:1A	word	Offset from 40:00 to keyboard buffer head
}

{
  40:49	byte	Current video mode  (see VIDEO MODE)              |
  40:4A	word	Number of screen columns                          |
  40:4C	word	Size of current video regen buffer in bytes       |
  40:4E	word	Offset of current video page in video regen buffer| 28/4
  40:50  8 words	Cursor position of pages 1-8                      | =7
    40:60	byte	Cursor ending (bottom) scan line (don't modify)   |
  40:61	byte	Cursor starting (top) scan line (don't modify)    |
  40:62	byte	Active display page number                        |
  40:63	word	Base port address for active 6845 CRT controller  |
}

{// One word
    40:96	byte	Keyboard mode/type
  40:97	byte	Keyboard LED flags
}
```

HelpPC actually has much more information about this. It also counts the bytes already.

So it is a total of 22 bytes. Not all are conveniently distributed.

I can copy more than necessary, just for rounding purposes.

Also, the timer parts don't have any documentation and apparently are only on the AT and PS/2 minus the model 30.

## BDA switching

I wrote that into the DOS strategy.

But it needs to be saved too, not just restored. It is basically a part of the context switching mechanism.

I REALLY do not like this, but there is no alternative.

But wait, if it collides with data used by DOS and I am sure that it is used by IO.SYS (FreeDOS also has it), I can also expect to eventually remove all these drivers anyway. They do not need to exist once OS/90 is executing and cannot persist due to their inherent incapability to multithread.

There is other information in IO.SYS, such as drives A-C. Not sure how this relates to the current directory structures.

Now I am thinking about the CDS. Why should I bother with this though? LFN requires longer paths, which make it impossible to use DOS to access such files.

Yeah but that is the whole point. DOS does not have extended paths at all.

Why does it matter though? Well there is a current directory structure in the DOS data segment that holds the entire current path, including the drive letter. This has to be changed out even though it is a legacy feature.

Does it though? Programs access the filesystem through INT 21H, which I have control over. Existing file handles will reference actual clusters on the disk, not paths. I don't think there even is a way to convert a handle to a path, but even then, the path does not exist until computer. The current directory does not matter to this at all.

All the FS calls can be caught and handled internally. The only problem that could occur is the current path being changed by DOS itself internally, this is not even visible to active programs.

# November 18

The switch actions form a chain on their own and mode switches should not require O(n) insertion complexity.

So for simplicity, the switch action is a pair that references the current mode and the next tasks mode so that the switcher can dispatch to it.

Changing a task's current mode means the next mode stays the same but the current one is different, but we have to go to the last one and update the "next mode" field.

This can be done using modulo and division, since 22 is the largest number possible index and the lookup table can shrink, but it is still 23 entries total compared to 0x22 or 34.

Every time a raw mode switch occurs or the program runs a local mode switch INT call, it needs to be handled in this manner, and it will happen often.

> pusha is not that slow, and is used by Win386 (as shown by the regdump structure used, I could go further than that but it probably does).
> Yes, but it requires the use of the stack.
> The ESP on entry is not defined and can vary.

> If I save ESP and change it and push everything, I can use pusha, which on some CPUs is actually efficient, and significantly less pipeline hostile (no decode cost, less cache use, etc.)
> The only issue with pusha is that it takes up more space due to the redundant ESP (why did they do this?)

```
mov	[save_esp],esp
mov	esp,(register_save_area-4)
pushad
```

popad also changes the stack pointer, which is strange because the ESP in there is redundant and does not help at all. ESP must be changed manually.

BTW the space between entries in a 34 entry table is 56 bytes, which is enough to implement several switch actions, since there are 16 gaps.

> Keep in mind the time slice of the task. That requires an increment and a comparison. That has to be done before the primary task switch (which deals with non-GPRs).

If I can fit each switch routine in 64 bytes (should be doable) I just jump without a table at all. I might even be able to do 32 bytes.

> Yeah but how do I convert the switch action then? I don't actually need to though. Both parts exist, and can be changed.
> Instead, I can use an address (something I did consider doing btw). Changing it requires converting it to a convenient value, modifying it, and then converting it back to an address, requiring a lookup table and an IF chain.
> That does really mame mode switches expensive though, unless I store the simplified version too.
> Anyway, that is enough for today.

# November 22, 2025

## How 90's?

I will continue what my personal thoughts were.

Basically, I am thinking:

It probably does not matter if OS/90 cannot be compiled by a 90's compiler. It is impossible to know for sure if it can, unless I use outdated reference manuals to make sure of it. I also cannot use designated initializers, strict aliasing by default, and other features. Also, no snprintf. And many newer programs will not even be portable without at least some C99 support.

I am writing an OS in 2025 on a computer that came out late last year, so why bother?

Also, consider that C++, even with most of its features disabled, can make the C library easier to develop, with templates and constexpr (constructors are complicated but still manageable).

I am saying this because GCC got C99 support (partially) in 2001, which is not 90's.

So suppose I write my own compile from scratch. I would never actually do this (not at my current level of experience), but if I did, is that not 90's enough, since the compiler would be written way after C99 came to GCC and other compilers? DJGPP can run on DOS and presumably OS/90, so there is no problem.

## Private heaps and implicit driver this->

Some procedures will operate using the current driver. This can be based on the instruction pointer (maybe a hash table internally?) that identifies the exact driver that the memory belongs to. This is for statically loaded code of course, belonging to the driver's CS.

This is not actually that "fast" but it is harder to make mistakes. It is just one branch and maybe some iterations to find the answer.

This is kind of like the thread-local INTxH context.

```
_ah = 0xE;
_al = 'A';
_bx = 0;
INTxH(PM_KRNL|0x10);
```

Also, there should be private heaps for drivers. There is no reason to share memory arenas, or copy malloc/free when I can use a specialized solution.

Allocating memory can include:
- Permanent
- Temporary
types of data. They get placed on different subheaps.

The advantage is that I can waste less time iterating through allocation entries that are unlikely to change and also allocate memory in both cases at full speed except when it is tight.

I would not use this sort of allocator for caches or anything. That has to be highly specialized. This is for common tasks: string concatenation, dynamic arrays, that sort of thing.

GC implementations tend to rely on generations, and change the group an allocation is part of frequently.

The same concept can exist but manually:

```
char* buff = LAllocFunc(strlen(string1) + strlen(string2) + 1);
CstrCat(buff, string1, string2);
LFree(buff);
```

It is still manual. It does not free upon function exit. However, it is allocated in the "function arena" because the stack is usually too small.

The arenas can be:
- Startup level (permanent, deallocations do nothing)
- General level
- Function level (subset of general level, deallocated as a group only)

This adds some extra considerations with how loops work though. Memory use can skyrocket if a loop is concatenating a lot of strings for some reason. I doubt this will be a problem though.

So each driver gets an arena. This eliminates thread contention over the allocator (not that it really matters but it makes it much more deterministic).

It also makes memory allocation in the kernel very fast. Most of the time, it is a simple alloca style operation.

This is more of an extension though. But there will be no generic malloc/free.

## Memory manager

Swapping must be performed using a non-temporal R/W operation that is guaranteed to work at all times (or system integrity is lost) and must never allocate memory, because swapping assumes there is not enough of it.

The current method is to use a demand paging window which does not ever resize. It can in theory, and in fact, most new operating systems reserve a very large amount of memory at run time for page cache.

Memory mapped files will be supported too BTW. A DOS-compatible file descriptor is built into the page table entry. Sparse memory mapped files are possible too although FAT does not actually support sparse files.

Swapping is basically the same concept as a memory-mapped file. I have considered the concept of a "disk-backed page".

I will check the current MM documents.

Wait a moment, why does it say I can access 4G of a file using a 20-bit block index? The blocks are 4K, which makes sense (still imposes a cluster size requirement on the FS).

What is the point if I cannot even map the whole thing? Random access no longer is possible, so why even bother?

The modular separation is just so bad with all of this. I would prefer to have a "page callback" that lets a swap driver handle it, which can be the block device. 20 bits just isn't that much though, unless I use the NOT PRESENT option to get even more (it makes the rest meaningless). It imposes an alignment requirement but it does work.

If not present, it is a totally special case, and BTW, uncommitted pages are also not present, since they obviously don't map to real memory and shouldn't even be cached or accessed.

So MM needs updates for correctness.

But what this allows is inserting a page procedure to handle every possible case. Zero fill, copy on write, swap, memory mapped IO, and everything else.

The only issue is that it is not retained or memorized as a dirty page that needs to be moved back. So it can work for uncommit or zero fill, but not really for the rest.

I should probably not worry about this. Allocations are not guaranteed to succeed and there probably is no need for an OOM kill feature unless it is the kernel that allocates the memory. Even then, there will be other ways of handling allocation failures.

## Physical memory allocation

As stated before, there are two zones. It is currently planned to be a ...

## printf?

I think I should complete print and get through the testing/validation. Then I can finally have a component that is 100% complete.

I already have a test suite that should be easy enough to plug in.

# November 29

## How much to trust the compiler?

The task block is a structure that requires interrupts to be disabled before modification. Currently, a preemption-based critsec is not enough.

This may change, but I just do not fully trust the compiler. In thoery though, if data is accessed through a pointer that "escapes" the current function, it must be propagated to other clients of the structure, which is then the responsibility of the ABI.

I should probably read it to be sure. The C standard only talks about the abstract behavior, what is visible and observed.

// The automatic cleanup variable attribute can be used not to clean up, but ensure that the user already did in debug builds.

Anyway, by that I basically mean:
```
void Test()
{
  void* v = AllocateThing();

  // DID NOT FREE, ERROR
}
```

This can be done by introducing a variable and an inline function that does the checking. It is very low cost and only on debug builds. This would use a macro for the function call, perhaps.

This makes using the value of a function (for a pointer) impossible but that should be illegal anyway.

If the resource is freed correctly, it basically gets optimized out, since it is assigned upon freeing and becomes redundant. Otherwise, it generates a runtime error, although things like that are better caught at compile time.

I think GCC has stuff for that too.

So I could to:
```

CRITICAL_SECTION_SCOPE
{
  DoThingWithVariable(&x);
}

WITH_INTERRUPTS_OFF
{
}

```

A hidden variable can then be declared, and cleanup can be used. It should cost nothing.

C++ type deduction would be really nice. I can definetly have C++ in the kernel or drivers, as long as my headers do not interfere, because they are not completely compatible.

There could also be special pointer types like:
- Inp<int>
- Outp<void>
- Inoutp<char>

Assignments can then be asserted (removed by compiler if redundant) and prevent null pointer bugs in debug builds. In release builds, it can be aliased to an actual pointer.

C++ also makes other things easier, such as assembly-like atomic operations, based on sizes of the types (acts like memset/memcpy but one instruction).

```
mov(var, 0xAA55);
```

It is just very strange though. Because I will be writing the code in largely C style.

Keep in mind it has to be completely binary compatible. That means same alignment as a pointer and be trivially copyable. Also, it cannot have "size" fields.

But also, keep in mind a buffer of span class makes this easier, although that is runtime (kind of the point).

The thing is it needs to be callable from C.

This is not really the biggest deal though. const pointers exist. If I am really worried about runtime errors, there are other options.

UBSAN covers most situations.

> In theory, I can implement actual virtual machines. Calling to DOS can be done in pure real mode if necessary, and at the user's or kernel's request.
> If I catch common BIOS interrupts, it is possible to entirely simulate DOS, and it is much safer. By that, I mean a real VM, one that a person would create manually. And it would complete a full boot process, using INT 13H and other commands.

> Support for legacy drivers is not actually that complicated. And this whole thing is a literal VM, which means I can pass PCI and ISA devices, have separate storage, and test software with reduced risk of damaging the rest of the system.

This means:
```

 Userspace
     |
   Kernel ---- BIOS and PC simulation layer
      |
   PhysDOS
```

A legacy driver might add support for a block device or a network card. This is accessed through API calls.

This does make FS drivers more complicated unless I control that layer on both sides. I do not want DOS to make disk access calls but it certainly can. But shared access becomes complicated in such as case without a network drive or more preferably, an FS driver that at least handles arbitration (critical section for entire service call).


In this situation, the entire DOS operating system is replicated, which increases the resource usage significantly. I have talked about this idea before, but this is the more safe version of that.

The interfaces that are required by DOS to boot and operate are controlled by the DOS subsystem.

DPMI is still in theory part of the OS, since it is inefficient not to, and leads to poor instrumentation. Also, extended memory allocation is still handled by XMS and DPMI has no control over it, unless it uses its own implementation, which it won't because it must already exist.

But yes, CWSDPMI can 100% run under a VM. The only issue is the poor handling of swap space where memory cannot be expanded for a process. Each process potentially gets a swap file and if they use more memory that allotted, they will all swap!

Also, this does not consider the compexity of handling exceptions, although as of now they are planned correctly.

There is also the LDT and IDT though, which are both managed by DPMI. Not to mention, the DPMI server has to switch modes and have access to ring-0 protected mode, which is basically almost full virtualization.

This is not desireable. So using the idea of a virtual machine means I can boot the entire DOS operating system inside the VM.

// Assert can also be implemented as an assume too, and just an assume in production.

# November 30

## Virtual machines discussion

Obviously it is "para-virtualized" so not all components are simulated and ring-0 is inaccessible. But in theory, with the correct interrupts simulated, it is entirely possible to boot the whole thing. That would include running the boot sector code!

If I want to be really thorough, I can instrument bochs somehow and catch all accesses to interrupts and log them. The source code is actually quite straightforward. I can build a list of likely-used BIOS calls.

BTW this includes stuff that software may use, such as mode switching and whatnot. So the list of services is larger than just what is needed to boot.

Interestingly, this completely eliminates the whole drive letter allocation issue. It also makes command line programs much harder to use, because they do not actually run natively. It is basically a docker container, which is something I did to get ia16-gcc working since it would never compile correctly on macOS.

TBH I really do not like environment variables and other stuff that I have to deal with in the command line. Running development software in a VM is perfectly fine. It can be a server and perform the requests.

Besides, I can have advanced filesystem mouting (UNIX-style) but localized to the drive letter, and this can mount directories on the host. Like DOSBox but better.

The only issue I can immediately think of is that device drivers don't automatically work unless manually passed into the VM manually. Still not a major problem.

There is also the possibility of running the VM in a ramdisk for performance reasons, and also for faster startup times.

This is basically Docker. I can interact with the VM and execute commands, share parts of the local filesystem with it, and it is contained too. Bluescreens are basically impossible from a regular program. An EXE from the internet cannot format the whole hard drive for no reason.

Of course, security is not the point of it, but it is an added benefit that makes it more reliable with a very small cost in user-friendliness.

One more thing: it should be able to save state. There is nothing preventing this. Ramdisks and memory images (figure that out) need to be completely serialized to the disk. This is a huge advantage, as it avoids startup costs if the computer is restarted, at least in most cases.

I may want to compress the RAM images though. Maybe with some basic RLE.

The only problem now is the fact that one virtual machine must be active for each concurrent program. In usual workloads, it is rarely more than 4 or 5. They all have to boot up and use 640K of memory EACH, along with 4K for the task structure and another 4K for the VM context.

Obviously not all this memory is committed at once. It will probably use maybe 256K at startup for DOS, autoexec, and the command prompt.

Regardless, the user has to decide how many VMs they need ahead of time, since creating one to run one program is not efficient.

# December 3

I remember I at one point considered the use of dynamic recompilation to execute real mode code.

This is very strange because real mode userspace code can already be executed with minimal performance hits.

But not entirely though. Consider that far calls are not really that fast (still better than protected mode but still) and branch target alignment tends to be really poor in compiled real mode programs. So in theory, dynamic recompilation is actually good for performance.

There is also enhanced loop execution by using dynamic analysis to detect them, allowing the loop logic to not damage performance due to the frequent branches.

The problem is self-modifying code and more importantly, overlays.

Because this causes addresses in the actual code to change meaning, there are optimizations I can no longer do, especially with relation to segmentation, particularly with the code segment. Far calls for example will likely not be that efficient.

And as far as the 80386 goes, it will totally be slower, since the memory alignment is not that important.

Segments are interesting though, because instructions that use the default one can be inlined in the trace cache to access immediate addresses. This applies mainly to data.

So something like:
```
mov ax,0xB800
mov es,ax
mov word[es:0], some_character
```

In the trace cache, the data segment cache will be noted and it will become
```
mov word[0xB8000], some_character
```

I am not so sure there needs to be a trace cache though. Most JIT compilers follow the control flow and generate the caches, perhaps using some graph interpretation.

TBH V86 mode is not that much of a challenge for me anymore. It is better to write a binary optimizer that applies basic peepholes and can even be profile guided!

I can analyze procedures based on call/ret sequences and perhaps do inlining or even register reallocation. I can also look at how often certain loops execute and decide to align them.

I do not really want to, but this would give more of a benefit in most cases. I suppose JIT would entail executing DOS kernel code too. It would use a lot of memory for very little gain, and IO has to be watched carefully since it is a form of self-modification.

Also, the purpose of a proper trace cache is to unroll and inline common sequences. Segments are a perfect example. Additionally, knowing the values of registers allows immediate values to be used in certain memory accesses.

Still alltogether it just makes it about as fast as V86 mode, not faster.

# December 6

## Structure invariant checks

I believe strongly in this because it prevents a lot of possible bugs that will crash the system with no way of knowing where it happened.

C does not have a feature like this unlike for example: Eiffel and D. But I can simulate it.

First of all, I do not think TASK should ever be accessed without getters and setters. As annoying as it may be, that is probably the easiest way to check invariants and do so efficiently in debug builds.

Another thing to check is verify that the list is circular.

I did have the idea of a data type that checks invariants after modifications, but I do not think that is adequate.

I really should just access them through get/set pairs. TASK is not that complicated and most of it is old and needs to be scrapped anyway.

Registers are the best example though. The segments must be in the LDT (never GDT) if in protected mode and must make sense. They must be ring 3. In real mode, there are no restrictions.

If V86 mode is on, IOPL must be 3 I believe. The IOPB is used here, but it may need to be replicated intelligently so that VM isolation can be done with less memory use.

Modifications to registers require two parts for a correct contract:
- Getter and setter to veryfy preconditions
- Attribute cleanup from GCC to verify postcondition once done.

Registers are a substructure and can be verified on their own.

There are also the V86 registers which are task local. While the planned syntax is convenient, there are various mistakes that can happen. I would prefer to place these checks in the V86 call code.

BTW that in particular will change substantially because each VM now gets a full DOS kernel.

The only task hook that makes any sense is the exist hook, and it runs in T2. But if a task is terminated, what should even be done about it? It should be fully self-contained, and if not, another module should keep track.

Some of these checks need to be done using other API calls though. So REGS does not get an invariant check.

That is the only way literal contract programming can be done with struct invariants.

Getters and setters should always be used anyway, but asserts at that level are meant to verify correct input. The invariant is after that.

IDK about the cleanup thing, since getters and setters should call the invariant anyway, as the invariant can be violated between accesses. I would put it at the beginning.

Some invariant expressions are:
- R0 task cannot have EFLAGS.VM=1, this is totally illegal
- R3 task cannot have any other ring but three in the segments if in PM
- R0 tasks cannot use ring-3 segments at all (in practice, this never is needed)
- The kernel stack canary must never be overwritten (although this is better as a runtime check on sysentry)
- IOPL must be 3 for ring-3 PM or V86.
- Align check must always be off in ring-0.

Some of these are actually wrong though, because some registers are undefined in the register dump for certain threads. DS and SS are always 0x10 in the kernel but they are not stored anywhere.

Also, if it is the current task, the register dump is the user context in all cases. There is no other possibility.

Well that just isn't true. On entry the registers are placed on the stack. The regdump is purely for task switching.

So any tests on the register dump at the stack of the TASK must be done for other tasks, NEVER the current one.

## Programs that use the whole screen

I have not yet decided how VESA or extended video modes in general will work, but programs may change to a graphical video mode and may need direct access to the literal framebuffer, and certain INT 10H commands need to actually go the the video buffer.

I would prefer to control the entire process, but for efficiency reasons it cannot be done. DOOM uses 320x200 mode and copying 64,000 constantly isn't possible, unless I really want it in windowed mode.

> GCC has _Countof to get the length of an array. Very useful for printf.

# December 7

## Changes to V86 Mode

Hooking INT vectors will change. First there will be local and global ones for faster handler lookups.

Secondly, the kernel will need to use the physical DOS, or the one it booted with, for services. This includes filesystem commands for disk emulation, mode setting with the BIOS, among other things.

File handles are comletely isolated between VMs but files can be shared by other means (keep in mind locking semantics and sharing rules, they are quite complicated).

Technically this is all really inefficient. The memory use for a single DOS instance is:
- 200K for kernel and basic drivers
- 64K for an advanced command shell
- 4K for thread
- 4K for VM context info

Maybe that is overestimating it, but things like the BDA and IVT have to exist. I would include that with DOS. However, consider that DOS sessions costed a lot of memory in Windows too. So I am not really sure. I believe MS-DOS has undocumented methods of instancing data, things I cannot use.

Why do this though? It makes things easier, yes, but think about userspace. How will that even work?

The userspace will likely lack a DOS environment entirely then, or it will have resource limits.

Yeah, but it does not really matter. It is like Xen or QubesOS. There is DOM0 that runs the others. It can be given access to all resources it needs.

Or I can give it access the physical DOS but I am not sure how that would work.

Yeah but PDOS is already booted. Is it then treated as a VM in the same way?

That is interesting actually. It can be the system VM like in VMM32.

With disposable VMs, running a program quickly with no persistence is fine, but it loses the advantage of a thin DOS box because it needs to load boot files and start an entire OS. And if I want to try avoiding that, it would require replicating memory.

BTW there is the problem with HIMEM.SYS. It should never be loaded since XMS already is implemented, but it requires a far call.

Anyway, this will basically work like something between DOSBox and Qubes OS (which uses Xen). There is a VM that manages other VMs, but it really is a VM and it encapsulates the host DOS system.

The disposable VM probably will use a template and access the local C drive. The DOS system will probably boot from the Z drive but I do not know if that will work.

DOS can run from a virtual floppy ramdisk, which will obviously use uncommitted memory to avoid overallocating. That means the A drive of a VM can contain the OS at all times.

As for external disks and hard disks connected to the main OS, that requires access to the system VM which the user has direct command over, and maybe they can be shared.

So if a program asks for drive A to be inserted, how would it be done? Does the disk have to be given to the guest?

And I do not mean disk images necessarily (which are not always ramdisks).

I can technically boot from whatever disk I want to. If I boot from disk number 0x94 DOS will run on the Z drive. The only problem is that lastdrive is implcitly Z and it uses more memory.

Also, the VMs are not actually isolated. They still share the same extended memory. If reliability and isolation are what I want, I need to seriously consider multiple address spaces. I obviously do not care much about security as it is understood today, but doing that means a single incorrect pointer does not take down the whole system.

They are not VMs unless it is done this way. This unfortunately makes it quite hard to design the memory manager, and I have to scrap most of the plans.

Multiple address spaces is what Win386 did. It is safer and "easier IPC" really does not matter much since DOS does not have any IPC.

The only issue is that it is harder to access the address space of the process. It can be done but it is more TLB hostile and involves replicating the process's address space.

Not really. Each thread gets one. IDK if the documents I read were nonsense but supposedly it was necessary to access process memory in VMM32 using a special region mapped to it.

For the current task I don't think that matters. Only if it is another one other than the active one. Because the "current thread" is woven into the design of almost everything, it is not a big deal.

Userspace will use cooperative multitasking.

# December 10

The FAT16 filesystem has a limit on its size, so I think most initial ramdisks will be FAT12 formatted in some cases.

## Local filesystem

I am not sure if DOS will be hooked at the interface level or if I will modify any structures for it.

Unless I want to deal with DOS IFS (I don't) there is no way to make it work like that. IFS and a protected mode hook would be needed.

But also, DOS can handle files however it wants, so I have to implement the LFS its own way.

IFS was actually a driver on its own. DOS never implemented IFS internally. MSCDEX accessed drives using the network redirector.

It can be used here too, but I have to research the network API more. It may require inserting a driver into the program's address space.

Consider:
```
void	L_SegmentCreate
  (
    unsigned short	selector,
    unsigned	base_addr,
    unsigned	limit,
    unsigned char	access,
    unsigned char	exaccess
  )
{
  SEGMENT_DESCRIPTOR *s = GET_DESC(selector);

  s->extaccess_byte = exaccess;
  s->access_byte = access;

  L_SegmentSetLimit(selector, limit);
  L_SegmentSetBase(selector, base_addr);
}
```

This is a function that should not be returning an error code because it should not ever fail if the user uses it correctly. It is not written to comply with any specification, it just does what it says.

The selector should be validated so that the LDT or GDT offets make sense, or it will overwrite other memory. The limit should not be more than 65535 if the size is not 32-bit for code segments. Ring 1 and 2 are not allowed.

Ring-3 base/offset should also never access the kernel-reserved range. Making it point to unmapped memory is hard to avoid though, since it is required at startup.

I could even ensure the segment descriptor does not alias a higher privilege one, but this is expensive and unlikely.

But as seen here, there are many conditions where this is incorrectly used and results are unpredictable.

While "there is no point" I cannot really prove that. This code may be called by DPMI, and acts as a proof of correct use and implementation.

# December 11

```
//
// The task block must be accessed using LDM and STM macros.
// I simply do not trust the compiler optimizations to not elide accesses
// to this structure.
//
// Although, there should be a critical section, right?
// I could go quite far with this. Perhaps any synchronized structure
// can be "optimized" away.
//
// Consider static variables. If I use static inlines to modify them,
// the compiler is clear to elide them.
//
// Yeah, but the thing is atomic structures are usually allocated explicitly.
// Like with mutexes.
//
// Okay, but the task is not actually atomic at ALL. I just need to ensure
// ordering and make sure it does not ellide accesses.
//
// Also, a static variable can leak outside of its scope.
// Can GCC detect that?
//
// Interesting...
//
```

GCC is able to detect if the variable leaks out even if it is static. That is why inline assembly is probably best avoided and I should do things with what GCC provides.

```
static int i = 0;

int* get_i()
{
    return &i;
}

int main()
{
    i++;
}
```

This compiles to:

```
get_i:
        mov     eax, OFFSET FLAT:i
        ret
main:
        add     DWORD PTR i[rip], 1
        xor     eax, eax
        ret
```

It is adding to the value because other clients will see it through get_i. It is an optimization, but one that is safely done or even non-threaded code would fail. Calling anything uses get_i without broadcasting changes would give wrong results.

What this means is that if I am in a critical section, I should be clear to modify the task block as needed, since it is 0% atomic whatsoever. It explicitly needs multiple operations, which on i386 means disabling interrupts.

The utility used to disable interrupts will generate a compiler memory fence too.

## Style

Having the same capitalization of types is a strange holdover from Windows programming, which is an inspiration of OS/90. But this OS is NOT Windows at all. It is a DOS-based OS that builds on top of it.

TYPE_CASE is not really that good because it does not separate types from macros.

This is C99 so macros are unavoidable, and they should be identified as such easily.

So why not:

Bios_option_rom_hdr
Coff_hdr
Thread_desc
Vm_context

The upper case first letter makes it really easy to visually grep as a type, and it flows with the variable name. Also, it allows naming it the same way but lower case.

```
Coff_hdr *coff_hdr;
Thread_block *thread_block;
Vm_context *vmc;
```

I can also switch to camel case.

```
Thread_block *thread_block = getCurrentThread();
```

## INT calls

I actually like this new style. I will gradually convert my code to it.

By the way, Thread is more correct than task, but I have used the term task many times and cannot change now.

For orthogonality, the base system will run in an elevated virtual machine, but with direct access to the disk and BIOS. That means hooks are disabled.

VM0 will be used to catch and handle INT calls that are not hooked or are in the address space of the BIOS (the address range may need to be caught as a result).

VM0 can still run DOS programs directly. Similation of the frame buffer means this can be done quite easily.

The user can run a DOS prompt with no additional overhead.

It may not work that well though, and may need to inhibit the UI which will run in the sysvm anyway.

The sysvm will also get access to all IO ports. It is best to use for system management stuff like microcode updates (will people ever actually do that?).

The only reason it will exist is for othogonality.

# December 13

## Use an old compiler (again)

Still, no designated initializers, no other useful C99 features, and I cannot make a C99 library.

However, C89 can be used to write a C99-compliant library. Strict aliasing is no problem because casting away restrict is already safe.

I just have to change a lot of existing code for it to work. I also would have to port my assembly code to the MASM family. This is not actually that hard.

The ABI is not that different though. A proper reference would be nice, but I am quite sure it is based on the UNIX one.

This may just be a vibes-based gravitation toward the terse 2-space indented messy unportable C code of the time.

The biggest obstacles are:
- Linking the kernel as a flat binary
- Converting NASM to MASM (hard but not impossible)
- Reimplementing atomics (more on that later)
- Lack of memory fences

Watcom and VC have easy assembly syntax. Watcom has a more advanced inline assembler though, and allows for easier calling of assembly code. This cannot be used though.

## Linker challenges

The Microsoft linker is not very configurable. At this point, I could even write my own linker that can handle flat binary support and relies on 32-bit extensions to OMF.

It does not support direct output to a binary.

I can write a custom linker for that purpose, as that allows me to use a completely custom executable format for the rest of the OS. It would obviously only handle 32-bit code.

It would also need to be written in portable ISO C89 code.

Writing a linker is not too hard though, but I need to be very careful and adhere closely to standards.

The 32-bit version of OMF is actually not widely used. Microsoft went straight to COFF. So if I want to link the kernel easily, I should implement the COFF format.

There is already example code that I wrote for this purpose.

> Why not mmAlloc or ccMtxNew?

I cannot seem to get MSVC to compile 32-bit executables.

Acording to ChatGPT, VC 1.1 added 32-bit codegen in 1993 and was mostly used for Win32s, but I think WinNT also worked.

If I want to support old compilers, I need to be able to use:
- GCC
- Watcom (old and new)
- MSVC (also old and new)

That means I will need a little feature table to know what they all have and how to make things portable. It is difficult to do full OS testing though, so I can rule out GCC entirely. Things like attribute syntax are basically impossible to handle portably.

There is also digital mars, which is still updated as part of DMD, but it lacks many features I often use, such as alignment. The ASM blocks are very similar though.

GCC actually is still possible outside of ASM blocks, which should be minimized since that is the least portable part of the whole thing.

## The common feature set needed

- cdecl
- inline
- ways to relax alias checks
- alignment
- struct packing

There also should be consistent ABI for variadic arguments. By that I mean the structure of va_args.

## Memory fences

These do not exist in Watcom, DMC, MSVC, or Borland. However ASM blocks are not reorderable and generate direct code.

I wonder if everything related to the task block should just be written in assembly. Then it is impossible to mess up the concurrency, and it is less clutter for my C headers.

Also, task blocks cannot be modified outside of the current thread without suspending the thread.

The fact I am using task and thread together is not that great, honestly. I will certainly need some refactoring.

I would actually start with using Open Watcom because I already have it installed, and it runs natively.

## V86 calling with virtual machines

If a driver wants to request a service, it should do so through the system VM so that the actual BIOS will handle it.

Otherwise, there is a chance it will not work correctly.

The thing with the VM system is that I cannot use anything not explicitly permitted by the monitor. In fact, even giving the user an option on whether to run an INT or terminate the program is not possible. Executing any direct call to the actual BIOS through any entry point cannot be done unless it is virtualized.

The BIOS and the devices are the main target of emulation rather than DOS itself, except when hooking to add interfacing to the main VM.

Hooking is still mostly the same. It will be global, but each driver gets an IVT.

Why though? I can always create real mode callbacks to use for this.

## The IVT

What should the IVT be initialized to?

Whatever the DOS version in the VM sets it to. The BIOS is fully trapped except in the main VM.

# December 14

## Packed structures

### Open watcom

A _Packed keyword comes after struct.

### MSVC

Pragma pack is documented in VC++ 1.0 documents. On Win16 structures are usually one byte packed.

I would prefer 1-byte packing in the kernel to be default to avoid code clutter, as alignment serves no purpose if it can be done manually.

### GCC

Attribute packed.

### DMC

Command line argument or pragma pack.

### Borland

__pragma can be used with the same syntax as MSVC

Relevant for writing a portable struct pack construct:
https://stackoverflow.com/questions/29630011/use-pragma-pack-with-define-on-borland-c

## Alignment

### MSVC

__declspec(align(#)) exists in modern MSVC. VC 1.5 (1993) does not support it but I can't even get it to generate 32-bit code, so no big deal I guess.

The 2.0 executable prints the Win32 DOS mode message so I cannot use it.

> C++ can be used for the TUI if it makes things easier. The amount of code bloat added by it could be about 16-20K, which is not even that bad. Static linking also allows more flexibility with new versions. Keep in mind that Microsoft C++ did not even have ABI stability until about 2014.
> I have to think about that.

Nonexistent before 1998, it required wrapping in a packed structure with a specified alignment

### Conclusion

The most portable way is to use pragma push. GCC supports it too. It should be used to align data types as well, by wrapping in a struct.

## Inline assembly

_asm blocks exist in all the compilers listed except GCC which has its own syntax.

The GCC syntax is far superior and does not massively inhibit optimizations, due to its use of constraint-based substitutions.

It is, however, possible to use the register keyword, which generally uses ESI and EDI in MSVC but this is an implementation detail meant to get around the fact a function with _asm loses most optimizations, included register allocation.

This should be avoided anyway. Operations for IO exist as intrinsics in most of the compilers (IDK about DMC but the rest offer a library or it can easily be defined).

## Interrupts and critical sections

CLI and STI have intrinsic functions. _enable and _disable are examples. Open watcom makes this much easier to deal with.

It looks like _enable and _disable are not actually that way at all. They are functions with external linkage.

MSVC also does not inline CLI and STI at all. It is really bad, even when I specify inline and make them static. This is MSVC 1.5, which does not even have 32-bit codegen and probably does not matter.

Watcom inlines them completely, although it is the newer version (v2.0 exactly).

Open Watcom as the system compiler makes sense and its codegen is actually quite good. Not as good as GCC, but if I want to be true to the 90's theme, Watcom was one of the top compilers back then and it has not changed much since then. It had a great reputation.

Of course, there is also DJGPP. But if I really insist on compiling with a compiler that would have been available in the 1990's, DJGPP was around since like 1990 and compiled 32-bit code. It had 32-bit codegen around the same time as Watcom if not earlier.

So if I want to compile on old compilers for some reason, perhaps out of nostalgia (for things I never experienced) I can use C89 mode.

Consider that it is almost infeasible to use a fully modern compiler to boostrap on a system with an i486. Compiling the Allegro library took 50 minutes for DJGPP (according to Delorie)

## Is 1MS time slice feasible?

I believe windows used 20 MS time slices by default. Maybe this is an issue.

1 second is 1000 MS. Regardless of context switches, there are 1000 timer interrupts per second.

This means if I need 300 clocks to perform all necessary operations (including switching) 300,000 clocks are used. This is quite significant.

I will have maybe 20M clocks but this is still considerable.

## GCC will still be used

Because GCC existed since 1989 and was ported to DOS as early as 1990. It was one of the first 32-bit compilers for DOS. Watcom got 32-bit support in 1989 as well.

So if I want to support both (not a bad option), I need to write a subset of constructs to access identical extensions portably.

To be clear though, the main concern is whether an i486 with 16M or RAM or something else resembling what Delorie or the Microsoft team had while developing their 32-bit software--is actually capable of running a modern version of GCC.

Emulating it is incredibly slow, even on my very modern hardware. I takes several seconds to compile even a simple program without optimizations (and that part takes the longest in many cases). And BTW DOSBox runs at max cycles in protected mode by default.

That means bootstrapping OS/90 on a DOS system, which is a primary objective, is not possible unless older compilers are supported.

That means I have to rely on ISO C89 wherever possible. NASM is a 90's assembler but I am not sure about the feature set currently used. But once again, this does not matter.

NASM is not that slow under DOS. A pentium system can run it quite fast. If it can run a compiler fast enough, an assembler should work, obviously.

I tested it and NASM is WAY slower on an i486. It takes like 3 seconds to compile a simple program.

It could be an optimization issue though. I am not sure what compiler the FreeDOS NASM is built with.

It also is built with 64-bit support, if I am not mistaken, which is probably responsible for the slowness (more to read from the disk). I wonder what disk cache would do.

Just confirmed. It is IO bound. Using basic disk cache (lbacache) with 2M of space reduces the load time to under a second.

## Conclusion

GCC will stay because it is still 90's compatible. But relying on new features needs to be avoided because an old CPU will struggle to run a modern compiler.

So no watcom support. I suppose it can be added as an option for people that want it, but it is less work to focus on GCC.

The code style must be C89, even in code implementing C99 features. A greater portion of C99 library features can be made that way, although my printf will be quite difficult to make.

The library will be C89 and C99 compatible.

When I decide to actually try to bootstrap with a reasonable compiler, I will worry then about getting it to work. But GCC will stay.

The only change is using C89 instead of C99, which will be quite difficult to adjust to but the language is still mostly the same.

# December 15

If I want to write a user program outside of the OS directly, I may consider writing a low-level static profiler. It can take procedure addresses and output accurate clock counts, or run on existing binaries.

For loops and other structures, it can be parameterized and return a formula used to approximate iterations using the model.

I am not sure about branch prediction costs. This varies massively between CPUs so it cannot be included.

I can use this to rate the effectiveness of compiled code, and decide where to use assembly.

Emulating the entire function is not entirely feasible without obviously linking the profiler at runtime, but can totally work if the code is at least correct.

That is probably the best idea, since it can test the code with representative workloads. For example, printf can be tested with various flags to check performance.

Portability will not really be possible though. It also cannot execute at all within an emulator, and the results will be meaningless.

86Box for example is clock accurate but not beyond that. It does not account for the pipeline.

Do not get it confused, it does not matter where the profiler is running, it will count clocks based on heuristics regardless. But it will run on an emulated environment or a 32-bit Linux one (as a possibility) so that it can directly execute the code.

It will emulate each instruction and model cache hits, AGI, pipeline stalls, and other things. Things like register renaming, operand forwarding, and other hazard-avoidance measures will have to be pessimistically assumed not present, since that is hard to find documentation on.

I suppose this can run on assembled code (using the COFF format). There are still things that are difficult to profile, such as externally linked procedures. So I probably have to run an emulator over the profiler.

There should be ways of avoiding external references when profiling them is not needed.

The profiler will also need to model bus timing. This includes VGA memory which is usually slower, and the main memory.

> By avoiding external references, I mean that I can list the functions I want profiled and track their names. Then I can see the instruction counts for individual intructions if desired. For calls, it can just be a performance report for that sub-call-graph.

```
char* report = Prof90((void*)function, PR_FUNC(MyFunction), PR_FUNC(OtherFunc), PR_END);
```

Reports will be text.

This is an interesting idea, but it involves complicated emulation at a level I have not done before (pipelines). It will be very hard to share much code between each CPU implementation, but the cache hit/miss model and bus timing is mostly shared by all of them.

The report will be based on the following data (and therefore stringifiable):
- Memory instrumentation
  - Cache hits and misses
    - Which locations were missed more often (ranked list)
- Clocks executed
- Branches:
  - A list, with taken/not-taken ratios (closer to 50% means hard to predict)

It is very hard to instrument branches because the compiler can regenerate them how it wants to. I can add a profiler function call to identify the branch by name upon entry.

The report will prbably be based on teh call graph, with each report having subreports, and the union of these reports being the final report.

While this is extremely slow, it does not need representative data sets. I can also chose to emulate only things I have control over if I am trying to optimize a particular module, or keep defaults.

# December 16

I am still on the fence about the profiler thing. The only way to validate it is to somehow time a program and compare it directly to the profiler to see how accurate it is.

> What if I want to send an INT request to the local VM?

## How INT works now

Sometimes, I may want to implement a service in terms of another. Like how INT 10H is called by writes to the stdout file.

However, it is not possible to send it directly to the system VM, because it does not share the same address space.

Instead, the INT may have to change the control flow of the actual program. I have no current method of suspending and resuming kernel mode for a thread.

Previously, I would call a trappable INTxH() function and that is it.

Now it is not like this.

The thing is, kernel mode cannot just call ring-3 code directly without exiting entirely. This concept has been refined over a long period of time. The kernel thread is bound to one task. If that task runs in ring-3, it switches to ring-0 on system entry, and then it exits back.

However, as long as there is some way of implementing an activation frame, it is possible for these switches to run using the existing scheduler architecture.

This seems slower though.

Are they though? Switching to V86 using EnterV86 is not exactly that fast. And also, it is currently flawed because hooking it and not updating the multiple DOS address space would lead to problems, eliminating the original advantage.

EnterV86 is extremely slow. It loads all the registers from a thread local context (or at least it was supposed to). It switches modes.

EnterV86 can also be called multiple times. It also blocks preemption. I can avoid that this time, since the BIOS is emulated or inaccessible.

# December 17

Why do this?

## Sunken cost

How much time I spent on something should not dictate future decisions, but there are genuine issues with the VM concept.

The usability is decreased with the way block devices would have to work. It requires more configuration, and uses WAY more system resources that could be better spent.

I also spent almost an entire year, maybe more, developing a DOS coherency model. Changing everything is just my excuse not to get things done.

Achieving stability is possible even witout full VMs, and I genuinely do not want to do multiple address spaces.

So I will keep the existing design and continue to refine it.

# December 18

I should probably rename the files so that they are all lower case. I want to follow the convention of lowercased header files within C.

## Hash table dispatch for opcodes?

Technically not a hash table, but if I list all the opcodes emulated by SV86, I can use modulus to access a reduced lookup table.

This is a bit less safe though. An unrecognized opcode will potentially be executed as a totally different instruction in some cases. This would normally be a bluescreen which at least prevents more problems. It can be mitigated but not eliminated.

> BTW what IOPL does it use?

These are the opcodes that are emulated. BTW IOPL=3 means that it will try to access a real IDT entry but ...
```
CF
9C
9D
FB
FA
```

Wait, how did it actually even work? INT normally traps to the monitor.

Before I handle that, note that the last 4 bits are always the same in the emulated opcodes. So yes, this can be done with 16 entry lookup table.

IOPL is set to zero in SV86 mode. That is what the code says. IO operations probably work though. I was able to print characters...

Yes, but still, I did not actually test it fully.

But I was also able to get characters! Yes, but the keyboard interrupt pulls from the queue and does not even do any IO.

Maybe if I tested another BIOS keyboard function, results could be more accurate.

Regardless, IOPL=0 means that the IOPB is checked and if it blocks, it is illegal. That means I get a #GP and must emulate the opcode.

IOPL=3 makes no sense at all. It is completely useless because the IDT is directly accessed.

Actually I think the plan was to use IOPL=3 as default for user programs so that real mode can quickly enter protected mode for most interrupt vectors. This was the fast entry mechanism.

Which is fine and will work. But SV86 cannot call any of these vectors because they are not meant to actually handle it.

So I can either actually emulate the IO opcodes or perhaps use an IOPB with allow bits.

iret is actually IOPL sensitive. The manual:
```
#GP(0) fault if IOPL is less than 3, to permit emulation
```

That means iret is emulated as if it executed the same way in real mode.

So IOPL=3 is 100% impossible. But in a regular ring-3 process running in V86 mode, this is not a problem, right? Interrupts are emulated whether hardware or software. iret will just continue execution to where it happened.

This still might be an issue for DPMI real mode callbacks and mode switched. I have to think about this.

Okay, but if the program is in real mode, it can call INT which checks the LIVT and goes there if a handler is present, and simulated an INT call in that case, because user hooks take priority of kernel-level hooks.

If the program does an iret at this point, it will just go back to where it started.

iret in PM on the other hand is completely illegal and DPMI requires the use of retf instead.

In the event of SV86 or a hook, that is contained entirely in the kernel so it does not matter.

> The IDT is the same size as an IOPB, so keep that in mind.

Wait, WHAT?

Moving the cursor in text mode requires changing the VGA registers, which clearly worked last time.

Actually I did have an IOPB, and it allowed all ports by default (setting them to zero). That is why it worked.

## Second stage handler issue

If a DPMI program in an mode (mostly RM) calls an INT vector that is hooked by itself, a second stage hook will actually not be called!

I am not sure how big of a deal this is, but it means that behavior is different between a DOS extender and OS/90.

For example, if INT 10H is hooked and INT 21H prints text to the console, the usermode-supplied handler is never executed because the kernel takes control.

The solution is to implement the INTxH function in such a way that redirects to user-mode handlers.

But the problem goes further than that. SV86 also needs to handle this possibility too. If an INT is called and the process is in real mode and has a handler for it, that needs to be called first. And we have to handle return chaining as well.

Lots of programs modify vectors. RBIL is full of examples. Many of these calls are in terms of one another.

In that case, it probably would work, if I use simple logic to handle the INT call.

## INT Handling

V86xH is fine as it is. It will need no modifications.

INTxH will have a kernel and user option. It will also be very complicated because it can exit and leave preemption-disabled sections.

There are problems with using INTxH to make V86 calls but not giving it a pointer. It makes it harder to save the registers. I will probably fall back to the argument.

## User INTxH

Real mode INT or reflection occured:
```
if (user assigned a vector for V) {
  Simulate INT for process and return
}
else {
  Call handler chain
  if (INT was consumed) {
    return;
  }
  else {
    // Sure about this?
    // It only happens if there is no handler, so it should be fine
    SimulateInt(current_vector);
    next_vector = EnterV86(context);

    if (next_vector is valid vector /*not termiated*/) {
      INTxH(next_vector, context);
    }
    else {
      SimulateIret();
      return;
    }
  }
}
```

This is a recursive algorithm. That isn't bad because it makes sense in this situation, and the registers are passed by reference.

EnterV86 may be a bit more complicated though. It requires INT and IRET to be simulated.

Okay, maybe this will work.

# December 19

The only clarification to the code would be that INT if a handler is assigned is a simple change in control flow of the program, and it is implicitly recursive (a further INT is handled by this function again, and IRET does not need to be handled because it is automatic).

## printf debugging and building printf

I do not have a working printf implementation. For basic logging support, I do not actually need printf at all, only a simple string formatter that outputs to a log buffer. Extra stuff is just bloat.

However, printf CAN be made to work under C89. It is just complicated.

The long long type and "hh" flags are the only real additions, which can be implemented easily.

long long can be handled by fetching two 32-bit values from the stack (they exist in little-endian order). Technically unsafe, but works.

The only issue with my code right now is that it uses a totally unportable computed goto array (more than one actually) when I should just assume that the compiler can optimize a switch case to something better than compare and branch.

Testing long long support will be quite strange. I can write printf using open watcom so that I have access to the default U/I64 type, and use that as a drop-in for long-long.

If it compiles under Watcom, it should work for GCC as well, so long as I do not use any strange extensions. There will be no inline assembly.

I will be using a number of interesting techniques:
- Saturation arithmetic for buffer overflow (optimized on Pentium Pro, P2+)
  - Safe and easier
- Clever conversion technique for integers that uses no division or lookup table
  - And is stable for 64-bit conversions too
- Minimum branching by implementing permutations of integer conversions

I will use 32-bit open watcom printf as the reference implementation. int is 32-bit, so is long (as in SysV i386), and everything else is as expected.

I am not sure about the sign of char though, but that can be conditionally handled if needed.

I think I should restart printf (again) and do a total rewrite.

# December 21

## OSNULL

null pointers cannot be dereferenced in standard C. If the compiler finds a code path that can be proven to have undefined behavior, and the ABI does not define it, then it is within the right to assume that path is unreachable, and it can emit an abort trap.

In cases where undefined behavior only happens under certain circumstances, the risk is taken, but the compiler can remove any kind of "check" for undefined behavior because it may be redundant.

That means if `*(char*)0 = 1` is written, it is within the right to abort at that point, because it is undefined and can do what it wants with it, up to and not limited to removing it entirely or trapping like in this case.

That is why the OS encourages the use of OSNULL in all cases. It is much safer. The Linux kernel uses regular NULL.

Null pointer checks should not be done after dereferencing as that would be totally redundant. However address zero is valid in OS/90 and the last page is not.

## How to run the kernel

First of all, I am renaming all the files to lower case, because UNIX is sometimes case sensitive, but macOS is not by default, and neither is DOS.

I want to be able to include files using lower case, because it is C convention, and GCC may be case-sensitive itself even though the FS is not.

It is, I just tested it, and so is clang.

One of the issues with the build system is that it uses mtools and requires hexdumping to find the PBR before I can mount correctly, because mtools does not actually support partitions.

I have this: `drive c: file="$PROJECT/../FreeDOS.img" offset=32256`

Terrible, and macOS allows mounting FAT-formatted img files with full R/W access, as does Linux with loopbacks.

macOS uses hdiutil to do this. It is like `hdiutil mount FreeDOS.img`. Then it is mounted as a volume (needs to be unmounted for emulation though).

This command also gives a space-separated table for the mount location.

I have to be very careful with LFN though. FreeDOS has no LFN by default and files will end up invisible until an FS driver is loaded.

### The project layout

There is a list of modules that are installed like they are on UNIX, by building and installing. I have not yet considered zip packages yet.

The shared module is not really an actual one though. It is not installed, and contains code and buildable submodules that can be linked into kernel and user software.

Here is an idea:
- `make release` or `make debug` to build
- `make install` to install
- `make uninstall` to remove, or done to remove before reinstalling

It does not handle config file migration, versions, and those things. This will work fine for most things because applications will follow a safe installation process unless they are part of the system, like `.config` on UNIX.

### Build and run script

I need to be able to run the release and debug builds. Each module can be built in release or debug mode.

# December 25, 2025

I will leave aside the other project for now, actually. OS/90 is much more interesting.

## printf debugging

Technically I do not need a real printf implemetation, since I can use a custom logger that uses a simpler subset. Pretty-printing is completely useless for debugging, but it is good for anything the user is meant to see.

I do need to accelerate kernel development with low-level debugging. It will not be a real logger, but a debugging-only print statement of sorts.

It just needs hex, int (signed and unsigned), and strings.

It is more dangerous though, because I do not get the checks provided by GCC, unless I use a printf style.

So I may want to actually implement a real printf. That is WIP and going through a redesign.

# December 29, 2025

## Debugger output

I will not go as far as to implement line stepping and other features, or even a GDB stub or something like that.

My expectaction is to use:
- GCC ubsan
- Output to port E9 for debug logging
- assertions
- Emulator-specific traps/aborts (xchg bx,bx)

ubsan will add array bound checks, null pointer checks, and also overflow instrumentation.

Port E9 may be supported under qemu as well, but I know it works on bochs, and is a reserved port on x86. Debugging is often done using a printer or COM port in these situations, but this is not possible in my environment.

So E9 will be the standard debug output port. The only issue is that streams are not separated. I would prefer that IRQs log somewhere else.

IRQs are supposed to be simple enough that they would not actually need any serious logging. There are also no asserts available.

# December 30, 2025

I guess it will be that time of the year very soon when I have to update all the copyright notices. Only for things I actually modify, of course.

## The licensing

The C library and related software will be licensed under the LGPL v3 because it is annoying to deal with otherwise. Requiring people to write OS/90 software as open source is quite extreme, and not my intent at all.

But the C library is not actually part of OS/90 necessarily, although the OS will not function at all without its modules and code.

So I should handle the licensing of the OS/90 C runtime library with its own name. That means the libc needs a proper name. libc/90 or something like that is just repetative.

Anyway, I can use whtever name I want, so long as the name in the file is proper. In glibc, the phrase used in the license header is "This file is part of the GNU C Library."

I will call it: "the OS/90 C runtime library"

## Hexdump in debugger

Actually, this is useless, because the emulator already has a hexdump, and can save to a file, which is something I have used.

# December 31

Beware of the header files. The C standard includes certain definitions through more than one header. size_t is one example.

clang handles this with a lot of macros which are checked by the preprocessor.

This was the hexdumper, it has problems, but mostly works, tested with text as well, it goes to the code dump:
```
static const char lu[16] = {
    '0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'
};

static void hexdump(const unsigned char* data, size_t size)
{
    char linebuff[78];
    linebuff[77] = '\n';
    linebuff[59] = '|';
    linebuff[59+17] = '|';

    for (unsigned i = 0; i < size; i++)
    {
        if (i % 16 == 0) {
            memset(linebuff, '0', 8);
            /*
                Space filling must be done because some digits may be omitted.
            */
            memset(linebuff+8, ' ', 51);
            memset(linebuff+60, '.', 16);

        }
        else if (i % 16 == 15) {
            fwrite(linebuff, 78, 1, stdout);
        }
        else {
            linebuff[10 + (i % 16) * 3] = lu[data[i] >> 4];
            linebuff[11 + (i % 16) * 3] = lu[data[i] & 0xF];
            if (isgraph(data[i])) {
                linebuff[60 + (i % 16)] = data[i];
            }
        }
    }
}
```

The code dump needs to be its own repo, but private because of the dubious licensing. Making anything there public domain will require changing all of it.

> malloc should actually return null when memory is exhausted.

I have my doubts I actually worked on sv86.c since 2022. I should check the repo.

Yeah, I did not. Claiming the copyright 2022-2025 is wrong. I have V86.c but this was completely different. I totally rewrite the whole thing.

BTW I found some information about decoding ports:
```
//------------------------------------------------------------------------------
// Brief:
//  When a userspace process uses IO operations, it is necessary to decode it
//  and fully virtualize the instruction.
//
// opcode:
//  A pointer to the instruction to decode
// bits32:
//  Is the requesting mode 32-bit?
// dec:
//  Output structure
//
// Return:
//  A boolean, false if the instruction is IO, true if not
//  If not IO, contents of the decode struct are invalid
//
// Some opcodes, such as IO, have hidden parameter bits that are not
// documented in the manuals and are instead listed as entirely separate
// instructions.
//
// Layout of an IO opcode:
// |S|1|1|0|V|1|D|W|
//
// Bits if one:
// V: Variable (uses DX)
// S: String
// D: Output
// W: Word
//
```
Still no sv86.c as it exists now. I basically rewrote the whole thing, even if I just renamed the file.

I should change it to 2025 then. It will be 2026 soon.

## What about this journal?

The journal is public, I have always been aware of this, and I have no problem with that.

But do I have to license it too? I would prefer to release it to the public domain. GNU documentation license is excessive. But it is 100% a copyrightable work and is All Rights Reserved by default, so people cannot even legally copy it.

I could write the license so that it allows copying it verbatim but not changing it or claiming credit for it. Quoting it is fair use and protected by (C) law unless prohibited by the license.

type.h has been renamed and moved constantly but actually has many of the same components, and I worked on it since...

2022 actually. The name OS/90 first appeared in the April 20 commit in 2022, but was decided on earlier.

So type.h is the oldest file still in use.

Apparently I did not modify it through the entire year of 2023, which I kind of doubt. Either way, it won't matter since I am witholding the current repository and re-releasing it once the licensing is taken care of.

I can use a CC license, but that is "irrevocable" in the sense that people who copy the work rely on the license, so "changing" it is not possible.

I could probably not relicense the OS/90 C library or it would invalidate any other software people could make with it.

I can also use the GNU free documentation license. I really do not care if people want to print and sell copies of my journal, or make annotated copies of it as a derrivative work. The GFDL also requires the title, if any, to be changed in new copies if there are modifications, but I do not currently have a title.

# January 3, 2026

I will be moving printf here. It will be in the C library folder with most of the shared modules.

> I think OS/90 could use some linked list primitives. Dynamic arrays can simply use realloc.

## malloc?

This has to exist, even though I have plans (not written here yet) to implement some garbage collection for immutable types.

### The idea

Unless memory is tight in some way, memory should be allocated in a practically zero cost manner. Just increment a pointer, like with the stack.

This is how the fastest GC-based allocators work.

However, I have to consider the most important constraint: it MUST not use sparse address space allocation! This makes heap validation harder and causes the kernel to trap when buffers are overrun.

None of the clever tricks used by multithreaded allocators are needed because malloc will not be multithreaded anyway.

### Implementation

OS/90 malloc will use uncommitted memory, but it will be transparent except for maybe some hints to pre-allocate a range of pages, which should not affect ordinary function.

My previous idea was to use heavy amounts of slab allocation along with a bit scan lookup table (which is critical for performance).

Another constraint exists. If memory runs out, it MUST return NULL and indicate failure. Maybe in the kernel it will return OSNULL for safety reasons.

I think some operating systems have a habit of eagerly allocating virtual memory when it cannot provide backing for it. In OS/90, the VAS will never extend further than physical memory and pagefile space.

Data structures used to manage memory can be held in sparse locations. Such as a linked list containing only pointers to free memory and another to used memory, both used for allocation and deallocation respectively. This has cache locality benefits too.

Why do this though? A free list is not bad, but an allocated list is not.

Actually, the free list is probably best to implement as a page-based dynamic array. Entries don't need more than 8 bytes in practice, maybe even less.

I can also use a simple linked list heap but use first fit until the heap is perhaps 75% in use, and then switch to best fit after, and I mean while iterating at the higest entry, which is the free area at the very end.

Best fit can prefer an exact fit based on the granularity but it should not go that far into the heap.

If any region on the heap is significantly larger than the size being allocated, it should imply that more searching is required, maybe using an average?

By 75% in use I mean by all the allocations added up.

## API of printf

For it to work for snprintf and also fprintf, it needs to be based on a single API, and that would NOT be vsnprintf because that is just snprintf, and not sufficient (at least efficiency-wise) for that purpose.

Instead, it will require a write callback or maybe something to allocate a buffer for implementing asprintf, although that is technically a GCC and BSD extension.

```
int _os90_printf(_Printf_allocator, const char*, ...);
```

If the allocator is Null it will allocate on the stack the correct amount.

# January 4

## strtoul

I need to run some more comprehensive tests. It is safe to run strtoll and strtoull on macOS ARM because long long is 64-bit.

Okay, I set up a more comprehensive testing system. So far the return values for strtoull are perfect, but the return index is totally wrong.

I have yet to deal with erroneous inputs but so far it seems to work.

BTW the standard actually goes to the MAX of the type in the case of an overflow, which happens in my case.

> Is the end_str set if an error occured? Is the result undefined.

Yeah, I need to look at the ISO C standard instead of using cppreference. Maybe I should be a partial rewrite of it, because now it is more failing tests after changing some of the condition checks (it should be the same right?).

A robust strtoull function needs to handle these possibilities:
- Empty string
- Whitespaced string
- last character returned correctly

## Note

I need to migrate my discord to the main email, and update the password. I plan to use it for OS/90-related communication.

## More on strtol

Now that I am reading ISO C instead of cppreference, I can get some of the missing details. The "0x" prefix or "0X" are allowed if the base is 16.

The grammar of the input string is defined as:
```
[leading whitespace][prefix](number)(non-digit-chars)
```
It does have to be null-terminated, or at least have an unrecognized character.

I will go back to printf for now, but now I know to use reliable sources. BTW, it is not necessary to have a complete C library, just make sure that the features implemented are fully working. Completeness is not needed when only a small subset of features will be used by OS/90 and common software.

# January 5

I really hate the min/max inline functions. And the itoa64 thing as well. I should just use C++ and generics. There is nothing wrong with this, and many C libraries do use C++ to implement some features.

I already do not care much for compatibility with pre-ISO C++, so I can write it the way I want to as well.

```
So I can do this:
template <typename T>
static char* itoa(T x, char* b)
{/*---------------------------------------------------------------------------*/
  static_assert(std::is_unsigned<T>);
  do {
    *(b--) = x % 10U + 0x30U;
    x /= 10;
  }
  while (x != 0);

  return b+1;
}/*---------------------------------------------------------------------------*/
```

And call it with `itoa<unsigned>` or `itoa<unsigned long long>`. It has to use an unsigned type though, and static assert is a C++11 feature.

The only issue with this is "purity" and "historical reasons" but none of those apply here, unless I am opposed to C++11 in particular for reasons relating to self-hosting. Although C++98 works well enough for this anyway.

I mean, why use this?
```
#define ABS(Ts, Td, name) static Td name(Ts a) { return a < 0 ? -(a) : a; }
ABS(unsigned, int, i2u_abs)
ABS(unsigned long long, long long, lli2llu_abs)
```

When I can use

```
template <typename T>
std::make_unsigned<T> Abs(T a) { return a < 0 ? -(a) : a; }
```

The only question is how much C++ should I end up using?

> Note, strtol does not change errno on success
https://man7.org/linux/man-pages/man3/strtol.3.html
> BTW there are special rules for signed numbers. Underflow returns LONG_MIN and overflow gives LONG_MAX, while unsigned is only ULONG_MAX.
> It is possible to implement strtol with strtoll, and same for unsigned. IDK about one procedure for both though.

# January 5, 2026

## Is NULL possible?

There is no reason for address zero to be available in ring-0 or ring-3. I can make null dereferences impossible by making the zero page non-present and single-stepping through the instruction that accesses above it.

The problem is that it may hurt performance for programs that use the zero page, and there may be software that needs to use it.

It is more manageable in ring-0, but in ring-3, the flat model is always permitted.

Yes, but the context switcher has to swap parts of the BDA, which is in the zero page.

# January 6

> A float conversion can be done easily if the value is in range of a 64-bit integer. This is done with one single cast, and covers all legitimate use cases.

In NodeJS:
```
> 9007199254740991.0
9007199254740991
> 9007199254740991.0+1
9007199254740992
> 9007199254740991.0+2
9007199254740992
> 9007199254740991.0+3
9007199254740994
```

And in C (output):
```
9007199254740992.000000
9007199254740992.000000
9007199254740994.000000
```
This same fuzziness can be observed. Not only are the values dot differentiable by the first digit, they also do not compare equal at least in JS.

MAX_SAFE_INTEGER is set to 9007199254740991 and is very high and in 64-bit range. That means I can convert to an integer at minimal cost.

Wait, really? This will work, sure, but technically anything that is within the 64-bit unsigned range is exactly represented. This is just for comparisons.

I tested it in NodeJS (same as C double) and there is no strange behavior when dividing by 10.

Anyway, casting a float to a 64-bit integer is not that expensive and avoids having to use a divide loop to convert digits.

# January 7

Any floating point number >= ULLONG_MAX is acceptable.

## How %n is handled

Giving %n a format handler is a bad idea because I have to pass the number of printed characters through two layers of indirection. It is better to handle it within the handler.

I can always use a variable for the number printed. This is way simpler but limits logging capabilies in any kind of critical section.

However, interrupts are disabled while logging in the kernel, so there is no reason to worry about it, and this includes debugging as well.

I think a variable is fine. It makes logging faster because there is no pointer.

Additionally, I can make the va_list a variable too and avoid using a pointer.

Format handlers will remain the same and return the number of characters printed, because this is easier. They will not even have access to the variable because it will not be declared there.

Why not return a pointer to the end of the format in decode()? It makes sense to do this. That way, I can avoid iterating over non-format characters a third time, which should be faster.

It also simplifies the decode loop.

The only issue is getting the size of the buffer, so an out parameter needs to be used. It can work like strtol.

## How non-format characters are handled

Maintain a last ending, and a current ending.

When a % is encountered, handle all characters from last ending to the recently found format with format_s.

# January 8

## g_chars_printed

I made this a global variable, so I guess the format handler functions do not need to return anything. They will update the variable directly.

## Should the buffer also be global?

The point of returning the number of characters printed was to add offsets into the buffer automatically. I should bring it back right now.

The reason I made chars printed a global variable was to implement %n, which is fine. It has to stay, but it should not be accessed directly in other cases.

I probably thought about the buffer thing in the context of commit and duplicate. I think it is better to be explicit. The buffer offset is local then.

## %n again

There is no reason to handle %n in the decode phase. It provids no benefits. g_chars_printed solves the problem immediately.

Okay, but I do have to obtain arguments by their size, and %n does not make this easy. Unless I remove the "execution" part of %n from decode which is possible. I only need to fetch the argument anyway, and the execute phase has to at least be a no-op, which it is by default.

Yeah, but this is a slower solution. Getting the pointer and putting it back in the structure is a redundant copy.

# January 9, 2026

This is so strange. "%%" works but only when I write debug messages. Otherwise, it fails?

It sometimes works but the handling of end_str for decode does not work.

I really wish there was a better way to print the substrings, but there truly is not.

Unless I copy the format string and tokenize it..

Why? I can just rewrite the code better.

handle_s will be very slow to run for simple substrings. I could use a more efficient variant, like handle_s_simple or something.

It will also be really slow for characters too. Same thing can be done but for single character substrings.

I cannot patch them in later because the length of the conversion must be known exactly.

Maybe not?

Using an automatic format record seems inefficient, but I can make it better using a simplified handle_s.

# January 10, 2026

I am not so sure about this whole thing. I understand that the competing printf uses a callback, which is way slower in general, but it also interestingly uses way more stack space.

Mine uses more than necessary. Padding costs space for example. That is one of the several costs of eliminating the bound checks.

The cost is not massive though, but also the length of the string requires that many dwords divided by 2, plus 2.

So something like "Hello, world" requires 32 bytes.

This is negligible. The buffer will take up `strlen(format)*2` bytes. The buffer requires length of the string plus whatever the formats are.

YK I could perhaps use some preprocessor trickery, maybe to convert to the internal format directly? Implicit declaration can be a fallback.

But this requires even more stack space.

Like I would do:
```
printf("i=%i u=%u", i, u);
```
Into
```
printf("%s%i%s%u", "i=", i, " u=", i, u);
```

This is completely impossible in C.

I try to avoid these bound checks for a buffer, and also because I need to print INT_MAX characters for regular printf. I can still preprocess the string and get an approximate size. This is easy to do and is already implemented.

However, if I am worried about too many branches, remember that every character in the format string has to be looped through, which almost certainly needs branching.

In fact, there are going to be 14 branches just to print hello world.

Printing an integer will require maybe 2 or 3 bound-checked operations, which is just one branch.

Technically 4-5 branches exist in the basic printing routine depending on how it happens.

Anyway, point is that many branches occur in the loop that handles the % signs.

> strchr loop?

I can make the bound check worth it if I simplify the decode process, which will use a huge branch table and additional branching.

Anyway, point is decoding actually branches so many times that bound checked writes to a buffer are negligible. It also does not account the cost of converting, which requires 10-16 iterations, all controlled by branches.

So altogether a simple `"Hello, variable i: %i", i` requires 20 branches to recognize the non-format characters, basically none for the decode loop (it only goes up from there). Then between 1-10 branches (the algorithm for it is good though) and BTW I am still using an intermediate buffer even though in theory I do not have to.

# January 11

What I essentially proved is that branches do not matter than much because the string itself has such a high branch cost.

I do really need the preprocess capability though, because allocating a large-enough buffer is essential for implementing printf.

BTW I can tokenize the string into an internal buffer with indicator bytes that can be scasb'ed efficiently to indicate when to use a format record.

Okay, what is the plan?

The bound checking has barely any cost.

Wait a moment, if I am doing preprocessing, which is necessary anyway, I already know my buffer is large enough. The only problem I have is writing the non-format characters, which I cannot do until the format records are generated.

Unless format records are executed as they come, and the buffer is updated gradually.

Just write the characters to the buffer and if a % is found decode and fill out the FR, and then execute it.

Not even that hard. Why did I overestimate the difficulty so much? There is no reason to execute the format records in another pass.

What? How am I supposed to do this if the buffer is not even allocated? It does not exist yet, unless I decode the formats. This requires locating the formats.

> Why use u32, i16, etc? uint is highlighted. So is ushort. long is never used and char is usually set to unsigned.

## printf

# January 12, 2026

## printf

Format records are not cheap, so there is nothing wrong with a simpler solution.

Anyway, there is one issue so far, I have not used the token count!

I really should, and I can combine this with strcpy to copy them to the buffer while advancing through everything.

Why though? It is not needed, and strcpy isn't faster than what I have. Just remove the count and reduce register pressure.

# January 13

I changed the token delimited to ^ instead and it all fully works. %% works and %i also partially works. The details will not be put here.

Unfortunately, it appears that DJGPP has a non-compliant printf. Like it would actually cause serious problems, yet nobody ever complained about it.

The minus sign must take up one padding character, but DJGPP prints the padding unconditionally. glibc and macOS both don't do this.

It is justified by the standard, actually.

## Next steps

I need to test the printf implementation on a SysV/i386 compatible system with a proper C library to compare to.

Actually, DJGPP works just fine. I had a stray space being printed before the final output for some reason.

It looks like writing one less character makes the output work correctly. Maybe something relating to the null terminator I put into the tokenized string for debugging reasons? I no longer need it now.

Also, the assertion in the helper failed which is 100% an error happening somewhere.

I think the approximate buffer size is not big enough.

Okay, the problem is now fixed.

# January 14

## Test suite

I will test against the expected output rather than compare to the

These will be the tests:
- Basic functions
- Signed integers
  - Signed and unsigned BF
  -
- Characters
-

FLAG: Macros with executable code should use `do {} while (1)` because single-line if-statements will have problems.

# January 15

## Hexadecimal output

This is the same as printing an unsigned number with the usual simplifications to the signed implementation, BUT the prefix is two characters, and 0x/0X is used depending on the capitalization option.

### Continued...

I would prefer not to bloat the common code path here. The 0x extension is the same as a prefix but as two characters. It can be represented as a two-byte array to memory copy, or single short.

I don't think I can simplify it that much though, except for the fact that the prefix either exists or it does not.

It basically works the same as signed.

Octal actually adds one leading zero with the #.

## Can I directly write to the buffer?

I have to check the size of the integer, but in theory this should be possible.

The only issue is that I cannot know if the padding and minimum zeroes will be overflowed, because chars_gen is unknown.

Because the converter functions work backward, this is an inherent limitation for default padding.

Actually, this is a problem in general. The intermediate buffer is unavoidable.

The only optimization that makes sense is maybe using a switch case to avoid branches, but I have already proven there is almost no gain to be found in doing so. Most of the branches happen in the string processing.

## libc static linking

I basically made a good case for statically linking the CRT in the case of debug builds. That way, a library assertion failure is a program failure. Obviously they are just special cases of an assertion.

However, the library can perform two assertion types, an interal one or a external one. For example, if a pointer should never be passed as null or UB occurs, the function can do something like `client_assert(ptr != NULL)`, and perform `host_assert(...)` to validate internal state. This is used by library implementation files ONLY.

I only want to statically link the debug build of the library because it is much more convenient for testing purposes and does not waste time linking the entire library into the program.

But wait...

Programs load faster if they do not use dynamic libraries. This is a better fit for command-line programs. There are ways the library can be shrunk to a manageable size, such as having floating point free implementations of printf linked to programs that do not use float at all.

As with C++, one only pays for what they use. And consider that Windows programs prior to 95 were compiled with the C library and that was usually statically linked because requiring people to install a C runtime was not always practical. And C++ is almost entirely based on templates.

I have not yet decided on what command line tools OS/90 will have. I have no current plans for POSIX compatibility, so I may need to use the DJGPP tools, which won't really work. Maybe I can use the Plan9 and BSD tools? They may be simpler, and I can add extensions as needed.

I can always write my own, and let DJGPP provide the porting platform for the rest.

And I have mentioned before that I can support the DJGPP startup process to some extent so that these programs can run efficiently. Somehow I will need compatibility with DOS programs at the command line level.

DJGPP comes with exe2coff which can remove the stub, and I can make this part of the OS, or I can

Then I need to load the COFF file and I suppose execute at the starting point. There is little to gain from reimplementing crt0.

I have not decided on whether I want to implement an Linux compatibility layer, because then I would prefer the elf format. If I do that though, it will likely be at a much later time. Not really a priority right now.

## COFF Loader

The code for this is semi-working and tested on libc.a from DJGPP itself. I can read the symbols and some other things, but it desperately needs cleanup and I should avoid the dynamic allocation, along with the strange attempt at a dynamic array within the context struct.

Also, I would prefer to not rely on the DJGPP headers at all, but I will use them as a reference.

There is also nothing wrong with static limits. I see no reason why there should be more than 32 segments in a normal program.

How many are there in practice?

text
data
bss  (technically not a real section)
eh_frame
comments
...

Not more than 24, probably.

Not really, I asked ChatGPT, and the real number can be more than that. It is not something to be relied on. I doubt section info will take that much space anyway.

### The existing code

It has some good ideas but it is of very poor quality, and only works under DJGPP. It should be rewritten to be at least somewhat portable, so I can test it natively.

I should be careful with COFF though. There may be differences between implementations.

ChatGPT is certain that the format used by UNIX-hosted GCC and DJGPP are exactly the same. I do have access to the COFF format (along with the EXE spec too since PE is just an incompatible extension of it) and have actually used both for the existing code. Going forward I will compare the two and watch for any incompatibilities.

What the MS spec does not define is the GNU optional header, which I can find in the DJGPP spec.

### The API for coff files

The purpose is to load the executable image. There are relocations that must be resolved, and if they reference a symbol, a callback needs to be used so that it can be looked up.

# January 16

## printf changes

Prefixes are changed when the space modifier is used, so the provided lookup table needs more entries and indexes will work differently.

It can be "2D" or multiple the space boolean. BTW plus sign is incompatible with space.

But how would I do this? Probably something like before.

```
  const char pfxch
    = "\0-+- -" [ !!(flags & F_PLUS) * 2 + !!(flags & F_SPACE) * 4 + N ];
```

There are 6 entries and it does work. It will also work here, but with strings.

```
{"","-","+","-"," ","-"}
```

Anything else can partially define the table based on what C does not define for that format.

But what about the alt specifier? That can be added, but it has to be compatible with ALL OTHER flags.

Yes, but it is only valid for (x o f g a). These ones either have no effect on the prefix or they only effect the prefix and are not based on the sign whatsoever due to the unsigned type.

What this means is the table can have maybe one entry added.

Wait... the incompatibility of space and plus can be used to alias a F_ALT. If both are true, it can be F_ALT automatically.

Also the above pfxchar code is actually very redundant. Each of the flags can be converted to not use any of the boolean operations.

Plus and space are directly next to each other, so it can be shifted once.

Here is an example:
```
  const char pfxch = "\0-+- -" [ N + (flags & (F_PLUS | F_SPACE)) << 1 ];
```

If both plus and space are true in the case of F_ALT, the index is:

```
0b11 << 1 + N
```

I will quickly prove the above theory first.

Actually they are not the same!

Okay, removing the shift by one was the right call, since they were already shifted.

## Applying this to the # modifier

This is the expression: `N + ((flags & (F_PLUS | F_SPACE)))`

When both are true, which is F_ALT, this will be:
`N + ( flags & (2 | 4) )` = N + 6

This means it is out of bounds of the current string, which is expected.

So altogether, we can add two for a negative+alt and positive+alt into the table and keep the same formula.

## Precision field

This adds leading zeroes instead of minimum characters, which is very much incompatible with the current procedure, but they will be appended to the end anyway. I suppose there is no way to space pad and add additional zeroes. Zero padding probably was added for that exact purpose.

The call is different but the same procedure works fine.

## The switch/case

Why should I handle things like F_PLUS in the switch? It serves no function because the + prefix is determined by the table using the formula.

  `N + ((flags & (F_PLUS | F_SPACE)))`

Using the switch/case to do it makes the table redundant, and the prefix does actually matter.

The reason for that is plus can be used with 0x for float conversions.

Things like F_MINUS and F_ZPAD are the only conditions that are actually relevant here, and they are not compatible, along with nothing at all.

Unless perhaps I get clever and add some optimizations for the unsigned path, where negative is part of the bit field.

In such a case, the table still has to exist, but I can avoid some wasteful calculations.

F_ZPAD may also come with F_PLUS. Remember that.

# January 17, 2025

Plus and space technically do require different code paths. This is not incompatible with the table at all.

F_ZPAD is probably best handled using one method rather than several.

F_MINUS changes the padding, same as F_ZPAD, so it means anything that changes the prefix options (F_PLUS) is excluded.

It is already known what the relevant prefix is, but it is possible to optimize the code a bit and avoid this entirely. As stated before, only F_ZPAD and F_MINUS actually matter, and because they change the padding, while the prefix is already determined.

So if I want to do this "optimally" I do not actually need 6 conditions at all. It is more like 3 since all the space/+ cases are gone.

Unless I chose to simplify unsigned output by making it part of the cases. This gives 6 conditions and provides faster unsigned conversions.

I would get the current one working first.

The possibilities are zero, minus, and nothing at all. Both is impossible BTW, so F_ALT can be defined that way too.

This can always be changed to suppose signed and unsigned output as seperate cases.

F_ALT defined as F_ZPAD and F_MINUS does not really make much sense because the table index already relies on `F_PLUS | F_SPACE` and no others.

## The UI

I have decided to do a text UI. The problem is that opening a DOS window requires at least an 80x50 screen, and more horizontal space for the windowing.

I want to avoid stretching on LCD monitors. CRT screens do not have this problem.

VGA text mode can go up to 90x80, which is NOT 4:3 but is technically possible. I found a program called TM.EXE which does this, but the source is not available.

The theory is that the basic 80x50 text mode uses 9x8 characters. If 8x8 characters are used, then it is possible to get 90, but it requires 720 pixels.

720 is almost certainly supported natively by VGA monitors, because VGA can output that.

720x400 is the resolution for 90x50, but this is not 4:3 and is significantly stretched.

To be fair DOOM used mode 13h and the entire rendering engine was build around this stretching, but I am talking about a desktop environment. 320x200 is 1.6, not 1.8, and is still less stretched.

It would be nice to have 80x50 text mode programs work seamlessly, but it may not be possible.

720x540 is 4:3 resolution but I have doubts that a VGA controller can actually display that.

540 vertical means the text is actually uneven, so this can't be done.

VGA is based on characters, and therefore, changing the height of a character influences the number of vertical pixels. Horizontally it is either 8 or 9, with 9 providing automatic separation between characters (unless disabled).

The constrains are:
- 90 characters horizontally with 8 characters
- more than 25 vertical
- 4:3

This is totally impossible. Stretching is unavoidable but an SVGA monitor with at leas 800x600 should be able to display everything anyway.

> It could be done. Think about it.

It can be done with 720x400, which is already the standard text mode, using 90x40. This will be a safe option in most cases. The only issue is making the font legible, and that a monitor that cannot display more than 640x480 will NOT work, although I doubt they will even have a VGA at all.

I need an 8x10 font for this. Maybe I can look at int10h.org for ideas.

The "Master 512-M7" font looks really nice and is 8x10, which works for 90x40.

Still technically not possible to use 80x50 applications though, but the text is at least legible.

Other dimensions can still be supported.

This font is CC BY-SA 4.0 from int10h.org. I am not sure what I can do then. Maybe there is a romdump repository?

# January 18, 2026

## Editor theme

I would probably finish up ATM and then make a text editor if I had the time, but I REALLY need to have an integrated ANSI terminal, which is difficult to do.

But if all I support is codepage 437 it is simplified. Multi-byte characters will simply not exist or they can be transcoded. Curses programs will certainly not work unless translation is done for the extended codes of 437.

Note that C++ is still acceptable. The GCC standard C++ library can be build on top of another C library, including my own if I provide the basic functionality.

## Static linking and ATM/90

Advanced text mode can provide C++ classes like MFC does. But statically linking the low-level library may not be a good idea.

It would waste a lot of memory and the modules will probably be very interdependent. I can however give each function its own section (GCC has this option).

Somthing like the draw library will be almost entirely used by each of the GUI elements, unless of course the operations are inlined, but that is pointless because almost no time is actually spent on that.

So I do have to dynamically link it, but not at the moment.

## ATM

Proper class design takes a very long time. I should not rush it.

Consider for example, the idea of using references or pointers for all classes, so that they can exist in a temporarily uninitialized state until a named constructor explicitly initializes them.

C++ tries very hard to force the use of constructors and requires the object to always be constructed, which is FINE for most things but becomes annoying in a GUI. Having an object that is not ready to use and has a broken invariant is NOT good.

### The types

Window classes, all in namespace wcls::*
```
  BasicW
    ::WithDimensions

  DesktopW
    ::WithControls
    ::WithBgrndPtrn
```

Something like this can work.

I prefer to use invocation chaining (which actually is not less efficient in practice). The object cannot actually be invalid except if allocated as a reference.

Object in an invalid state implicitly is not actually solved by any of this, only partially. The object can be allocated, yes, but it cannot actually be used.

# January 19

```c++

auto dw = DesktopW::make()
  .withControls   (DesktopW::CLOSE_MAX_MIN)
  .withBgrndPtrn  (MKCH(BG_BLUE | FG_WHITE))
  .withTitle      ("Example Window");
  .withScalable()
  .withClientBounds(40, 40);
  .withMinBounds(40, 40);

auto* fb = dw.getFramebuff();
DrawStr(fb, FG_YELLOW | BG_KEEP, "Hello world!");

dw.Present();

```

This can work.

The make function returns a pointer. Except... it does not have to. In fact:

```
int& r = *(new int);
```

This is valid code. new never returns null. It throws an exception on failure which is basically impossible to recover from.

The only issue is the memory leak, which I can remove if I use garbage collection with reference counting. A strong cycle is impossible because of the tree strcuture of the screen objects.

However, sometimes it is not desirable to destroy a window once it no longer has a parent. The above code I wrote assumes this to be possible.

Technically this is not based on reference counting, because a window is not actually referenced that way. It can be borrowed between functions, but this has no effect on its lifetime. The window is destroyed only when explicitly deallocated, or this is done so recursively.

In fact:

```
#include <iostream>

int main()
{
    int& r = *(new int);

    r = 5;
    std::cout << r;

    delete &r;
    return 0;
}
```

This actually works. Having the reference means having the address. It is the same thing.

So returning a reference Java-style is possible, and having an object be uninitialized and not using the constructor init list is possible.

The only thing to consider is that the type needs to explicitly be a reference type. It should also be impossible to copy a window, which is limiting but the only way I can enforce correct use.

I need to delete the copy constructor for that to work.

## Ideas for UI elements

Something like a style or theme will not exist here. I do not plan to have that at all. Colors and fills must be specified for each UI element.

Some possibilities:

### Button

There are different styles of buttons. They require knowing the background color which is limited to 8 options for blink compatibility, and the foreground color. By FG I mean the window containing it. This will influence how shadows are drawn.

I have plenty of inspiration images. I will probably go with the Visual Basic style.

Or I can do something like the RAPTOR: Call of the shadows in the exit screen.

# January 25

## printf

I made a few changes and it seems to mostly work right now. I will leave it for now.

## ATM

ATM will be a complete library. It will require keyboard drivers or the ability to generate key codes for plassing and releasing, as well as checking if any key is currently being pressed.

Typematic is not really a major concern. For a video game, we simply check if the key is still being held after some period of time.

The key codes will be a subset of the SDL key codes because I will be testing it on SDL. They will be written using a function macro, or just an inline function.

## The video library

I will use an in-memory double buffer and only write to the real framebuffer under certain conditions. This is because VGA has very poor memory bandwidth. It is slighly faster with 16-bit or 32-bit writes due to less instructions, but not significantly so. Either way, it is easier to use optimized operations with doubel buffering.

But when do updates get written?

Windows has a function called when a WM_PAINT message is finished. On old version, I doubt this does anything useful, but this exists to allow for a decision to be made on when to update the screen.

I at one point has a very complicated idea for handling paint operations. I do not think it is necessary now.

Now it is basically just a set of dirty rectangles. Although overlapping creates issues.

> The kernel memory manager does not have to be a malloc at all. It can be based on handles, or even capabilities! It should prioritize catching errors over performance. Locking can also be based on ranges.

> Also, if memory should never be modified by another thread (that is, local) it can synchronized, or it can throw an error by storing thread IDs.

## Kernel memory management

It is more important to catch errors than to have fast memory allocation for the kernel. I should do that instead.

```
HF_RDONLY
HF_NOSHARE  // The data is not shared, only one thread may access it.
HF_NOSYNC

Memcap HAlloc(unsigned flags, unsigned size, ...);

void* HLock(Memcap mc, unsigned start_off, unsigned size);
void HUnlock(Memcap mc, unsigned start_off, unsigned size);

```
The point of ranges is to make sure that multiple threads never access overlapping memory within an allocation. The lock count of the segment goes up, but it is incorrect for ranges to overlap.

The whole allocation can also be requested to prevent any problems.

BTW I can use CRC checks to track modification for write-protected regions. This of course will not make it page fault, but it will detect disallowed writes that could occur from a cast to the wrong type.

Although it may be a better idea to have a `const void*` returning lock function. Perhaps, but memory can be corrupted in very unexpected ways.

> Monotonic handles?

### Ranges

Locking ranges can be done using an internal bit array at the cost of space. If any of the bits are already on but must be part of the new range, this will cause a heap corruption error.

Locking multiple times is permitted by design. It is very critical, and range checks make this robust.

### Monotonic handles

Handles will be integers rather than pointers, and they will be integer keys for a hash table.

They will have to increase monotonically so that they cannot be accidentally referenced incorrectly, and maybe have a random top byte too.

I should also track file/line where a heap segment was created.

### Double free and use after free

Because a pointer is used anyway, use after free cannot be caught early. A double free can however, because the handle is removed.

The capability IS a handle. The call site provides the ranges that confirm correct behavior.

Making a use after free mistake seems unlikely because of the manual locking and unlocking, but it is possible to forget to do that. GCC has attributes to prevent this.

BTW, pointers are encapsulated. A handle is always for a heap reference. A regular pointer is for something else unless otherwise indicated.

### CRC

Actually, use after free can be detected, obviously not immediately but the use of CRC means that if the checksum changes while the segment was unlocked, then such an error has occured.

Also, memory should not be freeable without fully unlocking it. The case of locked once can be an exception but I would prefer not to.

The exact line of the incorrect free can be found too, and where it was allocated.

# January 26

The only issue with handles is that the type that they point to is not known at compile-time. This is simply inherent with handles.

## How to test the allocator

It should be possible to build it on top of an existing malloc, since all it does is add extra data. I have no plans to add any real defragmentation to it.

## Full memory validation

This is extremely slow and should not be done often.

## The hash table implementation

My idea is to have a 4K page contain all the buckets.

The information needed for a handle is:
```
typedef struct {
  const char* module_file_line_of_alloc;
  void*       payload;
  unsigned    bytes;
  unsigned    crc;
}Segment;
```

The range bitmap is at the start of the payload, and the segment data is aligned to a 4-byte boundary.

New pages are allocated depending on the highest load factor.

256 buckets exist. The only think needed is a reference count for each of the pages allocated for this purpose.

But what about the linked list? Putting it in the heap means allocations can fail in unexpected ways. An overflow may not overrun the sentinel bytes, but potentially damage the links.

The links do not have to be in the headers. The page allocator already works like this, using a separate MCB chain.

Using an existing malloc to test the allocator is not a bad idea. The only issue is soundness, since a typical heap header implementation may not pass certain corruption tests.

So I probably have to implement malloc before I do any of this.

## malloc

Specializations of malloc are basically dependent on either minimizing fragmentation (best fit implementations) or multithreading (most modern ones). Neither of these cases are very important when the heap is partially uncommitted and has a maximum size.

This is not perfect though. The kernel will consume a large virtual address space for the heap, but this will correspond to only locked memory.

Swapping kernel data is possible, but it will result in a massive performance detriment.

My previous requirement for OS/90 was 2M of RAM for basic operation. Maybe this is possible, but it will be hard to do anything with it. 286 computers often had that much.

I should remember that Windows 95 needed no more than 4M to run and will have more features that OS/90, and a complete GUI. So there is no excuse to not use less.

# January 27, 2026

At this point, printf has basically become production-ready as far as kernel debugging goes, if I decide to use that. Progess is quite good, and I have hardened it with assertions.

The only thing wrong is that there is no protection from a buffer overflow using the output functions dup/cmt. Adding a bound check for the debug build requires memorizing the base address of it.

However, the variable can be elided by the compiler when it is static and not used.

Actually, I should store a pointer to the end of it.

# January 29, 2026

I did add overflow checks.

Now I am thinking about adding hexadecimal floating point.

## printf capitalization

I should make this a flag. It will simplify the code.

## Hexadecimal float literal

This is scientific notation but with two hexadecimal digits for the value scaled by 2^n.

The way it works is that each fractional digit works like in the decimal system, but the exponent is negative and the multiplier of the digit it fractional.

So 0x0.11p0 is equal to:
```
1/16 + 1/32 = 0.066406
```

That is the idea behind parsing it. I a not yet sure about conversions.

## Floating point normalization

Like in quasi-scientific form, it is possible to represent something like 1000e0 as 1e3. The same could in theory be done in floating point, but the IEEE format requires normalization so that each correct value has one representation.

The x87 format is less strict, but it normalizes upon loads/stores. It also has an explicit integer digit.

In general, %a accurately represents the binary data of the floating point value, but trailing zeroes are removed by default.

## Problem with string formatter

It does not handle %a correctly, because of how precision is handled. It does work for %f though.

The solution is to introduce a concept of a "suffix" which is yet another string involved in the calculations.

There are other options. There are two:
- Do the whole operation from scratch to not bloat the main path
- Tweak the inputs and overwrite the data once done.

Actually, this is not necessary, but I do have to change the precision field to zero so that it does not do it in the integer style.

Consider:
0x1.1p1

The `1.1p1` component is part of the data payload. It is generated before calling format_string. Precision must be set to zero.

## long double formatting

1.0 is equal to 0x8.0p-3 because:

```
0x8 == 1000b
```

-3 moves the decimal point right after the one, creating a 1.0.

The nuance is that the integer bit of the float is actually part of the first 4 bits.

That means, I have to extract each group of 4 as I would with a double. There are 8 such groups. I can also stop upon encountering no more digits in the mantissa.

Groups which are zero do not count in the exponent apparently.

The issue with this is that it will not transfer very well to the regular double.

Actually, it may, if 4-groups are used. The result is basically the same. double uses 13 groups of 4.

The first 4 is the whole part of the scientific form. It must be formatted using hexadecimal, maybe using the pre-existing table.

# February 1, 2026

I am not entirely sure double and long double actually format the same way. Something like 1.0 is COMPLETELY different between the two.

Really though?

Yes, actually. I can use some of the same code, but double and long double are not the same thing. 1.0 is 0x1.0p+0 for double and 0x8p-3 for long double.

Yeah, I don't actually think it matters much, so long as the mantissa is obtained correctly with regard for both, since they are obviously not the same format. Because of the bit count and the explicit whole of the long double, they need to be detected somehow.

That means the value cannot be extended to long double because it will not translate to the same thing.

Okay, it is making sense now. I did some testing and it looks like the endianness of my structure was wrong--now fixed. Now I see all the components.

I can make a more generic coverter that takes the mantissa as an argument.

```
Ftox(uint16_t sign_and_exp, uint64_t mantissa);
```

I can write a reverse hexadecimal converter. It can use AND to gradually zero the value until nothing remains, and use rotations.

Not really, because zeroes between the two 32-bit values are not accounted for.

Anyway I already wrote code that does it at least semi-efficiently.

## Strict aliasing

"Unsafe" pointer casts are fine as long as both are not accessed. I think unions are explicitly allowed. But what about union pointers?

> For the UI library, I can have optional object which are references to an object that if accessed generates a runtime exception, with no dereference whatsoever. No line information though, but it can stack unwind.

## Float hex conversion continued

The method of converting the mantissa was completely wrong and caused a segfault.

> Why not generate the whole thing in reverse? This makes the entire process way easier, and I can use existing functions.

> Not for the hex part though. In that case, I have to account for trailing zeroes. The concept is similar though.

> The exponent works like that though.

# February 2, 2026

It works now, but it has a problem. Precision is not handled.

I think the exponent part should use a different pointer (non-aliasing).

The buffer can be extended appropriately to handle the zeroes, and use a fast memset to put them in.

Wait, can the loop actually do this?

No. And a separate pointer is impossible. I need to count the number of significant digits in the mantissa and get absolute difference so that the correct number of zeroes are put in.

Remember to handle "#.0" too (I think it's automatic).

## %f conversions

Now that I know more about the binary decimal system, I will move on to base-10. and go back to %a later.

Long double has a very high reach that would require a 256-bit integer to store the whole/fraction components. This is still a very uncommon case.

Most of the time, the value does not exceed a signed 64-bit value, which is extremely wide.

It is possible to convert the fractional component without any FPU operations. At least in theory. And this would not lose precision.

The issue with extremely large values is that decimal digits are simply not valid past a certain point and possibly cannot be relied on to remain when doing modulo or division. But extreme values need to be correctly represented in decimal form with no loss.

The number of extreme values to cover is very high. Any exponent outside of
[-63, 63] is too large to represent with 64-bit values.

I may be wrong to conflate the largest value with the smallest one.

double maximum is defined as 1.7976931348623157E+308 in the SysV ABI and equals 0x1.fffffffffffffp+1023 exactly.

The idea is that certain values can be converted using 64-bit operations. This makes sense because they can be easily strength reduced.

The method is to do integer division on both components and convert them from binary to decimal. Obviously, the exponent can greatly exceed the number of bits available, but in this case it does not happen.

However, the value is normalized and it is stored sort of like fixed point.

Maybe if I could reverse the bits it could work. Binary division in reverse does not make much sense.

Or maybe I can use multiplication by 10 somehow, and modulo by the original value.

Maybe this isn't worth it.

I would probably have to reverse the bits, which is not a cheap operation but is done once.

The alternative is multiplying by 10 repeatedly based on the precision, which is 6 by default.

Unsigned multiplication is 3 clocks on the pentium and 16 on the 486. It is not as expensive as a division. On the 386 it is quite slow, but only happens 6 times on average, which is about all the precision double provides. Past that point, there is no real reason to use a higher precision.

## Floating point emulation

This will be quite hard, because it has to comply with IEEE rules to a certain extent (document may not be public but I will try to find it) and emulate a complete i487. I am not sure much was added into the pentium FPU, so it will implement just the 486 features.

I also have to do fsin and fcos, which are interesting in that they are NOT actually very accurate in the hardware. Also, for very small values of x sin(x) is well-approximated by an identity function.

This really needs to be done because the C code can use a floating point at any point and it cannot fail.

The way it works is that each place value adds 1/1, 1/2, 1/4, 1/4 and so forth into the final count, but in this case, the fraction is not important. The magnitude of the mantissa can be turned into an integer in this way. Lookup tables can of course be used too but its not necessary.

The explicit whole bit does not seem to matter here, at least based on testing.

> Just do one multiplication with the whole component removed (inexpensive to do). Then I can get all the fractional digits as an integer. Only one FP operation is needed, which is very fast on the pentium. It has to be the unsigned multiplication, not sure how to generate that without inline asm.
> Not sure it really matters though. fmul is generated normally. I am not sure why fimul even exists, unless it does something else.

> Actually fimul is for multiplying an integer.

## Decimal float

# February 3, 2026

## Hardened allocation, revisited

I see very little advantage to the range check thing. It is like the "safe" functions in C11. It is only safe if the number provided is actually correct. There are no CRC checks for individual ranges.

Also, there is no true immutability. It is possible to mirror the address space but have read-only memory when it is accessed as immutable. That way I can immediately detect thread ID and other information.

The pointers can be defined to be different in the case of immutable references.

Immutable locking does not need to be incompatible with mutable locking.

I need to think about this.

> Locking should act as a recursive mutex and be exclusive to one thread.

### Better idea: immutable heap

I can have two parallel heaps, an immutable one and a mutable one. Locking expresses the intent to modify in most cases. When locked for read/write access, the segment can be copied to the mutable heap temporarily.

This reduces the possible issues, but it does NOT fix everything.

Locked segments are stored in the same heap and can still have overflow issues.

### Really?

If I am worried about memory corruption, I could just use a function/macro to instrument allocated region access.

For example:
```
GET(x[2])
REF(x[2]) = 4;
```

Maybe? C++ makes this easier and wrapper classes make it possible to write memory safe code more reliably.

The code can call a bound checker which is aware of the heap and can tell if they are out of bounds. It can also be inline for performance, and use pure or const attributes so that repeated calls can be optimized together, or something.

If I was using C++, I would have Buffer<int> or something like that to wrap it. It would be inline too for ABI reasons. Nothing really prevent the use of C++ and I think I should take more active measures to use it more widely.

```
auto b = Alloc<int>(1000);

b[3] = 4;
```

The only issue is memcpy or something like that. In C++, it can be overloaded (not sure if this is legal).

I am not so sure memcpy should actually be its own symbol. In the kernel, a totally freestanding environment is required. It should not assume there is a C library at all.

BTW in C++ I can just make a method for that. And I can do better by returning the tail of what was copied for stacking data.

The problem is that when the pointer is passed around all these checks are made impossible.

Unless I have something to get the pointer but also do the range check.

```
int Add2Arrays(int* a, int* b, size_t n) {...}

Add2Arrays(b1.range(0, n), b2.range(0, n));
```

Buffer is not even a fat pointer. It is a normal pointer wrapped in a class. The size is always checked by using the heap.

BTW the heap info should be kept as some kind of index or pointer rather than encoded there, to reduce the chance of error.

This can be done in C using type-deducing macros.

```
int Add2Arrays(int* a, int* b, size_t n);

Add2Arrays(AllOf(b2), AllOf(b2));
```

Is this all necessary though? Certain operations which look suspicious can be followed with conditional validation of the heap. It is very unlikely that the bounds may overflow.

The purpose of handle-based allocations is that I can insert frames of partial validation because validating all of it is way too slow.

Also, in debug builds I have plenty of memory to spare and I can just make malloc allocate 4K at a time. If I allocate 4K of memory, I use 16M total, and I can easily emulate a computer with much more than that.

This would not have existed in the 80's and 90's, or would require a very time-consuming emulation done by a mainframe. But who cares anyway.

Page-granular allocations ensure that buffer breaks prohibit any invalid use.

Of course, this feature is only for debugging and I do really need to measure true consumption. It is not even for general testing, but debugging to find a particular error.

BTW it wouldn't even be that bad because most of the allocations will be based on precalculation. It is possible to use different types within the allocation if they do not overlap/type-prune.

For that reason, I should actually avoid using C++, because it intoduces "modern" techniques that are not really applicable.

One example is PCI or ISA. I need to keep in-memory records for each device on the bus.

I have not yet decided how buses will interact with each other.

Anyway, this is not really a big priority. I should get the kernel set up soon.

## Reentrancy of printf

printf currently is not reentrant and uses global variables. It would require disabling preemption to work. I can also disable interrupts so that I can always be able to call it.

That means I suppose I discard printf entirely and build a new one using function provided in the C library.

Also, I need to eliminate any floating point code because the kernel is build with it switched off.

Also, there should be no references to strtoul or anything like that.

An ISR cannot log into the standard log target though, like a log buffer that the user would read (like dmesg).

# February 4

## Decimal float

If the exponent of the float is no more than 63, it should be possible to convert both parts to a 64-bit number. If the exponent is <32, then I can use a 32-bit number.

It actually makes no difference in generated code, so 64-bit is correct.

The only thing needed is backward generation for numbers so I can print the fractional part.

## Precision

The only concern I have is that the float represents numbers exactly, but printing it may not give the same reults depending on the method I use.

I know only a certain number of decimal fraction digits are actually stable across operations, but the exact value should be represented correctly.

I asked ChatGPT and it confirms this is true. For very small values, digit peeling is extremely inaccurate past the stable digits.

4933 digits are used in a large floating point value for the whole component. The exponent is no more than 16380.

This means I need 16380 bits, or 2048 bytes, or integer data. This means 512 double words...

Why all this? I still need to extract the digits somehow.

Yes, but I can copy the fractional bits into this number, or add to it in a loop, although that would require many carry operations.

But that makes it way harder to extract the digits. I can also use a simplified big integer that uses string representation.

/4,8,16,32? Add them into the string number but as decimal.

> For FP emulation, remember that you are just doing fractional binary division. That means doing the long division. The emulation library can be implemented in a header file. It should be tested against an actual x87, and also an accurate emulator.

All the algorithms designed for printing extremely long floats are based on bignums so I have to do something like that.

> Even 32-bit float requires at least a 256-bit number. Although this is much more feasible with integer operations.

Inaccurate float conversions actually violate the standard. Additionally, decimal rounding is a specific requirement.

## The method

I need to write a basic arbitrary precision number with support for addition. I do not expect to need more than that. It can be based on a dynamic array because there is no constraint of reentrancy as with the kernel.

> Converting a FP to integer takes a lot of instructions and is better done with a procedure. Even -O2 generates no helper routine or libgcc call, or O2.

I may use arbitrary precision fractional values for the calculator app, but I do not expect any of this to be useful for that.

The whole component is straightforward and can be converted in the case where it is really large quite easily. The bits basically what it is, but there is the exponent scale.

> The only issue is when the exponent is larger than the number of bits in the mantissa. A different approach is needed then.

# February 5

Apparently the Turbo C++ library implicitly uses the exponential form for large numbers. This is probably not allowed in the standard. I suppose it can be considered a memory limitation.

## How will it work?

For positive exponents [0, 63], it is possible to use shifting to get the whole component. This is not possible for negatives and BTW, the x87 explicit whole digit probably matters here. It can be set and the whole component is always 1 even if the exponent is negative.

# February 6, 2026

> Make a table in markdown of every C99 function and list if it's supported.

# February 7, 2026

## strtod

This technically needs to support inputting DBL_MAX in all its forms. Two abberations from the standard? Come on. I really should do that big int thing.

Even if it isn't perfect, I can at least claim compliance.

Although, in a way, the number is already arbitrary precision. I would have to convert the decimal form to float, and not lose any accuracy.

strtol and related functions are easier to build though, and they currently are not passing tests. I can even implement them natively, at least for the 64-bit version. long is 64-bit on macOS ARM and x86, and so is long long.

## The kernel and logging

printf is genuinely bloated for the kernel. And I already have code written for the logger. As long as a different format character is used to prevent misuse, I should use that instead. It will be the equivalent to dmesg, with support for debugging and giving information to the end user.

The output will go to the monitor screen or maybe a log buffer. For now, it will only print to port E9.

## Getting the kernel to build

The changes made were very minor. It should still build, but whatever I have for a "build system" is NOT working right now.

I need an actual makefile that does not compile things that don't need to be.

## More on strtod

Technically, it is impossible for the value put in to be perfectly accurate. Some digits cannot actually be represented accurately. I should read the actual standard instead of cppreference for clarifications.

## Sharing modules with kernel

The kernel will have one directory level. I am no longer using the DOOM source code organization because it looks bad with lower cases. I no longer use lower cases, because some filesystems are case-sensitive and it requires writing the includes in upper case.

I am also thinking of dropping subsystem categorization or at least changing it.

It is not actually necessary. The kernel API should be possible to list on one single page. It should be simple and sufficient.

The divisions of subsystems is source-level and really not the concern of the client anyway. Drivers should not care that there is such a thing called "memory manager" but only that it can call something like AllocPages and get RAM to use.

BTW the current style is to use Allman brackets for everything but one-line blocks and struct/enum entries.

The naming is something like this:
- FunctionCase
- Typedef_case
- variable_case
- MACRO_CASE
- ENUM_CASE

I could change ENUM_CASE to perhaps Enum_Case so that it is different and it also looks very readable, with separation between the words but also capitalization to demarkate the words cleanly. Ada uses this but for all names.

I still have a lot of enums which define symbolic constants in the place of a macro. Really I think that is an implementation detail that the style should not expose.

## Makefile

I no longer build the interrupt reflector code into the kernel. It is now loaded by the bootloader because it's a flat binary at a fixed location.

This means each module compiles to one object file and easily links into one binary.

The linker script uses deprecated functionality to remove unnecessary sections, although it is very risky. GCC can generate sections that should not be removed because they could still be used. But in the case of failure, I would expect the linker to detect a reference to a discarded section, right?

BTW, it is worth it to have a read only section for 486+ builds for integrity reasons. Things like string literals can go there. It can catch really bad forms of memory corruption.

### Warnings as errors

Code that is very likely to be wrong should halt compilation so that it can be fixed. Using extra warnings produces more false positives.

One example could be discarding the const qualifier. The only good reason to do this is for using something like strtol and getting the output pointer, in the case where the data being searched is an immutable string. Discarding const is fine as long as it is not modified because that would be UB.

The only ones that I do think should be Werror are things that are objectively UB.

# February 8, 2026

Make maintains a hidden database of files, and it re-runs the rule if it fails.

The source code is separated into C/C++ and assembly now. There aren't that many assembler files, so this is acceptable.

## External libraries

I used to include printf as a source file and provide definitions for the things it needed. Now, I am no longer using printf in the kernel because it is too bloated.

There is only the string operations library, because __builtin_memcpy is allowed to call memcpy directly if it does not know enough to inline.

Most of the mem* functions are fully supported, although I might make enhancements to memset for large blocks that are not optimally aligned.

The string library can be built as a static library.

Null-terminated strings may occur in some parts of the kernel, although I would prefer to use Pascal strings wherever possible.

## Codepage 437 support in the C library

Codepage 437 characters above 127 are not listed as printable whatsoever, meaning that some functions may fail in unexpected ways.

In reality, almost all of them are printable. They are also graphical but generally not anything else.

char is unsigned on ARM macOS, but that does not matter, since the value is seen as an unsigned byte.

The only issue is that the C/ascii locale does not work like this. Programs that read files and check characters with ctype may get unusual results if cp437 characters are sent.

I cannot actually extend the locale. The C locale is the most minimal locale and the only one I need to support.

So no codepage 437 support. Of course, the characters can be read and printed but any locale-sensitive operations NEED to work as expected.

## Useful printf extensions

Printing numbers with commas is useful, especially for memory/storage. It cannot be compatible with adding zeroes though.

The alternate modifier can be used this way, or I can introduce a ','

This can be implemented by making a new set of converters, or just a 64-bit one.

# February 9

## strtol and others

There is no real difference between the signed and unsigned versions of these functions. Both use the unary minus operator and recognize it, and they also take hex/octal/arbitrary-base.

The 64-bit version is enough to implement the whole thing. A range error requires setting errno. Errno is not changed if no error occurs. I think it's ERANGE.

The errno codes are defined by the SysV ABI, since every program written in C depends on stable definitions.

BTW strtod is allowed to round based on DECIMAL_DIG when it recieves decimal input.

When multiplying, it is possible to check for overflow, which would indicate a failure to convert correctly. This can be done with inline assembly.

Or I can use __builtin_umulll_overflow.

> # is supposed to not do anything for integer.

> Control shift arrow work on macOS in the terminal.

# February 17, 2026

## Changing indent width

I will be switching to 4 spaces. I think that is the most readable.

# February 22, 2026

I will be very busy this week and will not have much time to work.

The printf implementation needs a more comprehensive testing method. Generally, the way it works is that tests provide the arguments and then compare to the expected output.

## Problem with printf

The output function does not recieve a buffer to copy to, but also, I am not correctly handling the idea of getting enough memory for the conversion.

Something like snprintf cannot work for example, because it is not given a buffer or the size of that buffer.

Obviously memory streams exist but that is just an abstraction for a buffer anyway.

The previous idea I had was to pass an allocator so that it can use the stack...

What? The function works in two phases which can be separated. One part generates format records...

Even that is done on the stack and cannot leak from the scope.

I probably need another function to implement snprintf where it copies to the buffer....

Or I can change the function signature so that the callback recieves the buffer being outputted...

Not really. It uses global variables and is not thread safe internally, which means I can

> zyra-C as the name for the C library?

Yes, rename the library to that.

# February 23, 2026

## COFF loader

COFF is supported by GCC and binutils. That is why DJGPP used it. There are no major differences.

I should define my own header for it, and make a portable COFF library.

# February 28, 2026

> Can I move all the header files into a single include path? Then I can share whatever files I want to.

> krnl is obviously only for the kernel.

> Header files only contain definitions, so there is no problem with this?

> To avoid slowing the compilation time, I should use the include guard macros to include files like `type.h`.

type.h should be included that way. I wonder if `#pragma once` is actually a better method, but I do not want to rely on it.

type.h will basically be used by every translation unit. I really need to try and get auto-include to work.

It seems to work apparently.

Now I need to restructure the project.

## Changes

The folders will be:
```
src/
include/
  krnl/
    type.h
    drivers.h
    ...
```

Something like that. Almost every project is like this anyway.

This also looks a lot better at the top level.

## Copy the IVT?

This costs 1024 bytes (technically the IVT itself can be reclaimed and reused). It prevents having to rely on undefined behavior of using address zero (quite explicitly in fact).

More importantly, programs cannot modify the IVT directly which is a good thing.

The IVT location can be reclaimed to global use only. For example, I can place the ring-0 reflector in there.

Actually, that may not be the best idea, because it will have to be read/write. DO NOT DO THAT.

So most likely I will not be able to do anything with it. This is for system integrity reasons because programs that modify it directly are dangerous to run.

# March 1, 2026

## Exporting kernel symbols

This is the least of my concerns right now, but it needs to be considered.

I probably can have an explicit symbol table. Anything that requires linker tricks is best avoided.

```
struct symbol { const char* s; void* address; };

struct symbol kst = {
  E(ia32SegmentSetBase)
};
```

# March 7, 2026

## Instrumentation for memory safety

I wrote some ideas on a different journal, but I am considering modifying the Bochs emulator to add custom instrumentation.

The purpose of it will be to enforce memory safety at the register/memory transfer level by tracking the references.

The purpose is to immediately panic the moment one of several types of memory corruption occur:
- Use after free
- Double free
- Buffer overrun out of bounds access

The idea is to transparently track the creation of pointers at the procedure exit level for something like malloc (not the entire basis of MM but still) and ensure that any attempt to create an invalid reference within the heap is not followed by a misuse of the pointer.

Freeing with the wrong pointer is another issue to handle.

## The idea

This is like valgrind basically, but entirely emulator based.

## Necessary?

I can use the GCC kernel sanitizer. It instruments every load and store with a function call.

But in terms of speed, this may actually be worse because I have many emulated instructions checking the validity of memory accesses instead of native ones.

Unless I use emulator escapes to perform the validation.

And BTW, even if the code bloat increases, it is worth it because I can give extra RAM to the OS.

It is designed for the Linux kernel though. I think it may even change the meaning of the top byte of a pointer.

I will ask ChatGPT.

It is saying that all I have to do is implement some function calls.

This really bloats the code though, and it is not representative of release builds. I am not able to test optimized builds for memory safety unless I use the emulator-only approach.

Turns out there actually is a hardware-based concept known as pointer provenance. In fact, valgrind works like that.

It is probably better to use KASAN. It is not that hard to do and the work can be deffered to the instrumentation using a trap.

I have still not gotten bochs to build on my Mac.

For now, I will not worry that much about this.

> OS/90 should support booting from a read-only volume for embedded purposes. Consider DOS and the OS installed inside flash memory. This has actually been done with DOS itself. But the OS must be copied into RAM.

# March 8, 2026

## Function name prefixing

This is a practice I adopted from Windows NT and I have changed between different styles.

I will no longer use any sort of prefixing going forward. So M_Alloc will be PageAlloc or something like that.

The only time I use prefixes now is to refer to object types.

## Getting kernel to build

The string.h library needs to link with the kernel. That means the makefile of the C library needs to be properly done. So how can I do this?

I do not intend to use C strings. But it does not matter because the linker can eliminate anything not used.

I may want to consider establishing a freestanding C library subset then. That means anything not requiring compiler support.

That means things like printf will probably not be included, but snprintf can be. sprintf is not safe for the kernel.

Why not work on printf and get it done?

## clangd for developing the library

The existence of a C library will be assumed at the module level. It should use a freestanding compiler as a reference with no OS assumptions.

> GCC includes the __has_builtin preprocessor macro.

## printf float whole component

I do not need that to work for extreme values, or anything that cannot be represented in a 64-bit unsigned value for the component.

Extreme values will be printed in the %e stype, which is technically not compliant.

## Buffer handling

What was the plan for the buffer?

Isn't it supposed to be enough to have a buffer commit callback? For snprintf, I truncate the generated output.

There is no 4095 byte restriction and an adequate amount of memory is always reserved.

The only issue is that I don't know where to actually write it.

That is unless I use a global state variable for this purpose, which is perfectly fine because I already use global variables for simplicity reasons.

The function can allocate its own memory (such as it would for asprintf), truncate, or not do anything as with sprintf.

In the case of printf it is just fprintf and that will simply write to the console through stdout.

## malloc must return NULL on failure

Linux and FreeBSD use uncommitted memory as a fractional reserve, and generate more address space than it can populate with RAM or disk backed pages.

This means that malloc can sometimes return valid pointers that invoke the OOM killer.

OS/90 will use demand paging, and the virtual addressing space should never exceed the amount of memory that can be allocated.

By that I mean pages that are actually accessible, not buffer break pages or headers.

This is really important because I need to return NULL when there really is no more memory.

My previous idea was to use a really massive uncommitted heap.

A hack that can be used is perhaps a system call to determine if a page upon access can be committed without OOM being triggered.

I still end up using a very large amount of addressing space. Giving perhaps 4M of addressing space is a 4K cost per process, and allocating virtual memory will NOT be fast by any means.

UM is most effective for stacks, since the need for stack space is hard to predict.

Isn't every stack supposed to have a separate stack? Yes, but that does not mean their address spaces are separate. In fact, many threaded programs may rely on that being the case.

I still thing concurrency is safer if one region is reserved for the stack and it is completely thread-local.

Really though? It makes memory corruption way easier IMO, unless the stacks have different location but only one of them is valid.

For that reason, I could use a page directory entry to control the permissions, and each thread can get one for the userspace stack region (if it is userspace).

This was pointers surviving past the thread's termination will cause a hardware fault.

## Heap safety note

If I really want heap safety and nothing else I can just allocate 4K for each allocation and set the pointer to give just enough space as it needs before the buffer break. That way overflows are always errors. Underflows can be checked with sentinels.

This can be done for debug builds of course.

> Segmenting the stack and the code/data is possible with GCC. It requires some linker hacks. Because the stack addresses are dynamically generated, there is basically no problem, except for the fact that pointer comparisons could behave differently. Mutable data still has to share the same region as the stack, because GCC expects DS to be SS.

# March 11, 2026

## Compiler bug?
```
static char* Itoa(unsigned x, char* b)
{
    assert(b);
    do {
        // WTF? When I put deb and assert back in it suddenly works?
        // Is this a compiler bug?
        *b = x % 10U + 0x30U;
        deb("/%x/\n", x % 10U + 0x30U);
        assert( isdigit(*b) );
        b--;
        x /= 10;
    }
    while (x != 0);

    return b+1;
}
```

This generates a `(` character for some reason when one of deb/assert is missing, but when I have both, it fails.

This is possibly a compiler bug. It should be completely impossible to generate a non-digit.

Or there is maybe something wrong with the assert implementation of djgpp.

Maybe. It isn't the best implementation, but not the worst either. Usually a do while is used to run it once.

The deb statement has no side effects either.

And when I have none of them, it fails!

Then it that case it is probably a compiler bug. The open parenthesis is actually under 0x30 which is the zero character.

Yeah, I am convinced at this point that it's a compiler bug. The assert statement should have no effect whatsoever, and neither should the deb() statement which is just a function call.

BTW DJGPP is technically not SysV compliant, only partially so.

And also, DJGPP defines __SIZE_TYPE__ to be unsigned long int, which is not SysV-like.

That means I may not be able to use DJGPP at all then?

Not quite, but if I build it, it will require a freestanding version customized so that __SIZE_TYPE__ is in fact unsigned int.

Actually, my i686-elf-gcc compiler defines it to long unsigned int as well.

It probably does not matter, because the headers can make it whatever they want.

Okay, but sizeof(...) returns a size_t. The compiler decides this. It is defined in some platform-specific headers.

I do not have control over something like this. But because sizeof(long) == sizeof(int) on i386, does it really matter?

The only issue would be the type technically being a long and therefore the compiler assumes long* and int* cannot alias.

This means code that accesses size_t* and unsigned* at the same time will fail, but that is extremely rare and generally specific to C89 programs that used unsafe type pruning.

All this is a good case for more portable modules in the C library, so I can use native tools to check the memory safety, for example.

I may be right about a compiler bug though. I can no longer trust that build of DJGPP anymore. It also has optimization regressions that I have personally seen (not documented yet).

So I should consider a different method of developing userspace software.

I can consider redesigning printf so that it is portable. This is not that hard actually, and adds a fairly minimal amount of code bloat. Everything is placed conveniently in a union.

The only dofficulty is perhaps with floating point conversions, which will assume IEEE formats. They have to handle 64-bit and 80-bit float.

Other than that, if I use portable techniques, I can make it run natively and use proper tools like valgrind and address sanitizer (latter only works of clang it seems), and also test with different compilers.

It will still be GCC-style.

## Portable printf

- Change numbers involving sizeof to size_t
  - This is usually not a big deal though
- Change argument getters (more on that later)
- global va_list means I don't have to pass it.
  - Be careful with the lifetimes though
- Add routine for converting the long type, or alias the int converter if their size is the same, and do this for the long long type too.

The converters are completely size-generic though, at least in terms of the code itself.

size_t is the result of sizeof(...) and will alias one of the types.

SIZE_MAX has to be at least 65536, so sizeof cannot return an unsigned char or short.

Unless it's to prove a point I would not handle this except to support 16-bit ia16-gcc or something.

BTW it is unsafe to load arguments with a different type than what was passed, even if they are the same type. This just works on i386 because the ABI allows it. The use of the union makes this easy.

Except... because some of the types inevitably alias, I can use the union.

Can I? It is UB to type prune with a union.

Actually, it isn't even in my case. I check before accessing the data. So long as I never access it directly, it does not matter.

The only thing that is challenging is calling the correct conversion function. I need to ensure the compiler optimizes it. Perhaps by checking sizes, because casting between size-aliased types is safe and defined.

```
void DispatchConverter(Format_record* fr)
{
  if (sizeof(long long) == sizeof(long))
}
```

Wait, that would technically count as a type prune. It probably is defined in most cases.

It actually is not defined at all. The compiler is allowed to optimize it, so I really need to use memcpy in that case.

I do not want to use long long being at least as large as long because long is 32-bit on i386 and therefore the conversion is slower.

So the conversion needs to be updated to use memcpy. The rest stays the same.

void DispatchConverter(Format_record* fr)
{
  if (sizeof(long long) == sizeof(long) && fr->size == L_L || fr->size == L_LL)
  {
    ...
  }
}

This can work, but with one caveat. The enumeration for the sizes must be global.

Does it have to be?

If the value field is zeroed, then I can rely on extension to a larger type, for both signed and unsigned.

What? The current implementation relies on unsafe type pruning. This could have easily been the cause of errors. So yes, the enumeration must actually be global. It has to be in the format record, or I will be making unsafe assumptions.

Well, I can make endianness assumptions which is fine, and I can also assume long long is no more than 64-bit.

Then I can use memcmp instead to do the type prune safely and check if the number is large enough to be 64-bit, because the whole thing is zeroes.

So long as I use memset/memcmp/memcmp, I can always safely access the storage bytes of any type.

So there will still be exactly two converters, the 64-bit one and the 32-bit one, both using stdint.h types.

```
bool BigEnoughToBe64Bit(Format_record* fr)
{
  const unsigned zero = 0U;
  if (~memcmp(((void*)&fr->val) + 4, &zero, 4))
  {
    return 0;
  }
  else
  {
    return 1;
  }
}
```

On a 64-bit architecture there is no real reason to use a different procedure, but this is at least portable.

So no type tag is required at all then. They are backward generating so there is really no reason to optimize for less than machine word length types. I can actually handle this in 64-bit builds with one additional constant evaluated condition.

In the end, the generated code should be basically the same.

The only issue is maybe size_t which can be any of three types but it is either 32-bit or 64-bit and I can type-prune with memcpy anyway.

This will be theoretically portable to:
- aarch64
- IA-32/amd64
- RISC-V

IDK about RISC-V though, it depends on the ABI.

Actually, it seems to follow very similar conventions. I don't know if it has LLP64 support, but such a system does not currently even exist right now, since only Microsoft uses LLP64 and they aren't porting NT to that any time soon.

PPC-LE could in theory also work but I don't think anybody ever uses that.

## Use of size_t

For consistency, I should actually avoid using this. printf will basically never need a type longer than 32-bit unless it is to hold the data of a pointer.

## Getting the argument

I have not been trying the "get the value early" thing and for good reason. It has no real justification and makes the code harder to understand and maintain.

The only change is to handle l and ll correctly.

## Why the casting?

While this does correctly model the proper behavior for narrow types, I can still use raw memory access and narrow types in the format record. This is not technically wrong...

For unsigned perhaps I can make it look neater, because there is no sign extension.

For signed types, there is no `unsigned` keywords so it is fine, and sign extension is not modeled by the format record's value union.

So I can add unsigned types.

# March 12, 2026

## COFF or elf?

COFF is fully supported by my current toolchain. It is also the simplest format.

I may actually work on it now. The idea will be to follow the DJGPP docs and write two functions, one to load a library and another to load an executable.

I may want to have an additional feature. Perhaps symbols that are part of a special namespace can be treates as C library functions and have a prefix removed.

So that means in my C library code, I can write:
```
_z90printf
_z90strlen
_z90malloc
```

I need to make sure this does not collide with C++ name mangles though. The SysV ABI does not define name mangles, it seems to be a specifically compiler-related thing.

Also, remember that some object formats actually require underscore prefixing. I am not sure if DJGPP does this or if its a COFF thing.

My current toolchain generates ELF files though. Maybe I should use build it to use COFF instead?

The i386-elf-ld does not seem to support COFF at all though, despite the output of objdump.

I should build a cross compiler then.

ChatGPT says I should use i686-pc-coff.

The rationale for building a new toolchain:
- What I have cannot generate COFF files, even with binutils
- djgpp is not a cross compiler

Actually it is pc-msdosdjgpp.

Anyway, the compiler does not seem to build because of "Error 2" so I guess I have to use a newer version.

Is this necessary though? The object format does not matter if the linker can output merged object files.

Can it though?

## Executable format

Most of the time a DLL is just an object file build from other object files. In that case, COFF or ELF are usable.

However, there are other ways to do it.

My previous idea was to use the linker script to generate a totally different format. I used this approach for something called "ELF simplified subset" which was based on the data structures used by ELF.

The idea was to insert things like .text, .data, and the information about them into the file while outputting a flat binary.

This probably requires putting the header at the end, or at least most of the relevant data.

The other issue is perhaps alignment of the sections in the file, but at this point we can just assume page alignment when loaded in memory.

The only issue is that alignments in the code can be effected by putting them in different input sections. I think LD handles this automatically and ensures they get appropriate alignment.

This is still completely viable and I had plans to do this for DLLs too, with the only difference being that it has an export table.

To include a library it has to be explicitly mentioned in some input section by name, which requires an extension to the source code or maybe a compiler command.

There will be a string table and a relocation table, and the relocations for external symbols will have a reference to the correct name.

And if it is a concern, DJGPP actually does have partial ELF support, and can in theory be built to cross compile to any target as well.

So I should rely entirely on ELF now.

Drivers will be DLLs and the entire executable loading module will be in the kernel.

## Bringing back ESS

I can ask ChatGPT if there are any caveats, but it should be perfect.

As for the relocations, any addresses they reference will always be section relative and each section gets one.

I could in theory also handle TLS, but I see little use for it inside the kernel.

The sections will also need to use overlapping addresses so that they are relocated correctly, which GCC supports.

This is a hack that I managed to do so that GCC can support segmentation like 2 years ago, although it is only practical for separating CS/DS. Otherwise, it isn't really that useful and makes pointers not directly comparable.

If I use --emit-relocs it is possible to do this rather easily. I do not need to worry about the locations of the sections either, and they can be written flat.

I should make sure to discard unnecessary sections, but GCC tends to insert quite a few different types of sections, so I have to be careful.

Then there is the --gc-sections option to remove sections that are not referenced. This is actually okay because the initialization code is in a C file that in turn references everything else.

So anyway, my existing toolchain is fine. It will obviously not be enough to support C++ to any meaningful degree, at least it will require extra work, but OS/90 is a C project, not a C++ one.

## User mode memory model

I need null pointers to be invalid accesses, and whatever other features are possible to prevent at least cross-program memory corruption.

First of all, a segmented model is perfectly possible and advisable. The segments can basically be at the 4M mark (like with DJGPP) and use the flat model. Every address can be made relative to this segement, which includes all memory accessible by the program. The first page can be unmapped so that it is a hardware fault.

The problem with segmentation is that GCC does not support far pointers at all, except through the FS and GS segments. It is likely I will need to use one of them for TLS.

The only reason why the executable header was at the end and not the start

# March 15, 2026

## Relocations in ESS

The relocations applied by LD frm the original file will be done so correctly except for the base of the entire image.

That can be done with the saved relocations, but the fixup is only for the section's absolute VMA, since the rest was already done by the linker.

The only other thing is that the image in memory after loading must be the same as in the file except for the fixups. So the header needs to be at the very end of the file.

## strtoull

I have written a MUCH better implementation of strtoull which fixes the shortcomings of easlier iterations, with the help of recent experience with writing a parser for the shell.

# March 16, 2026

> Read the ABI pdf using the Waterfox pdf viewer, that makes it easier to copy things, and searching seems to work better too.

## strtoull changes

I fixed a number of issues with this function. It handles signed overflow correctly (when given the right parameter) and the autodetection logic is fixed so that it does not expect a valid digit immediately after, leading to a guess of base 10.

## Development of the library

### Function names

Can I rename symbols from the linker?

No, I don't have to. DLLs will require symbols to be exported manually by their names using export tables in a specially named section.

This means I can name the functions something like _z90printf or _z90malloc and the only thing that matters is what the dynamic linker looks up.

This is convenient for testing and development, and also for deployment.

I only need a special header file for this.

### Importing symbols

Symbols can reside in a global namespace but it is probably best that multiple same name symbols can be from versions of the same library.

Although at that point why not simply use static linkage?

Also, how will the linker be able to generate the DLL or executable if it has undefined symbols?

It allows this actually, and inserts zeroes too, but I have to be very careful because the undefined symbol can be the result of an implicitly declared function.

That should always be an error though, and in fact, implicit declaration of a function is actually illegal in C99.

> You know what a relocation is, right? The addend is entirely relative. It really does not matter much what the linker does.

> Okay, but I don't want to have the linker apply local relocations and assume the .data is somehow after the .text even though they can be anywhere. It means the data of the section will have pointers that if they reference .text, it will be relative to zero and correct, while is becomes 0x1000 if we had 4K sections for both and suppose there is a pointer in text (can happen because it will merge with .rodata) to the first thing in it. It will be 0x1000 inside the actual binary. This requires subtracting 0x1000 then.

> All this is inefficient. ChatGPT did not say it is wrong to use overlays, only that it can work if sections are not unexpectedly reordered. It is still more efficient because I do not need to subtract the addend.
> x86 SIB/ModRM instructions do not support subtraction, but I can technically use negation. So it probably isn't that bad but it is much better to use a simple instruction in the fixup loop.

## Use i386 ELF?

ELF is not that hard to implement and is a generally well structured format.

> x86 does not actually use rela, since it doesn't construct addresses like RISC does.

> Why not make UI programs DOS programs that get text displays as well? That can be used to debug it. UNIX already does this.

## Dynamic linking

I willuse a different style of dynamic linking. All symbols will share a namespace for the whole system.

What? That is a bad idea because debug builds of the DLL cannot exist then. I cannot check if DLLs are working correctly.

Although the logic should be the same for both, so it probably does not matter.

The only other issue is that the chance of collisions is very high, and versioning of DLLs is impossible.

However, I think if versioning is a desired feature, static linking should be used instead.

ELF has a very complicated way of doing imports/exports, which I do not need. I doubt there will be late binding either (although that isn't hard either). I can store the names and their addresses, which are fixed up with relocations.

## Symbol visibility

I may need to use a visibility attribute to properly export the functions and remove symbols that are not exports. GCC has an option that makes invisible the default. This is about removing things from the string table too.

Won't DLLs basically have all their symbols stripped anyway? They will act like executables, but without a valid entry point, and with the exception that they have an export table.

> Why not put all the exports in one file?
> That makes it easy to count how many functions are implemented.

> The only issue is that builtins and the standard definitions will not work with static linking, because the names are different.

> Why not just use a header file

## Why not this?

Using alias attribute:
```
size_t SYM(malloc)(size_t n);
```

The name in source code can be z90_* and it will link just fine. It only requires an attribute which won't exist in standard headers.

The only issue is not being able to use the functions in an optimized manner.

Really? The modules for memcpy or memset are compiled separately and they will have the correct names. The only issue is if they are not in separate files but that almost never happens.

However, I am also never going to compare the behavior of any function to an existing implementation!

printf and strto* will use exclusively "expected results" to perform tests. Comparing against an existing implementation is not a good idea for many reasons.

So in printf I will never actually include printf...

Well not quite. Errors are reported using printf, but I can always change this.

What? Even that is not a problem, because the basic function used to implement printf has nothing to do with any of that. And the regular printf will be implemented in terms of fwrite/__bprintf.

The issue is that if I include stdlib for any purpose, I cannot override any functions defined there.

Is this a problem either? __bprintf can be tested with stdio because it does not override any existing functions, even on a hosted implementation.

The compiler may complain but only if nothing is included.

IDK I have a bad feeling about this.

musl just declares the functions by their name directly in the file.

I think the standard library is something that should have each component be a tested and working component before being integrated with the source tree. So this is not bad or anything.

Then there are helper functions like __bprintf which help implement the public ones.

## Changes to printf

The floating point components need a few changes.
- Length of whole component is redundant because small enough floats will not need it.
- I may want to use another file for part of it.

Also, using # for the comma separation is not a good idea, because technically it should be ignored.

Actually no, the behavior is undefined. That is what the standard says, so I am fine. No need for a comma flag.

# March 17, 2026

## Issue with printf flags

I assumed that alternate is not compatible with space and defined it in terms of it, which is wrong for floating point conversions. So now I have something like this.

```
// Bit fields for different format options.
enum {
    F_MINUS = 1U,
    F_PLUS = 2U,
    F_SPACE = 4U,
    F_ZPAD = 8U,
    F_ALT = 32,
    F_CAPITAL = 64U,
};
```

Capital is also a flag, but it actually does not matter to the formatter, since most conversions don't use it, and the ones that do will pass a different table.

The bits can be anywhere, but the most optimal layout is based on incompatibilities to reduce the number of bits used in the table and maximize use of the prefix table's entries.

An invalid combination would be:
- F_PLUS and F_SPACE
- F_MINUS and F_ZPAD
  - Something like "%-010i" would not work.


These flags can occur but I am not sure what the standard says.

Anyway, the most efficient of these would be F_MINUS and F_SPACE (does it even matter?).

## Freestanding libc and other issues

Why write two formatted print functions? Perhaps I can make printf actually freestanding.

__bprintf of course, and it would output through the E9 port.

It will be quite some time before printf is fully operational, especially with recent changes. But the moment it has integer capability, I will probably use it.

I really do not want to compile anything with float support in the kernel, and I would like floating point to be as separated from everything else as possible. The kernel should not be bloated by anything floating point-related, and it currently is complied with it turned off anyway.

## Testing printf

I should not compare the results against the macOS/BSD implementation that I already have, and do so visually.

Instead, there is test-driven development, where automated unit tests are the measure of success. I already have several test cases prepared.

I may want to separate the tests so that they are not compiled with the rest of the code.

The tests should be very comprehensive though, and handle many different lengths of inputs, combinations, etc.

## String and memory operations

These are a hard dependency of the kernel. I obviously do not need all linked into the kernel, and I will probably have drivers statically link the freestanding C functions.

## strcpy

This is quite simple. It copies the source string into a buffer with no bound check.

# March 18, 2026

## How to implement strstr

There are many algorithms for finding substrings.

I think the common C library solution is to use two pointers.

Consider a mostly naive solution and searching "abababab" for "abc". It would be really slow because we would consider each occurrance of 'a' to be a candidate, and same goes for 'b' anyway. There would be many false candidates.

However, if I use my knowledge of the last character it makes things easier.

And also, I can truncate the string view's size based on the string being searched. If I have "1234567" and search for three numbers, there is no reason to bother reaching 6 and 7 here.

No it is not really truncation, but more like the index for any comparison should never go beyond a certain point.

That way, we can check the end of the substring and the chance of this being more efficient is quite high.

```
"John Doe, Jane Doe, Joey Qytyku"
```

There are three that start with J and two that start with "Jo". If I search for my name, the 'u' instantly qualifies that over everything else.

This does not always work in practice, but is an improvement, because sharing a prefix is not unlikely.

I can also compare gradually using this exact method too.

This can be done in C and requires no variable stack allocation either, or multiple passes.

> Since the reflection routine is linked with the bootloader, it has to also be public domain.

## Rewrite the first pass parser?

Currently, it parses through...

Wait. It uses a '^' character to delimit, which is SUPER WRONG. I should make a test case to prove this is not a problem, but that is a critical error that will cause a crash any time that character is seen.

Is there a better way to do it though, aside from this issue?

I need to find the formats and decode them to estimate the correct size, and I also do not want to use format records for intermediary text, since it will require inefficient memcpy calls.

I will keep it the same bit fix the obvious problem.

## ptrdiff_t, size_t, and intmax_t

These will simply use safe type pruning. intmax_t is basically always 64-bit on early every architecture and ABI. I don't think there is one around that does not follow this.

However, intmax_t can be a long or long long on the target architectures.

## Handling precision and value of zero

If precision and the value are zero, no characters are printed. This is true for integer conversions.

To avoid unnecessary bloat, I can add this to the exit area of the decode function and give it a NOP handler. A zero is always a zero, regardless of sign.

# March 19, 2026

This applies to all integer conversions. Floating point uses it for the actual precision.

## Implementing

This is only true for non-octals. Octal explicitly requires one more zero character if the # modifier is used.

## Flag incompatibility

Just because flags are incompatible, does not mean their combination is safe to use as a lookup index.

For example, - and 0 require - to override the zero, regardless of order.

This means both must account for the other being set, so they have to use individual flags.

The disadvantage is that in the worst case the lookup table will take around 32 entries, but actually it is more like 256 bytes for the other layer of indirection.

I should re-evaluate the method of prefix matching.

Why not handle conversion of 32/64-bit numbers in the converter itself and just take a long long? The condition is required anyway, might as well.

> The issue is the absolute value for signed integers. And it is ultimately not as efficient. I would avoid this.

## Prefix matching alternatives

There is no reason to store a 32-bit value for something that could be represented in an unsigned byte as an offset.

I can have a global prefix table and the entries use direct offsets from it. This is way more space efficient and does not lose any runtime speed either. There is also improved cache locality for multiple formats.

The variables therefore require a different method of definition.

I can use a structure, and the offsets can be into this structure

This does not really work, because I cannot place the arrays inside it.

I will use a simple array then. An enumeration may be needed to keep track of them.

BTW a not about enumerations. There is no reason ever to do math with them. That gives compiler warnings because enum only needs to be the correct type that holds all members. It is usually `int` and is not always compatible.

I should NOT use it for bit flags. Even static const is better, or even a force inline function.

// Complementing is done by setting the MSBs to 1, right? This can make extension quite easy...
// No it can't, because that is just bytes, unless the whole thing is filled in

## The lookup table

Shouldn't the negativity be the first entry to the 2D array?

It makes sense even more now for inherently unsigned conversions.

BTW there are only two flags considered at all here, plus and space. The rest don't affect the prefix.

They are anded out. It appears that I was cooking more than expected back when I wrote that, because there is one bit left to determine the signedness.

This is clever, but actually less space efficent at the per-conversion basis, because they have to provide negative variants of the prefixes which are never used.

So I should really go with a proper 2D array.

Additionally, there are three options when including no flags. This leaves only one impossible combination that never actually occurs because it is negated when decoding.

So what I have is a lookup table of type `uint8_t [2][4]`.

8 bytes to handle 6 different scenarios isn't bad.

## Moving on to a new project?

I am starting to think that the pointer provenance idea is something that really should be included.

Making it possible to (effectively) PROVE that code is correct adds great value to it. This also may save huge amounts of time in the future that would otherwise be spent looking for memory corruption errors.

I could implement KASAN with the help of a few hooks and a VM trap though, but it does not help with concurrency and bloats the code significantly.

Although I am not so sure that KASAN is slower than instrumenting every instruction, rather than just those that access memory.

pprov would require a test suite, most likely. Although the best test suite would be actual code. Currently I do not have much that would demonstrate its capabilities, so I would have to leave many of the issues detected by it as purely advisory.

## Concepts of pprov

The hardest part is figuring out how to instrument the instructions. Then I need to design the memory coloring, ownership semantics, and other things.

Bochs translates every instruction into a 32-byte format called bxInstruction_c.

```
  enum {
    BX_INSTR_METADATA_DST   = 0,
    BX_INSTR_METADATA_SRC1  = 1,
    BX_INSTR_METADATA_SRC2  = 2,
    BX_INSTR_METADATA_SRC3  = 3,
    BX_INSTR_METADATA_CET_SEGOVERRIDE = 3, // share src3
    BX_INSTR_METADATA_SEG   = 4,
    BX_INSTR_METADATA_BASE  = 5,
    BX_INSTR_METADATA_INDEX = 6,
    BX_INSTR_METADATA_SCALE = 7
  };

  // using 5-bit field for registers (16 regs in 64-bit, RIP, NIL)
  Bit8u metaData[8];
```

This is essentially exactly what I need, with some caveats. Some instructions have implicit operands (although they probably would lose pprov). Registers can also be BX_NIL.

Except for the infestation of macros, the Bochs source should not be too hard to work with and provides what I need to do it.

So basically, some instructions are moves, such as LEA and MOV. Instructions like IMUL are triadic, although pointer multiplication seems unlikely. It could always occur though, especially as part of an address generation, so I can either consider it a modification or a copy.

There are also in-place on operand instructions that are quite commonly used on pointers, such as inc and dec.

The point is to track where the pointer is and check if it has become invalid, and report an incident if it is accessed anyway (with adequate information, such as line where it was allocated if applicable, read or write, size of R/W, etc.).

## Stack checking

Memory can be tagged as a return pointer so that stack corruption can be detected when the procedure overwrites it rather than when it finally returns, or continues to cause incorrect behavior.

There is also the stack frame, which some procedures use, but I cannot really do object size checks or anything like that. SSP should be used for that purpose instead. There is also UBSAN which adds some array bound checks.

return pointers should only be generated by a CALL and discolored when a RET occurs. In kernel code, this is safe enough.

## Aliasing of memory, and basis of memory coloring

Aside from the video framebuffer for each process, I see little use for the aliasing of address ranges. The C language does not even support the idea of different memory addresses pointing to the same thing, as far as I know.

Some modern operating systems map DLLs to random locations so that ROP and other attacks are harder to do, but I will have little use for that.

So will VMAs ever alias the same PMA?

That only has utility in a multiple address space OS, which OS/90 is not. Even then it can technically be avoided.

Also, about accessing the framebuffer. It is not mapped at all for processes that are not currently running. It can be mapped at will though, so that the program responsible for the DOS window can write it to the actual screen.

## Structure of MM

The first 4M of address space will get special treatment are is swapped by one single write to the page directory.

I should specify the addressing ranges of OS/90.

- 0x00000000 - 0x003FFFFF: The swappable real mode region.
- 0x00400000 - 0xBFFFFFFF: Available to user
- 0xC0000000 - 0xFFFFE000: Kernel range
- 0xFFFFF000 - 0xFFFFFFFF: The null page

The issue is I don't actually need that much space for the kernel, but there is also the PCI memory hole which usually exist at that physical address, so there is a good chance I cannot access more than 2.5 GB of memory.

This obviously depends on the computer and must be detected correctly. On modern systems, this memory hole is extremely large mainly because of the GPU taking up at least 256M of the physical addressing range, if not more. I don't believe they expose their entire VRAM in the PMEM but there are usually windows which are used for page flipping and vertex buffers or whatever.

I plan to support at least 2G of extended memory. That is in theory enough to run a web browser.

## Handling the print nothing case

For iux it will print nothing for value and precision zero.

This can be handled when getting the value.
```
if precision is zero and value is zero and not octal
  set to nop
```

## printf

Why don't I return both the length and the content of what is generated in a conversion (string is an exception) and then call the formatter function exactly ONCE? That is what I did at one point, although I actually did that within the formatter itself.

The formatter can actually call the generator. Which is possible since it takes a pointer to a buffer anyway, just with a different meaning. It can also be passed the buffer.

At this point though, generators are very close to the basic conversion functions. They just take values and process it.

Things like the length and beginning of data can be returned in a structure too.

Prefix matching is flag dependent but I need to provide it somehow.

Also, I would like to merge execute_frecs_and_output into __bprintf. It will make the function longer, but that's okay.

> An optimization I can go is copy every character leading up to the first format.

> Maybe if I simplify formatting in this manner, I could even use a switch statement for dispatching them instead of a function pointer.

> Although now that I think about it, is it truly worth it to avoid occasional bound checks? I can always use allocation as a fallback. For the kernel, there is snprintf.

> It makes the code look really horrible.

> The result of every conversion is negativity, pointer to generated characters, and the number of them.
> The input is the flags, the value, and the output target.

Why even allocate the buffer inside the format handlers? It bloats the code and does not have to be there at all.

I forgot one thing, there is also the prefix table.

Some conversions are more complicated, but that is basically it. Flags can also affect capitalization and some other things which affect the generated string.

So what I am saying is that the existing basic functions can actually be the thing dispatched to, and the outer edges of the function can be left up to the executor.

BTW consider forward declaration to make the code more readable.

## printf refactor

Consider this:
```
static size_t handle_i(const Format_record* fr, char* ob)
{
    // This is NOT supposed to use brackets. That is totally wrong
    // and makes it a 2D array (which it technically isn't).
    static const uint8_t ptab[][4] = {
        // NONE    +           ' '
        {PFX_NONE, PFX_PLUS,  PFX_SPACE},
        {PFX_NONE, PFX_MINUS, PFX_MINUS}
    };

    char    b[19];
    char*   data_ptr;
    size_t  chars_gen;
    bool    N = false;

    assert(ob);
    assert(fr);

    // We can find out if the number should be converted with 64-bit or 32-bit
    // conversion. On 64-bit builds it does not matter.
    if (sizeof(long) == 4 && fr->length_mod <= L)
    {
        int value;

        memcpy(&value, &fr->val.i, 4);
        N        = value < 0;
        data_ptr = Itoa(abs32(value), b + 18);

        deb("Got value [%i]\n", value);
    }
    else
    {
        long long value;

        memcpy(&value, &fr->val.ull, 8);
        deb("Got value [%lli]\n", value);
        N        = value < 0;
        data_ptr = Itoa64(abs64(value), b + 18);
    }

    chars_gen = (b + sizeof(b)) - data_ptr;

    return format_string(
        ob,
        fr->flags,
        fr->padding,
        fr->precision,
        data_ptr,
        chars_gen,
        N,
        ptab
    );
}
```

That is a lot of boilerplate. Instead:

```
Generated handle_i(Format_record* fr, char* buff_head, size_t buff_size)
{
    static const uint8_t ptab[][4] = {
        // NONE    +           ' '
        {PFX_NONE, PFX_PLUS,  PFX_SPACE},
        {PFX_NONE, PFX_MINUS, PFX_MINUS}
    };

    char*   data_ptr;
    size_t  nchars_gen;
    bool    N = false;

    if (sizeof(long) == 4 && fr->length_mod <= L)
    {
        int value;

        memcpy(&value, &fr->val.i, 4);
        N        = value < 0;
        data_ptr = Itoa(abs32(value), buff_head + buff_size - 1);
    }
    else
    {
        long long value;

        memcpy(&value, &fr->val.ull, 8);
        N        = value < 0;
        data_ptr = Itoa64(abs64(value), b + 18);
    }

    chars_gen = (b + sizeof(b)) - data_ptr;

    return (Generated){ data_ptr, nchars_gen, N };
}
```

IDK. But the top and bottom parts need to be moved elsewhere. The original impetus was the %s modifier which does not have a definite max length, but it also does no transformation on the data either. It just straight up calls the formatter.

But the real difference is that it does not need any intermediate buffer. I would special case it then.

The buffer head and size does not really make sense. We assume the intermediate buffer is large enough. The only change to the return value should be also returning a pointer to the start of it, and also the length.

Making the buffer large enough is done by simply making is large enough for the longest possible item we may want to print that isn't a string.

That means 32 bytes should cover all cases. It can print %a as well.

There could be a return value for the prefix table and negativity though, that is what I talked about earlier. Since function pointers stored in a struct are not very optimizeable (except maybe regparms), I should keep in mind the size of this structure.

Negative flag and the prefix table base address, although I could make the prefix table base address calculated from another table (best not to).

# March 21, 2026

The OS will need a custom toolchain. This is a prerequisite for many important features, such as defining a macro like __os90__ and linking the libraries by default. It can also provide a freestanding environment for the kernel too.

The problem is that the C library is not operational and thinks like dynamic libraries do not work in a standard way.

Is this truly needed though? I can alway provide library and include paths directly. The only issue is making sure the compiler always uses the same include path. Things like "stdint.h" and stddef.h are freestanding and usually provided by the C library rather than the compiler.

```
--sysroot=dir
--no-sysroot-suffix
```

Anyway, I will go back to working on printf. I have spent an embarassing amount of time on printf. Probably months doing different iterations. I actually worked on it since last summer.

## printf alternate modifier

How do I handle this?

It affects the prefix in some cases. However, there are also conversions were it doesn't, so I think only the conversion affected by it should be concerned with it.

Why do I return the negativity if that only impacts the prefix and is known by the handler? It is technically variable. In fact, the formatter does not even use the negative boolean at all, except to get the correct prefix array!

So I should remove the negative sign and NOT return it. This is better.

The need for the

# March 22, 2026

## Why strlen?

I do not need this, because the length can be obtained directly and it only needs like 2 bits to encode.

But it also takes the place of a null terminator which is fine also.

The only issue is alignment except that does not really matter for that size.

## Handling of precision

There are rules about what the default precision is for certain formats. The default for g and f is 6. This has to be written into the format record under the condition that nothing else was written to it (no other precision specified), but there is also the fact that the precision could actually be specfied as zero.

I will handle this later. But I do need a new flag for "was precision specified" so that this can work.

## How to implement %s

This one only needs minus and support for padding. I can directly write to the buffer, but the current design does not really permit that.

But it can. The output buffer is just a generic target for the data of the conversion. So %s can 100% write to it, and it should use a custom implementation.

## Integer buffer extend

I do not really like the current buffer extend. It is too slow and complicated. Instead, I should just add the padding, precision, and number 19 or so.

But there is also the modifiers and they can have unique buffer extends too. ll, h, hh, and l only apply to integers (and wchar isn't implemented at all).

Actually, %ls or %lc would have no affect on the buffer size since they convert to the narrow form.

## Meaning of length in Format Record

What is the purpose of this field now? It is supposed to be used for float and string conversions, but I no longer need this for anything except string length.

Consider that string has a precision field. This can be used instead to encode the length.

If precision is not already specified, then it can be the length of the string and work exactly as expected.

Although a precision larger than the string is not allowed to overflow. I still have to take the length of the string, and encode the safe length.

A precision of zero prints nothing and can actually be specified for a string, so precision of zero does NOT mean "no precision specified" because it can be specified.

The fact of precision being specified or not is irrelevant to anything but the decoder, since it will sanitize the inputs for the rest of the implementation. Precision is considered 1 by default for integers, for example.

This makes me reconsider the integer converters now. They currently always generate a zero, which is good on paper but actually is redundant since the formatter handles precision all the time.

> After decoding, everything gets a valid precision.

So they should use while loops instead of do/while. The default precision for integers is generally 1 which deals with inserting the zero in this case, and when it is zero, it conventiently does the "print nothing" behavior automatically.

## Buffer extension

The l modifier is valid for float but does nothing, and buffer extension has a completely different meaning.

This is a mere space optimization. In the kernel, stack space is much more limited.

## Octal zero/zero/zero rule

I will call it that now. That means print a zero when value and precision are zero.

It is quite simple. I just check this condition and return a record for one zero character printed by the handler. That is basically all there is to it.

There is one problem though. I cannot change the format record to have the right precision.

I can also use a prefix table which this time will work as expected.

## Incorrect flags in unsigned conversions

There is only one valid prefix that makes sense given the value of the alternate flag.

I should go further with sanitizing outputs so that the flags make sense and we can have shorter arrays.

## Use a 32-bit integer for prefixes?

The indices used for the lookup can technically be shift counts.

Consider:
```
const char* pfx = ptab[(flags & (F_PLUS | F_SPACE))] + 1;
```

I can instead create the shift count, which can be 0, 8, or 16.

Is that worth it though? There is a cost to constructing the table too, although for a purely register-based set of operations it is probably worth it.

`flags & (F_PLUS | F_SPACE)` can be 0, 1, or 2, but obviously not three. That means I should shift by 3. This works for all indices.

Then I can have a macro to build the value.

This requires essentially no memory access. I would prefer it all be done in registers but I am not sure if it will work out.

Also, I no longer need to disable inlining. The compiler probably wouldn't have done it anyway.

## sysroot

The sysroot is basically the literal system root. In OS/90, it is either:
```
C:\OS90\
```

Or in UNIX, it does not matter that much because GCC uses relative paths anyway (my DJGPP is installed in ~/Desktop/Software for example).

But there does have to be a sysroot, and it has an optional prefix, which is usually /usr on UNIX.

This only matters if I intend for GCC to be hosted by OS/90, which is not impossible but I would have to implement most of POSIX to do that, which I won't.

> Those source trees are extremely large though. I don't think I can do that for free on GitHub. Bochs might work though.

# March 23, 2026

## memset

I can add auto-align to memset much more easily than memcpy. The printf implementation makes frequent use of memset, but in ways that do not justify calling memcpy.

I am not sure what heuristics the compiler uses, but I would prefer it not to generate any calls.

Anyway, I will keep the non-autoaligned version.

## Symbol names

How will the library be built?

GCC considers things like memcpy and other inlineable functions to be builtins, and already defines them. It says so even when the header is not included and the definition is overriden.

GCC does not complain if I overwrite the definition, even after including the header. The header is irrelevant since I control it anyway.

So I should be fine to compile the library in hosted mode. This will provide inlining.

## Important note about headers

Headers are described in great detail in the standard. Each definition is there. Some definitions exist on multiple headers, so it is important to conditionally define them or centralize their definitions.

# March 24, 2026

## printf changes

Function pointers are not needed, and I can just use one execute function to handle all of them. This means I can find everything in one place, and there is no need to return things/take arguments.

It means less code, and it also improves speed marginally by not having an indirect call. Additionally, the compiler optimizes it better by not having to pass arguments. Usually, function pointers cannot be optimized that much because they have to use the same calling convention.

I also think chars_gen should be returned either by pointer or structure by the generators.

## An idea

I can elide the bound checks and also do no more than one pass on the string.

It starts by stack allocating about 128 bytes or so for the data.

Then I use a dynamic array (but specialized for this purpose) and resize by the "buffer extension" when encountering a format specifier, and then executing it because we now have enough space.

This allows almost all of the printf implementation to be done in two functions!

The only problem is that it depends on malloc and would have to fail on overflow on freestanding environments, which technically makes it non-compliant in that case. This probably isn't that important. This would also apply to snprintf because we cannot insert any character-based bound checks.

But yeah, I would have one source file.

The issue is also that it would use more code, because it has to call the formatter, and I have to get the arguments manually unless I use hacks.

I will probably stay away from that.

## Continuing printf

The changes:
- Formats are handled in one switch/case
- One converter for 32-bit and 64-bit decimals, optimized for both
- One shared converter for decimal and octal using manual shift count
- Assertions are kept but less repetitive now
- 64-bit unsigned integers are used to avoid type pruning, even for signed

I will have to change the argument obtaining component though.

# March 25, 2026

## Signed conversions with sign/magnitude?

Currently, I am using absolute value with unsigned casts of signed numbers.

Is this necessary, though? I can check the sign when getting the value and set a flag for it.

Currently, it is doing an expensive cast to a 64-bit value (not that expensive), which is faster if it handles the most common case of a 32-bit value.

> The precision loss for dividing a really large number isn't that bad?

```
#include <stdio.h>
#include <float.h>

int main()
{
    volatile long double f = LDBL_MAX;
    printf("[%Lf]\n", f / 10e4900L);

    return 0;
}
```

This is NOT MPFR doing it. The generated code looks like:
```
        lea     ecx, [esp+4]
        and     esp, -16
        push    DWORD PTR [ecx-4]
        push    ebp
        mov     ebp, esp
        push    ecx
        sub     esp, 32
        mov     DWORD PTR [ebp-24], -1
        mov     DWORD PTR [ebp-20], -1
        mov     DWORD PTR [ebp-16], 32766
        fld     TBYTE PTR [ebp-24]
        fld     TBYTE PTR .LC1
        fdivp   st(1), st
        fstp    TBYTE PTR [esp]
        push    OFFSET FLAT:.LC2
        call    printf
        mov     ecx, DWORD PTR [ebp-4]
        add     esp, 16
        xor     eax, eax
        leave
        lea     esp, [ecx-4]
        ret
```

So it is doing the division.

The output is this: 11897314953572317650056439136256.000000

While it probably loses precision past that many digits, it is enough to implement the exponential form in the extreme case, and does not have a high chance of failure.

The usual case can be done with only integer arithmetic and bit-level hacks, so that the value is split into decimal and fractional components and normalized using (hopefully) optimized division/modulo.

The only issue is knowing how much to divide by. This may require log2 and some other arithmetic to get the length, and I would have to do that with bit hacks as well, since I cannot have dependencies. It also has to be accurate.

printf is currently just under 1000 source lines of code. This is really good. I will take any other opportunities to trim the code further.

## Decimal scientific notation

Because floating point division apparently does not lose that much precision (when dividing by a really large power of 10 at least) I can use this to generate the digits, to a point.

I need to know how many decimal digits the whole number has exactly.

There was a function to do this but it failed in certain edge cases.

> I should complete the switch to waterfox.

## Why signed char?

I can change this with a compiler option, and it is objectively better. I mean for OS/90 specifically, not macOS. In the C library portable modules it should not matter.

I have no ABI compliance to worry about.

Also, this is easier for codepage 437, but I suppose I should use unsigned characters in that case.

char is supposed to represent the native system character type. So it actually makes sense.

## wchar_t width

On UNIX wchar_t is 32-bit and on Windows and some parts of DOS it is 16-bit.

The only parts of DOS that use 16-bit LE characters are long file names and the IFS interface which I won't ever use anyway (only DOS uses it).

This was most likely for Windows support, since it does support using extended characters in the UCS-2 format and displays them. OS/90 will only use CP437 and nothing else.

So I do not need this in the library.

## Eliminate global valiables?

It is within reach now. %n is the only obstacle. I can use a read-only pointer to it so that it can be fully stack based.

## Types

I really do not want to remove type.h, and I probably will not. But I think I should keep consistency between kernel and user, and it may be a better idea to use stdint types in the kernel.

# March 28, 2026

## Memory safety continued

PPX is quite complicated and can be substituted for simpler solutions, such as kasan (which can be made to work with some modifications), stack protection, ubsan, and other options.

The heap allocator is supposed to be handle-based.

## Heap

My idea was to make heap corruption less likely by taking the checksum of allocation entries using CRC-32 and ensuring that while a region was not locked it was also not modified. The actual information is stored off-heap for soundness reasons.

The issue is that it does not work if the heap was deliberately corrupted, or done so by a very strange use of a pointer, if the memory touched by this is also locked. The chance is low, however.

## udivmoddi4

This function is probably insanely slow, but it only needs to be called once for an integer conversion.

Or not at all if the value is small enough. That's why I should work to avoid evaluating the div/mod stuff at all unless it it truly needed.

That last part! Do not bother evaluating it at all unless absolutely needed.

It seems to work now. I should no longer avoid the obvious next step, testing everything.

# March 29, 2026

Most of the printf integer tests are working now, including padding. I have yet to try zero padding, but it works well so far and all known errors are corrected. I am still doing these gradually with a return after some number of test cases.

## Tests update

All integer tests are successful now.

I may add more. For example, padding strings and characters needs to be tested more.

## Size of the binary

Without the test suite, the binary is 6176 bytes when compiled with -O2 and DJGPP.

This is more than before, but keep in mind this implementation is far more complete that previous iterations.

BTW the competing implementation reaches 8K or so, and that includes floating point. I should be able to reach the same size and have everything complete.

## Better size estimation

I can use a bitwise OR when I calculate buffer extensions. This gives the sufficient amount in all cases because if two numbers are OR'ed together, it is at least as large as the biggest one, or larger. This covers the use case for padding.

So I can OR them together instead of adding, which means slighly reduced usage.

It would certainly not increase it though.

I will go try it.

Tests are still passed.

So if I have a padding of 10 it gets OR'ed with 19, which is 27. Two bytes less than normal, so I guess an improvent?

How about padding 30 and precision 7? This is 31 bytes, which is better than the usual 56.

It is correct and way better for stack usage, plus it costs nothing.

To be precise, the worst case is descending power of two, although a number like 19 isn't a power of 2 in the case of integer output.

# March 30, 2026

## Next steps

I have yet to do composite tests. This will be done by combining existing tests.

> The binary size includes the assertions and their strings. It will be smaller in release builds.

> The problem now is sme kind of index out of bounds. '0' should not appear in "%%" at all.

> If the pointer can exceed the string, maybe use a less than operator?

Okay, it is fixed now, and there is no more string duplication, so it should be much faster and use less stack space.

## Floating point

The easiest to start with is the hexadecimal version, since I already have code for it.

### Scientific form

There are two formats, the 80-bit and the 64-bit one. The 80-bit long double in x86 has an explicit one digit. The other has an implicit one.

Converting this form to decimal requires essentially converting the number itself.

I have no plans to represent extreme values correctly, and will instead fall back to exponential like how Turbo C++ does.

The difference in float formats creates a problem though. (does it)

The value may be exponential in 80-bit format but the difference is the explicit integer part. I suppose that can be interpreted as part of the mantissa. It probably only means anything for arithmetic results.

When the value is not extreme, I can theoretically represent it with 64-bit integers, for both whole and fractional.

> log2(10) is a constant. So why not use that for division?

> Can I use a page bit encoding like...
> PB_xxUWP

Maybe, but that requires at least 32 possibilities and it is ultimately based on bitwise OR'ing anyway.

# March 31, 2026

> The CDS is important, but it is limited to 64 characters for the actual path, including the file name. It is also quite non-trivial and allows wildcards to exist in the realpath.

> If DOS cannot handle longer paths, there is nothing to be done then.

> To support different levels of caching and allocation-free real time disk access, perhaps I can have an ID window toggle system? Caching can be done a bit like register renaming. Operations on sector ranges can be iterator-based.

> I guess the CDS will use truncated pseudo-8.3 file names. But anyway, the speed of IO is so slow that calling to real mode because DOS itself knowns better how to set the current directory isn't actually bad.

## The CDS structure

How do I make this work?

DOS only has one CDS structure and also has a temporary one. This is information that must be instanced.

DOS with LFN extensions is likely limited to 64 byte paths that use 8.3 truncation, but I cannot confirm this. That is, for changing directory, because DOS simply does not have enough space in the CDS.

This means files may be innaccessible and other problems.

DOS is allowed to use this structure whenever it wants to. If I want to use longer paths, I have to not use the DOS API at all.

I really should try to confirm this stuff, but from the FreeDOS source code, there is no extended CDS structure at all. MAX_PATH is NOT 64 bytes. I suppose it could be extended or modified but it isn't.

Anyway, the point is that the current directory is a shared state by default.

The CDS needs to be set to the current path or nothing will work. This has to be done by a hook.

This brings me to the question of hook order.

## Hook order

Should V86 hooks be executed in the order of insertion or by the most recent as the first?

The idea is that hooks are not supposed to interfere with one another, but there are also cases where I want a filtration model where parameters are deliberately modified.

I may also want to have post-hooking to avoid having to call INTxH within itself (possible but avoidable). This would involve a structure of function pointers, and a link to the next one.

The INT call can be serviced by calling more INT calls. This creates some reentrancy issues, but nothing major. Reentering the same handler should not be allowed to cause a recursive loop. It is the task of the handler to not do permit this.

Filtration is a legitimate strategy. It can be used to implement the MS extensions, which are planned too. It also lets drivers use these extensions, so long as their presence is documented (I planned a detection interface actually).

Wait, what purpose was post-hook supposed to serve? Hooking means we go in protected mode to handle it. Transering to real mode (either explicitly with V86xH or rather with INTx6) is done from there. So I think a linked list approach should be used.

The replace and tail call to chain approach fails because it isn't the filtration model, it calls the most recent one.

As for the CDS, it does not have to be instanced at all if I use a custom FS driver. But it requires a basic support layer to work, based on hooking.

And? DOS is allowed to use it for creating temporary files.

So I hook that.

And DOS can use file IO any time it wants to, right?

Not really. The chance it would ever use the current directory is if the user explicitly requests it. Opening a path can always result in failure, and only the user can fix it.

I could also rely on the undocumented Win3.1 function call to get the instance information. FreeDOS supports it, and so does MS-DOS. I think DR-DOS was modified to support Windows 95, but I am not sure.

It seems to provide one single range, and it is probably quite large.

I should write some code to test it and see if using the API is feasible.

As for CON and CLOCK$ these will be live patched so that they call the kernel.

I could also modify the FreeDOS kernel source code in some places. That was what Windows relied on.

# April 1, 2026

// MCB allocation is 100% 32-bit in OS/90 and thread safe.
// This is not useful except maybe on startup to get information.
//!FLAG: The OS can still call an MCB function if it wants to.
//!It may do so for buffer handling. So it is important to
//!Change this information.
// That is really bad.

This isn't good at all. My theory is that every function I could possibly hook has an internal implementation that can be called without my knowledge.

That includes anything MCB related, IO, and more. So if I want to do something fast, it is quite possible that I cannot do so when using the DOS API.

However, with some careful changes to the FreeDOS kernel, I could make it possible to multitask efficiently and safely, as well as ensuring correct behavior, or increasing the efficiency on systems with VME.

But I will not be doing the full VM idea. Instead, I am thinking to maybe page align the DOS data segment (its position is not predetermined) and swap the entire thing using a single page. I do not consider the BDA important though.

The BDA will probably be swapped when switching to ring-3 threads.

I will not permit multiple kernels, only multiple data segments.

There are some things in the DOS kernel that point outside of it, such as MCB information. So I may need to somehow boot up the entire kernel.

This does not solve all problems. A change directory needs to go to real mode so that DOS updates its structures, for example, even though an extended version of this state exist for any trapped reads.

To do things like access the initial environment I need to swap the address mappings, have some kind of init VM, or in the case of INT calls, definetely swap address spaces or tell another VM to handle it.

This would be necessary to reclaim memory used by the bootloader to save conventional memory space. Specifically, the physical conventional memory.

Okay, but remember that there are TSR programs which implement drivers. They have to be permanently mapped.

Yes, but calls to them are generally done by INT and maybe far calls which are provided by an INT.

Far calls are problematic because unless it is trapped it will violate thread safety.

Hopefully this is not a problem.

## Instancing discussion

The idea is to modify either the FreeDOS bootstrap code, the loader, or build configuration, and change the load addresses.

The FreeDOS kernel loads at address 60h:0. That means the effective address is 600h.

This is obviously not a page multiple. The kernel is supposed to fit in 64K but I cannot be sure.

This address can be changed, but what is more important is that the DOS data segment is page aligned, but this will imply that the DOS kernel itself is aligned.

The build script has a load segment which is given to the linker script. This does not help with alignment of the data segment though.

> Concatenate the course strings in the SQL prompt?

Maybe I can send an email to the FreeDOS team? I doubt the linker supports alignments that large, but I would have to try it. Does FreeDOS rely on the Turbo C++ linker?

# April 2, 2026

## Is alignment of data necessary?

The kernel has a data segment, but there is also a standard one. That means there are 2 and in theory, they need to be instanced, right?

Not necessarily. FreeDOS is written in C, so it is unlikely to use self-modifying code.

Also, I think the INIT segment is at the beginning but I don't think the code segment of FreeDOS comes directly after.

The build system supports the small and compact memory model... I think? It does not matter, because I can always select the suitable one.

It looks like it has a segment called PSP which is at the start. There is a somewhat defined order of them.

I am not sure if it separates them in any meaningful way, except for PSP being at the start. Critical sections are not supposed to do anything, so I must do more research.

How large is the instance region? Why don't I test this first before I try to modify the kernel?

## The objective

I do not want simple instancing. I want to boot the entire kernel. That means implementing the load/init process and actually executing the kernel.

How is this at all feasible? I would have to use a RAM disk because the kernel reads parts of itself.

So this is a bad idea.

Instancing should be about using the same kernel image but toggling the VM-specific data.

It looks like FreeDOS does not support the Windows-specific API. It does have a field in the data segment for it though.

## Hosted or not

A hosted toolchain does not currently exist, but may in the future.

It should not require a special compiler to build the C library. It probably will not, though.

I have demonstrated that it is okay to override existing builtins like memcpy etc. with custom versions. A header file itself is based on this idea.

I am talking about this as a method of distinguishing test and debug functionality from the C library itself.

The compiler may assume the presence of a function like memset for example, and use it in optimizations. It often assumes that most of the time is spent in loops and it assumes a high number of iterations.

## Instancing Part 2

There are things that cannot be instanced or even should not be instanced. I have to look at the details of what FreeDOS tries to instance.

It is really hard to determine because the end point is defined in a strange way.

Additionally, the Windows 3.1 support is not default.

Regardless, it does actually work and it does so by providing the instancing table. I suppose I should trust FreeDOS.

It does require this though:
```
InDOSPolling=TRUE
```

I hope that is a Windows-specific thing. Apparently SHARE.EXE is required and relies on something enabled by this option.

SHARE will almost certainly not work under OS/90. I cannot think of a way in which it could. SHARE modifies so many system internals, including the SDA, so it cannot be done.

I can re-implement the network interface but I really am not that interested in doing that. It is better to have proper ATAPI drivers, although that requires some detection, and implementing the ROM FS. ATAPI is extremely bizzare. It does not often use 512 byte sectors (usually the sizes vary), and has a very complicated command set based on SCSI.

SHARE may not cause problems if only used for this sort of redirection, but it still needs to access global data structures like drive assignments (there is a table for it) and probably the SFT.

I suppose things like this are not instanced.

The FreeDOS kernel needs to be built for WIN31 support. I have an Open Watcom 2 toolchain and I am not sure if it will work.

https://www.youtube.com/watch?v=35OQjLYdvJ0

So it IS possible. I have to use the compatibility features then. WfW 3.11 tends to have more problems though.

I should still define the whole structure so I can get the correct offsets and whatnot.

If instancing as done by FreeDOS is too expensive (too much data to copy) I may be forced to do it all manually.

Important note: OS/90 NEEDS a keyboard and mouse driver. This is not that hard compared to other IO devices and can be done in different ways.

There is polling and there are also IRQs. Polling is easier but wastes CPU cycles. However, IRQs are not that much better because they send one IRQ per byte rather than per keystroke.

The information sent by IRQ cannot be immediately used. It has to probably be stored in some kind of buffer. UI applications are supposed to poll for input in some kind of event loop, and recieve the keystrokes (goes to root window first, and carried down).

Not really though. The UI isn't supposed to be polling driven, although it certainly could be. It is the root window or more precisely the HAL that manages it that gets input and provides it to the UI.

I have yet to decide if the UI will be multithreaded or not.

My idea was to have a separation between OS/90 userspace and DOS, but I have still not decided on everything.

Multithreading is probably the right thing to do. But I need a proper scheduler. In OS/90, processes will not be interdependent, but I do need some heuristics to determine which processes should get priority, at least in a passive manner.

## Scheduler

I have the concept of time slices which are taken from the idle thread and awarded to another process. What I need is a passive method of granting time slices to applications that are important. This requires collecting statistics.

This means:
- IO bandwidth (both in/out)
  - Is it doing both? Is it doing one more than the other?
- Number of system calls made

If the program is doing many reads, it is probably initializing and not doing much useful work. If it is doing both, I can assume it is doing heavy processing.

This will give high priority to compilers and linkers, for example.

The issue with this is that decisions need to be made very fequently, probably inside the IRQ#0 handler, precisely when it is time to execute a new thread.

Anyway, the idea will be some kind of IO balance score scaled by the total IO bandwidth. Maybe `(bandwidth/2) * (in - out)`.

The only thing I need to have is the ability to detect programs that are using the CPU heavily. Compilers go from being IO bound to heavily CPU bound, such that the time spent on compilation is longer than the IO needed to start it. But many programs work like this.

There are also threads that will be involved in software rendering. Updates to the screen are infrequent though, and only happen when changes are finalized. Windows for example has a an End Paint procedure.

For 60 Hz there are 16.6 updates per second, but this does not really matter since things are not changing that often.

There is a flaw in the idea of the idle thread. It still happens after a chain of threads have executed, and is essentially a period of time where the CPU does absolutely nothing.

Isn't that the whole point?

Maybe, but it means very bad latency. It may represent the time spent doing nothing correctly, but it happens as one massive block of time.

So I can either scrap the idea or find a different way to do it.

On the target CPUs, they usually run at a fixed clock speed and have no purpose for an idle thread other than to reduce power consumption when the CPU REALLY has nothing better to do.

Most kernels make the idle thread very low priority. This means scheduling may need such a concept.

Or I can stick to round robin for now.

## Build system

I should probably have a makefile in the root directory. Placing them in SRC is not the best idea. I could place them in an object file directory tree, but that isn't really necessary.

## ABI stability of stdint.h

I promise permanent ABI stablity, and stdint.h probably isn't. The SysV ABI makes no restrictions on stdint.h and I have found no mentions of any of these types.

The least and fast types are not very stable though. They may have changed at times.

## Why ctype tables?

Some of them can be done without it, and it only takes 3 instructions to inline.

# April 4, 2026

ctype.h/c are both updated now to use the table-free method.

## Build system, Continued

I need a makefile that builds the entire operating system and also installs it to a target directory, which for my purposes needs to be on a mounted disk image.

It will depend on each module in the src folder and run the make command on that module too.

## Making sure LFN isn't used

Every operating system has rules for what becomes an LFN name. I cannot tolerate LFN whatsoever, and my FreeDOS test image does not have it.

There should be either a script or make function that sanitizes the name so that it always becomes an 8.3 name.

## Instancing discussion

Even with instancing, there are some precautions.

I should probably use some kind of template instance which has the MCB information set up correctly. I do not have the info to reimplement any of that in 32-bit code.

So when the multitasking memory region is configured, I can be ready to run the program without manipulating any structures I would prefer not to.

Additionally, I can have hook layer to enable transparent UMA allocation, and non-standard memory sizes too, but any other allocations will need to operate on the DMR (DOS multitasking region) with DOS functions.

DOS unfortunately has state variables inside either the SDA or the instanced region that affect the MCB allocation.

Instancing does not necessarily mean we cannot share information, such as the SFT and even the driver chain. Access do DOS is handled more safely than in VMM32, which permits multiple threads to be in the DOS kernel. It needed complex hacks to get things like CON working, for example.

CON will just be hooked in my case.

I can go build a WIN31 kernel on my other laptop, since this one can't run ia16-gcc at all. I already have NASM too.

## Finished building FreeDOS kernel

I build the kernel, this time with open watcom 1.9 and I added the Win31 features. It also gave a very useful map of every symbol!

Okay, everything is confirmed to be working.

## How can modules depend on each other?

Not manually registering modules has a problem. It does not allow a module to depend on another. For example, the freestanding part of the C library. So I should define the modules differently.

There will be many more programs requiring the C library, for example.

I could have a file containing a list of dependencies, for example.

For example, kernel can have in `depends.on`
```
crt-fstd
```

I should probably put them in separate directories.

This can lead to circular dependencies, so it important to be careful, but there will be very few dependencies. The kernel needs crt-fstd, and most programs will need both.

This allows other developers to add their own software to the source tree with less effort.

This requires generating the rules with the dependencies included.

NOTE: Uninstalling does not require removing dependencies.

# April 5, 2026

## Module dependencies

Make already has dependency graph capabilities, so I should use it to handle module-level dependencies.

I should actually avoid calling recursive make commands because it is much slower. It is better to use inclusion combined with eval. It can be done in a loop.

## How to handle this

There are no more than 2 toolchains:
- Freestanding
- Hosted (in theory)

Then there is one external assembler, NASM.

So there should be some common variables:
```
# External assembler
XASM
XASMFLAGS_KRNL

# Freestanding C compiler
FSCC

# Freestanding C compiler flags
FSCCFLAGS

CFLAGS_KRNL

# Hosted C compiler
HSCC
```

Sort of like the Gentoo make.conf file. I want CFLAGS to be configurable. This may be too many options though.

It should be simpler than this though. I think there should be default flags for warnings and werrors, since certain warnings mean almost certain failure.

## UCS-2 and Codepage 437 translation

The text in a long file name is required to be encoded in UCS-2, but OS/90 only supports codepage 437. To make this work, I need translation between the two encodings. And no, I will NOT be using lookup tables here.

The double box drawing ranges are easier to interpret because they are always in the range 2550-256C.

The single line box drawing characters do not have much structure and are ordered by their weight. This doesn't include the mixed ones, which are in the afformentioned range.

I could store a list of mappings and use a binary search, although I have to be careful not to use too much stack memory.

The will be a total of 128 mappings. A bsearch means I can find the mapping, so the complexity is 7 in the worst case. It can be easily optimized and not worry at all about off-by-one errors.

How is this all supposed to be possible though? I still need two tables because they have to be sorted.

Mapping a c437 to a ucs2 is completely O(1) due to the size of this list being 256 bytes long for 128 characters, and I removed the wasteful ctype table from the clib, so this is fine.

When caching is added I want file lookups to be fast and not a bottleneck.

Anyway, the binary search idea can work for converting ucs2 back to c437.

# April 6, 2026

## Proof of concept

The BIOS keyboard services can be hooked to allow for a multitasking monitor that can recieve commands. Desqview did this.

The issue is being able to prove that DOS actually multitasks correctly. As in, I can do the classic "run DIR in both command prompts" experiment.

An alternative is to run a somewhat complex program that does various kinds of IO. Perhaps building the open watcom sources in TWO THREADS. That could work.

I could also install some UNIX utilities and run scripts to perform tests, and obviously do these in multiple threads.

They will have to be text based utlities, and exclusively 16-bit. I may not have DOS memory multitasking for quite some time, and it actually is not an essential feature for basic tests. Adding it will require some changes to the scheduler.

## Changes to V86

The algorithms will remain the same but the method of finding a handler will change to a filtration model using a linked list. This means handlers are called in order of time on insertion.

This permits the kernel to implement extensions and allow protected mode software to use translated addressing, and it allows making access to DOS safer. The other model actually made this impossible.

So basically, I can implement multitasking DOS and not have to even have a memory manager! Although I probably should have one.

## Proof of concept 2

If I can prove that the idea fundamentally works, then everything is easy from that point on. And I am closer to this than it seems.

If my codebase works as I hope it does, and things like interrupt reflection and V86xH still work correctly, I should be able to move on from there.

Now I need to finish up the build system

## Build system

One compiler should provide the freestanding and hosted environment. The latter is not available and probably will not be for the forseeable future, and is not technically necessary, since even the freestanding toolchain can build programs while assuming the presence of a C library.

### Variables

- CC: The C compiler for everything
- CFLAGS: The global C flags for everything (mutune, march, etc.)
- XASM: External assembler (NASM)

This should be all of it. Additions should be done manually with carefully named variables, such as:

- krnl_CFLAGS=$(CFLAGS) -ffreestanding ...

This would be what is passed to the command.

### Continuing

It is quite simple. Every module has to create a dependency chain starting from the source files and place the result in the BLD directory.

Builds should occur with one invocation of `make all`.

A source file should be build with an invocation like `make bld/foo/foo.o` or something like that.

But what should be the root directory? I should be able to build modules by name directly and not deal with the SRC directory at all. There is nothing wrong with changing directory, because I already know where the build folder is.

It probably does not matter. And all the paths can be absolute to the project directory when compiling.

Something like `make src/krnl/centcom.asm` would do nothing because there is a dependency on the file, but no recipe to make it (it is already made).

Installing a module requires its other dependencies to also be installed. This means I have to depend on other modules by name.

Depending on a directory makes sense but make gives it no special meaning unless the directory depends on its contents, which makes sense.

So I could have a rule like:
```
bld/krnl: src/krnl/%.c src/krnl/%.o
```

This makes sense. I depend on the BUILD of the module. Installing requires it to be built first, although usually this does not trigger a full build in most projects. It can here though.

So users can bootstrap by running `make install-os90`.

# April 8, 2026

## Combine kernel and boot?

I can use filter-out to not recompile boot386.asm and make the kernel one single package.

The only issue with this is that changes to the bootloader require rebuilding the kernel...

Not quite. The KERNEL.BIN does not depend on the bootloader, only the install target does.

I also have to filter out the interrupt reflection code.

But anyway, this will work and centralize related code more.

## V86xH

Does it handle IRQs correctly? I know I can receive them, and they go to protected mode. It is also possible to even manually initiate a reflection to real mode from a PM IRQ handler, and there are probably use cases for this.

Basically, if there is an IRQ handler assigned for PM, then it should be the one in control of the device that sends it, so we assume anything else is safe to reflect.

IRQs are necessary when doing V86xH because keyboard and disk services usually keep them off until they are waiting for a device to respond with data.

So there is no problem, although reflection is possible by a call to a noreturn function for that purpose with minor changes.

I still don't think it is that useful, only that it is possible.

## Makefile

I cannot use wildcards in dependent rules because Make cannot resolve the pattern.

Instead, I need to list all the objects (with paths) and provide it to the rule so that it can make each individual object file.

Matching both assembly and C files to the same object file pattern works.

# April 9, 2026

## Kernel headers licensing

I should re-license to LGPL v2.1 or later because any program build with these definitions has to comply with the license, and it would actually be illegal to build and release proprietary software that uses the OS/90 headers, at least for kernel mode.

The kernel is part of "OS/90" but the library is technically not. I am not sure how important this is legally.

The C library will almost certainly depend on OS/90 and probably will not work under DOS. However, it technically is a system component, because nothing works without it.

# April 10, 2026

Consider:
```
void* memset(void* __restrict d, int c, unsigned long size) __asm__("__memset");
```

memset is a builtin function when the build is hosted. When the compiler does not know things like the count or alignment, it will call __memset in this case.

It has to support declaring this function because that is the point of a header. The underscores in the `asm` are required to compile in strict compliance.

This works in GCC 4.0 and 3.4.6, so it can be used.

The only point of this is to do what exactly? Why bring this up again? I wouldn't do this in header files, but rather, do it in the name when declaring the function.

For example:
```
void __memset(void* __restrict d, int c, size_t n) asm("memset")
{
  ...
}
```

The prototype used by programs is still the same. I just get to compare to an existing C library with less effort, and have embedded test cases. This was actually the original idea, although some of these functions cannot reasonably be made portable (most are however).

Except for things written in assembly, which would necessitate more serious testing, the libc code is actually very portable. printf requires IEEE float and a modern-ish computer with flat memory, which is portable enough.

BTW I would not use `__asm__` directly, but instead use a macro.

The underscore thing is not relevant though.

In freestanding builds, the builtins are directly invoked, so strict compliance in this case is not possible. This means I can actually make the compiler invoke whatever I want it to by giving a definition for a function and letting the builtin call that while keeping all stdlib assumptions (that is, it knows that symbol in question is available).

I tested this, and that is the case. It will call whatever is defined as memset, for example, and only uses `memset` without any special characters as a fallback.

Testing against an existing implementation is generally a bad strategy though, because I should only follow the standard. However, I find it appealing to have integrated test suites to prove that certain things work, like with printf.

It is a neat feature, I suppose.

I need to complete more of those freestanding functions though, such as strstr for example.

## printf compatibility with far pointers

Open watcom and MSVC support something like this:
```
printf("%Wp", far_pointer);
```

However, open watcom actually supports far pointers, and GCC does not. So it can only exists so far as it works when __far is defined to nothing for flat model compatibility. This was very common in old code, and is how Win16 programs were ported to Win32.

## Copyright and the C standard

I need to make sure that I do not reference the C standard directly. It is a non-free text that is sold. It is especially important not to copy text directly.

Okay, I got rid of one of the direct quotes. That should be it.

## Public domain

I should actually eliminate any public domain code and replace such things with the BSD license.

## License in general

A license like BSD allows for easier integration with proprietary codebases, which is likely in embedded settings. It is also unambiguously clear that I have written it, and BSD does maintain attribution.

I think I will use a BSD two-clause, and that means I need to keep the current repository private and open a new one.

In fact, if the previous code was GPL-licensed, it makes it impossible to create a derrivative work for it, if that is published.

## Switching to BSD license

The only obstacle is the fact that FreeDOS uses GPL (v2 I think). This is fine, because I never use their code directly, and the changes necessary are build-related and not done in this repo.

> Make sure the V86 code handles the operand size prefix
> Some BIOSes such as SeaBIOS may do something like pushfd or popfd.

The process is currently ongoing, but yes, OS/90 is now switching to the BSD license. This means the kernel and all headers will be permissively licensed.

# April 11, 2026

## Problem with printf

I cannot implement vsnprintf because the count isn't part of the final result.

The length passed to the ouput function is never recieved by __bprintf so it cannot do anything with it.

It can be done with a local function though, but this is extremely bad and the compiler very poorly implements it. It also changes the call signature implicitly.

The only change needed is one more argument to __bprintf so that it can implement this.

Okay I did that.

## Other changes to printf

Floating point code needs to be totally removed for the kernel.
The kernel also should not have a %n modifier.

Nothing prevents the use of float in freestanding builds, but they must work in a kernel environment so I have to eliminate any floating point code.

So far, I have very little of that done, but whatever uses float should be modified to avoid it with the preprocessor.

## Floating point in printf

### Exponential form

> Remember, I may want some partial compatibility with DOS source code, so I will need the conio.h and dos.h libraries. I will use watcom as a reference.

This is quite simple. I need to adjust the decimal point (technically it isn't one) until there is one digit, and then... convert?

This would work, but I had other ideas too. It included doing something like a change of base.

Getting the number of whole decimal digits is simple enough.

It is something like `1 + log2(x) / log2(10))`.

log2(10) can be made a constant written in hex form for precision.

However, the log2(x) operation is normally done with a math library, but it technically does not require one. In fact, the answer is basically given by the float value itself in the exponent, although there are values which can be problematic like INF or NaN.

> Does it actually give the answer?

This of course only works for positive exponents. Negative ones require a different method.

The idea of using repeated division works but it is very slow for large numbers, especially if done in divisions of 10.

Why don't I work on correctly handling extreme values then? It makes exponential form easier too, and makes printf actually standards compliance (aside from the fact wide chars are not supported).

BTW in the C locale wide characters are basically zero extended 8-bit characters so I can still add it as a feature, since it requires no transcoding.

Doing this for LDBL on x86 is more complicated because of the explicit digit and different normalization rules.

Not really. If the value is normalized, it should work functionally
the same way. I will try that, but I do need a real x86 computer.

My thinkpad cannot be used since the broken mouse causes it to bluescreen so I will run it online.

```
struct Decomposed_dbl {
  unsigned sign;
  unsigned exp;
  unsigned long long mantissa;
};

static struct Decomposed_dbl DecomposeF80(long double x)
{
  struct Decomposed_dbl r;

    uint16_t top2b;

  memcpy(&r.mantissa, &x, 8);
  memcpy(&top2b, (void*)(&x) + 8, 2);

  r.exp   = top2b &  0x7FFF;
  r.sign  = top2b >> 15;

// 	printf("| %llx | %u\n", x, r.mantissa, r.exp - 16383);

  return r;
}

static size_t CountWholeDigitsDbl(long double x)
{
  struct Decomposed_dbl dbl = DecomposeF80(x);
  long double ld = (long double)(dbl.exp - 16383) / 0x1.a934f0979a3715c9p+1L;
  printf("[%Lf]\n", ld);

  return 1 + (long double)(dbl.exp - 16383) / 0x1.a934f0979a3715c9p+1L;
}
```

This seems to work.

How is this useful though? For decimal conversions it may be, but not really for exponential.

Maybe I should think more of a portable solution.

The exponent obviously can be converted to a base of 10, and I did that as part of all this. That is the "e" component. If I divide by 10^(EXP-1) I can get the first digit, or go lower to peel more digits.

> The portable way could also be to adjust the decimal point, but it obviously has the problem of losing precision very quickly for extreme values. Regardless, that is an inherent problem with using a non-compliant solution.

What? It cannot possible work for extreme values, even if we don't care about precision. It will almost certainly fail.

Actually, I tried it. Seems to work, but it only works to 6 fractional digits precision.

It is also VERY slow on old hardware, but actually not that slow. It may take at least 2M clocks for an extreme value.

If I can convert the base 2 exponent to base 10, can I do the same but in reverse? Then I can create a value to divide with. Maybe this works and gives slightly better precision.

BTW "adjusting the decimal point" makes no sense and does not help at all. What is happening here is basically converting the number normally and then changing where the decimal point goes and adding an exponent.

I am sanctioned to limit the precision if it exceeds the 4095 limit.

I have done some experiments and dividing completely destroys the accuracy. It accurately represents about 19 of the digits and the rest are replaced with zeroes. Most of the time, it uses bignum arithmetic to do this, which while complicated, is actually quite intuitive for both exponential and decimal forms.

## printf continued

Have I considered how floating point will work with context switching?

## Floating point context switching

The floating point unit is supposed to be disabled by default, which can be done using a flag, and only switched when a program that has not used it does.

To support the 287, a configuration that existed on the Compaq Deskpro 386, and the two methods of signalling errors, a complex solution is needed.

That and also the ability to not activate float context switches until needed.

The 287 is not simply an older generation and supposedly has a different way of handling infinity, which is a major difference in semantics. I am not sure I can support it, but it should not be a major difficulty.

There is an instruction called CLTS that changes the task switched flag, which for software multitasking only serves the purpose of trapping when an FPU instruction is encountered. This is necessary for any switches that are ring-3 based and unfortunately requires one single branch. Floating point code in the kernel will be written only in assembly and related to context switching.

I have written about the context switching design before. I should update it and consider improvements.

One idea was to not use bitwise but instead rely on decimal-based encoding.

Currently it uses a nibble-based encoding which means some bits eare technically wasted. There are 3 sources and three destinations.

What? No, it uses one nibble for the whole thing, right? What made me think it needed "34 entries"?

Using decimal encoding means the highest number becomes 22, which is not more compact. Why did I actually think this? Probably that 34 number that made sense when I came up with it but actually makes no sense.

The switch action can be 0x22 so yes, 34 is a feasible index IF I use two nibbles, but I wont. If I use two for both, it is a maximum of 10, which *4 means I use 40 bytes to the table.

There are a total of 9 switch actions. This requires 4 bits to contain, but not all 16 entries would have to be used.

I could enumerate the entire thing. Only 9 entries are needed, which means 40 bytes. Not sure it would look that good in source code unless I use a lookup table (not expensive).

It would reduce the count from 10 to 9, which isn't that much, and I would need a 16-byte lookup table, so it means more space in the kernel is used.

Can I use relative addresses? I tried that using a jump table, but it required more than one branch.

## How fast must context switching be?

1MS is very high, but it does make OS/90 suitable for soft real-time software.

An old 80386 will run a 16 mhz. That means 16M clocks per second.

That means 16,000 clocks run per milisecond. 300 clocks brings it to 15,600 clocks spent on useful work.

So 15,700,000 clocks are used doing useful work. That means 300,000 clocks are spent entirely on context switching.

This is not intolerable, but is also why I really need fast context switching.

It is also necessary to ensure that the code is easily pipelined. That means making sure the memory operations run side-by-side with minimum decode penalties or register dependencies. This can cause a one clock instruction to take 2-5 instead.

I expect context switches to take less than 300 but I have to measure it.

## Block devices, filesystem, IDE

The target specification and command set is probably ATA-2. Supporting fixed drives is not that difficult and there are plenty of tutorials for it.

But direct disk access requires properly handled block devices.

DOS has a drive parameter table list and a driver chain. I have to be able to make a list of drive letters and know what BIOS number they use, or what DOS driver services them.

There are also drives which act like fixed drives, such as CD drives. ATAPI is extremely complicated and works nothing like regular ATA, and it uses SCSI commands instead.

There are also partitions which act as separate drives.

So block devices are very complicate and require a kernel interface.

FS drivers should not use INT 13H or anything like that. They should use volume-relative methods to read from the disks, and query one interface to look for volumes that they have responsibility over.

The MBR should not be seen directly by the FS.

What I need to know about each volume is:
- Does the BIOS have a driver for it?
- Does DOS have an external driver for it (.SYS)?
- Is the block device containing it formatted with MBR?

I have looked for interfaces to get things like USB legacy emulation and also the type of the disk (SCSI or ATA).

Why does my old document say to use AH=32H INT 13H? It does not even work like that.

There is AH=48h but this is only supported on systems with the extensions, which appeared after 1998.

Drive parameters only exist for floppies since the information is more complicated, except for the CHS information.

What is the objective here? I want to find out if the BIOS supports the device. This can be done by getting the drive parameters (beware of bugged BIOS) or trying to read the first sector of it to get the MBR or boot sector.

Floppy disks almost never have partitions, and most operating systems do not support it. A and B are the fixed floppy drive letters.

The rest may or may not exist. They can be implemented by the BIOS or by drivers.

DOS has a drive paramater table which is a linked list. If it gives a list of drivers supported by DOS, then it can work.

A and B are guaranteed to be reserved, although sometimes there is only one floppy drive.

BTW I cannot confirm if floppy drives work at all unless I try it on real hardware with realistic workloads. The hardware is extremely unreliable and some features are not accurately emulated. However, the floppy drive is practically unusable without a 32-bit driver because OS/90 does not preempt while doing DOS/BIOS calls.

Anyway, the point is that each letter maps to an extent in one disk which may have a BIOS number or not. So I can have my own drive parameter table.

Block devices can belong to any device type. The VFS layer (I suppose it can be called that) allows the introduction of drive letters entirely in protected mode.

Interestingly, the ability to dynamically add drives existed in DOS before UNIX introduced the VFS, from what I have heard.

This will need to exist in OS/90 in a legacy comtible way.

Summary:
- A volume is described by:
  - Does the BIOS/DOS provide a driver for it
    - Can also be inserted by a purely 32-bit driver
  - The extent that it controls
  - Driver that owns it, or reclaimable 16-bit blockdev

Filesystem drivers can enumerate the volumes and control them. In practice, only FAT and maybe high sierra will exist.

## FAT Drivers

FAT is not a very complicated filesystem. OS/90 will not depend on LFN, so I can start off without it. But I do need to consider how caching and allocation (dents and space) will work.

Filesystem drivers are very hard to get right. I should make sure to place many sanity checks (not assertions but deliberate checks for errors).

### Caching and sector addressing

This could be part of the block layer, but there should be an abstract way of accessing ranges of sectors. It should also be hookable at some level to allow for caching to be integrated.

```c
Sector_range sr;
VOLID vid = GetVolumeByLetter(C_DRIVE);

CreateSectorRange(&sr, vid);

sr->Include(0, 1);
sr->Copy(updated_boot_sector, size);
sr->MvUp(size);
sr->Finish();
```

I was thinking of something involving toggling/switching or something. That way once something is no longer used, the cache software can reduce or remove the RAM used for it.

The idea here is that I can perform operations without allocating space for it, such as zeroing a range, making directory entries null, and things like that.

In the case of directories though, it is more important to flush data back to the disk frequently.

> Remember that disk access has alignment requirements too. For ATA and Floppy, it is usually 2 byte alignment for PIO and DMA has different requirements. I think ISA DMA is the same.

For directories, they are usually read more than written, so I would prefer read caching in that case, because damage to the directory structure is probably more serious than individual files.

As for caching, it will probably resemble something like LRU or maybe a hash table where collisions are used as part of replacement, and there could also be priority to it as well.

Knowledge of the filesystem enhances caching and allows for speculative read-ahead for sequential operations. For random access, smaller buffers are better.

> Remember to add some watcom extensions to printf in zyra-c. That include far and near pointers, binary output, and maybe the U64 type.

Caching should be integrated with the kernel.

### How to build FAT drivers without the OS

The caching layer should be portable.

I am thinking of some kind of hash table. It can work using sectors as keys or maybe something else.

If it uses sectors as an identity hash, it does not help with the hit rate much. I could introduce deliberate collisions based on something like "priority" so that less important data tends to contest the lowest parts of the virtual disk space.

It is still better than nothing though. Sequential/random optimizations can be done in the C library.

Anyway, I do not really have much of a plan currently.

## ATM

ATM will not be operational in OS/90 for a long time. It could work on UNIX but the things I can do with the keyboard are severely restricted.

I should talk about keyboard and mouse.

## Keyboard and Mouse

Serial mouses will have to be supported since that is what old hardware used before USB.

However, I cannot see a way to separate the PS/2 mouse and the keyboard. It is part of the same hardware.

No serious OS project can go without at least one actual driver. This is probably the easiest, but it does require some work for mapping the keys and whatnot.

### How to develop

My DJGPP cross-compiler is broken and has actual bugs in it. I will try to use open watcom instead.

DOSBox-X is probably the best option for accurate emulation while being convenient, but 86Box will be more accurate in general.

I may do it in 16-bit mode so I don't have to deal with the complexity of setting up an IRQ handler.


# April 14, 2026

## Support for Watcom?

GCC extensions are used very heavily in source code, but I am open to the idea of supporting other compilers. Clang should have zero problems in theory, but I have yet to decide on one executable format.

Old MSVC is not a candidate because it had a very limited linker and lacks many necessary extensions.

I do really like the idea of bootstrapping the OS from an old computer, but it isn't realistic, and so far, I have a dependency on the GNU make, which is technically not a major problem. So far, no UNIX shell scripts.

Open watcom should be largely interoperable with cdecl/SysV code, and it does support a subset of C99.

The linker of watcom is quite powerful and does many of the same things the GNU one does. It can also produce flat binaries.

I think the ultimate problem is executable formats. COFF is easy but requires the use of a DJGPP compiler, which can be freestanding.

I will prefer to use a 9.x version because the latest seems to have actual bugs in it and generates wrong code.

> Interestingly it still successfully ran my printf test suite.

I will be building an old version of DJGPP and I will use that universally. I think version 4.0 is a likely candidate. This is for self-hosting reasons, so that an old PC can compile the OS and libraries in perhaps a few hours. It will quickly become IO bound unless a ramdisk is used, which is not entirely impossible with enough RAM.

ELF should not be used at all in this OS, actually. The go32 format of COFF is sufficient.

The only issue is not being able to have a hosted compiler that compiles dynamic libraries directly, but they are essentially just object files anyway.

> I will NOT be doing this, although it is something to consider for userspace only.

## GCC versions

C99 is the choke point for what hardware can compile OS/90 in a feasible amount of time. Even an old version will need perhaps 200M of free memory to compile anything non-trivial, and the binary itself is at least 20-30M, excluding the driver and linker.

I only need DJGPP because of COFF, but it has to be a recent version for my usage.

__builtin_types_compatible_p is supported in 3.4.6 which is good enough for my use, I suppose. printf relies on it, and it isn't that well encapsulated either.

> Watcom 2.0 adds a lot of targets to the linker, so it could even produce COFF.
> If I am worried though, I could compile 1.9 on macOS, if that is at all possible, of course, and then use 2.0's linker.

Open Watcom 2.0 has frequently crashes though, and it is possible that it has bugs. Its test suite is not nearly as comprehensive as that of GCC. So using it as a main development platform cannot work.

## DJGPP cross compiler

It appears that DJGPP actually supports version 14.2, which is very recent. I will probably use an older version to save time.

# April 15, 2026

I don't know why, but this seems impossible. For some reason, the compiler compiles libgcc with march=pentium which is completely wrong.

If I use the DJGPP binutils I could in theory use ELF as an input format.

That is the idea, but if I want to use a modern toolchain, I can rely on ELF instead. I do not need any of the new features, and I can avoid depending on the DJGPP fork.

Also, I am not so sure it works like that at all. The toolchain usually expects object files to be of a specific type, and can then transform them into other types, but DJGPP needs COFF.

I have always wanted to avoid using ELF, and have considered using PE, which is actually supported, or its intermediary COFF variant, which has nothing to do with the go32 COFF. PE is actually not that complicated, and follows a similar format.

There is also objcopy for coverting to PE if necessary. objcopy supports its COFF format in the case of drivers and DLLs.

The intermediary format should not matter. My current i386-elf linker has no support for anything other than elf, which is fine because I can use objcopy.

> Why not use simplified elf though? I can use objcopy, right?
> It is more efficient to have a script for it. Also note that it makes it very hard to have a hosted compiler when a non-standard format is used.

I do not have PE support and cannot transcode to COFF. I also do not yet know what coff format LD refers to by coff-i386.

> Why not use ELF though? I never have to use all of its features, and it is very well-documented.

## malloc

There are a few constraints:
- No control structures in the heap memory for integrity reasons
- Preallocation for all of such structures
- Better than O(n) in the average case
- Uses the page allocator, no UCM

This means the number of allocations will be bounded to some limit. Based on the smallest possible chunk size, it is possible to have enough space to allocate all memory without exceeding the max number of allocations, but it is not feasible.

My idea is to store the "center" of the free list and variables indicating which side has the highest number of free spaces. Freeing does not move the center, but allocations do, and the allocator tries to keep balance.

This should in theory cut the complexity in half.

Freeing can be done in different ways. It could naively leave a hole in memory adjacent with another hole, or it can merge with an adjacent hole and create one free range. Freeing memory in such a way is not uncommon.

The slowest part will be getting new linked list entries, and page allocation. This means allocation units need to be very small and reduce page allocations.

## Freeing deallocated pages

I can use a reference count, but this does imply support for that at the page level. The only interface I need is alloc/ref/unref.

> Can I have a separate list for allocated/free entries?

# April 16, 2026

## Keyboard

### Detecting the mouse

I will assume the 8042 is already working and is AT-compatible. There will probably never be any USB-HID drivers so I can assume its presence somewhat.

I have to detect the presence of the mouse reliably.

The idea is to try and send messages to it and get a response. If it does not respond, it is not present.

This requires timeouts, which I am not quite ready to implement but should be possible to fill-in.

A naive timeout would depend on the CPU speed, and is the reason why Windows 95 fails to boot on processors faster than 1000 MHz. This would work fine on most emulators though.

## Physical memory allocation

I think I will use a bitmap. This was the original idea and will be used for other things too.

I can use an x86 SCASD instruction and look for anything that has free bits. For a 386 to scan 16M of extended memory in the worst case, it need 128 iterations.

I should keep count of free pages to ensure that I never partially allocate.

For large allocations, it is better to scan for groups of 32 bits are see if they are all free and perform byte-level operations to do allocation.

The idea is to have a certain number we want to allocate that is known in advance to be available, and try to enable bits for these, and bring the count to zero, and also map them directly into the virtual memory because that will be the only record of an allocation's existence.

It isn't that slow and can be made to minimize slow branching.

On a computer with 4M of RAM total (and less in extended) there will only be about 20 or so 128K entries available, which is not a lot, but always serves as a good starting point to find free pages.

It has to work though. The proper bitmap allocation should not be though of as a fallback, but a necessary part of the allocation process.

I could also use population count as part of this with a lookup table, since old CPUs do not have it (it was only introduced in 2010 I believe).

Why though? It does not really help that much, because I need to iterate on the bytes anyway.

## Bitmap allocation

Hamming weight is not entirely useless and makes it easier to allocate small quantities, specifically 32K, because that fits in a single byte when aligned.

However, allocation will require iteration to allocate the right number of bits.

The ultimate fallback is to call the bit array allocator for the entire list, which is the absolute worst case.

# April 17, 2026

Continuing some things I wrote elsewhere...

There is a high amount of interoperability between Open Watcom and GCC, but it requires the use of extensions because the OW version of cdecl is not compatible, and is in fact not even the convention.

I could of course use something like stdcall but it falls back to cdecl anyway, so it isn't feasible outside the kernel.

OW allows defining complex calling conventions using pragma aux. It is actually more advanced than GCC.

It is still a challenge to have true compatibility.

## SSE alignment?

Newer versions of GCC expect the stack on entry to be 16-byte aligned. Ths is currently not supported.

SSE requires kernel support too. It isn't really something I am thinking about. libc and other libraries probably have to be built in this way.

> Rename the tables to things like stID, asID, or something like that
> Also, charge phone
> I may want to expand the grade table to include information about the submission, like a link or file name.

I also need to generate the data. I will use a Python script for it.

Things needed:
- List of random first and last names
- Random assignment names

## More on open watcom

OW will have much faster compile times than GCC because the code generator does not write assembly code, it converts the low-level IR directly into machine code.

I may still depend on GNU make though, because I have used many of it features.

Not only that, though. wmake is not at all POSIX-compatible and is only inspired by it. That is why it does not call itself "make" since it is no implementation of it.

So no matter what, I need to use GNU make. It is also what I have installed.

There is a way documented to get the stack pointer using pragma aux, so yes, it should be able to build the kernel.

What it lacks is the ability to do expect or assume, but the optimizations are not overly agressive to begin with.

### Can it run printf?

I need to make a few changes. Mainly in the type comparison macro. Internally it uses __builtin_types_compatible_p.

This can be eliminated with few source changes, but does make the code slightly more bloated.

This probably does not matter much, and GCC or Watcom should be able to optimize identical code paths. OW is good at optimizing variadic functions.

### Marking unreachable code?

This could be done with deliberate undefined behavior such that the compiler assumes it never happens, however, the problem with that is obviously that it is undefined and the compiler could insert a check for it and try to insert a trap or error handling.

It isn't that helpful though. GCC has very aggressive loop optimiation and thinks many iterative operations on bytes are done way more than they really are.

I need to rebuild the watcom source tree then, since it has probably recieved bug fixes.

# April 18, 2026

## Note about inlining in OW

```
#pragma intrinsic
```
This is used to enable instrincics on a function. The headers check for `__INLINE_FUNCTIONS__` and if defined, it uses the intrinsics and inlines things like memset/memcpy/etc in the same ways as GCC builtins, even in a freestanding library free environment. It also has intrinsics for IO ports instructions which should be usable without including `conio.h`, which are useful for the kernel.

That last part I cannot yet confirm though.

Watcom cannot really provide a truly freestanding environment. It is not something I can rely on.

There also may be calls to something ChatGPT calls __U4D which is probably the 32-bit divider in 16-bit mode, so there may be a __U8D. It should be linked in automatically, or perhaps manually by the linker script.

## Linker scripts

Being able to get the address of sections is another issue. They should be relocatable and have a name which can be used as a symbol. I am not sure how new symbols can be defined for their sizes, though, and assembly code has deal with this in an abstract way to set up the BSS section correctly.

There are many sections that could be generated by the compiler. OMF makes it easier through the use of segment classes, but I probably need to read some examples first.

Should I really do this though? Compile times are not that bad on my Mac, and it is probably a side show to have official support for two completely different compilers. I can leave the door open for it in the future, but GCC is what I am used to and it is available in DOS so it should not matter, and so long as I use a limited feature set, I should be able to use an old compiler.

However, even GCC 4.0 will need 100M of memory or so to compile a non-trivial file. Watcom will need a fraction of that, and its linker is probably well-optimized too. The idea of being able to easily self-host on DOS is simply not possible except with a workstation-level computer.

## Build system: is make needed?

I can technically write my own build system. It isn't that hard.

## Justification for Watcom -- Self-hosting

Open Watcom is much more portable and can be compiled with a number of other compilers, although it obviously needs itself to build the second stage of the bootstrap.

This means that the OS/90 C library can theoretically be used by open watcom to run entirely natively under OS/90 with no directly dependency on DOS whatsoever.

On the other hand, DJGPP ports it to DOS only, and a POSIX-compatible C library would be needed to support GCC, along with a port of libstdc++ which also requires a hosted compiler that builds OS/90 executables directly.

This means OS/90 could build itself without running a single DOS executable.

OW uses way less resources and does not require a 2000's computer to build from DOS or OS/90.

An operating system being able to build itself is the ultimate proof of concept. GCC makes this possible in practice through DJGPP but not in theory, since DOS =/= OS/90.

## Using NASM

Segments can be declared by name along with their groups, but the names are different and do not need to start with a dot, and usually don't (unless done so explicitly?). They may need to be given groups explicitly, since most assemblers provided .DATA and .CODE to do exactly this.

## More on watcom

It will still want to build itself with its own libraries, so I doubt it really achieves much, although the subset of the C library used by Watcom obviously is supported by other compilers that can bootstrap it. Even if I explicitly override it somehow, it is allowed to start assuming the presense of its own library and could use unsupported functionality. I have no intent to implement all of the Watcom C library extensions.

The difficulty is in retargetting Watcom to use my own C library. It may require changes to the code that add OS/90 is a new target.

The supplement is also linked with the rest of the C library and may require reimplementing the major functions in it (not actually that hard).

zyra-c will not support static linking for a while, and will rely on a DLL.

# April 19, 2026

## Watcom memory fences

Watcom supports memory fences by marking a function as modifying memory.

## ABI

I am currently defining an ABI and making sure that both Watcom and GCC use it. The C library is mostly ABI-friendly, but I do have to specify explicitly the ABI used to export functions in libraries.

GCC uses compiler options or pragmas to change the code gen for the ABI, while Watcom allows for complete customization at the procedure level with pragma aux. They are able to do everything I need.

That means:
- Inline assembly
- Memory fences
- Struct return pointer passed as first argument on stack
- Small structs NOT returned through registers!
- Packing of structures (using pragma pack)
- _Pragma
- Naked function written in only ASM
- The Win32 PE format
- Manual symbol decoration/naming

Alignment specification does not seems to exist.

Aside from these features, it is possible to encapsulate most of the differences such that if it compiles, it probably works too.

# April 21, 2026

I should probably put this project on hold soon, I will be very busy soon.

## Feasibility of using open watcom

If it can compile and run printf and succeed through the entire test suite, I think it is acceptable.


> I should test strength reduction on the conversion routines.

Okay, I have time to try this. Strength reduction of division can always be done manually, but I want to see what OW is capable of.

It does no such thing whatsoever, yes even 2.0.

But I should try a more serious function.

Watcom seems to generate smaller code, even with performance optimizations. It always had a reputation for this.

The resulting code looks very space optimized despite the flags. It uses XOR and sign extended add when writing zero characters to memory, and puts it in the loop. GCC avoids doing this entirely.

GCC 9.1 gives a 281 for the integer converter, and watcom is at 177 bytes. This time no strength reduction, and this was done on O2.

SR can be done manually, but I am not quite sure what the general formula for it is.

9.1 is able to SR the division but not the modulo (the latter is possible). OW does not actually know how to use the modulo result from division at all, and runs two DIV codes. Obviously GCC would perform a bit better, since it's newer tech.

Open Watcom does many of the same basic optimizations, and can be thought of as competative with a really old version of GCC. At one point it surpassed it in many ways, GCC was free in the 90's, back when nearly nothing was.

# April 22, 2026

## One problem: no branch alignment

I assume data is aligned, since C somewhat mandates it for portable programs.

Data is aligned, and procedures are generally aligned at a paragraph boundary (16 bytes) which is mostly optimal. But branches are not aligned whatsoever.

It mattered less back then and is responsible for some of the bloat added by newer compilers. That is not to say it was irrelevant.

For tight loops alignment often improved cache usage. On the 386 it probably didn't matter though.

It also leads to WAY less bloat in branch-heavy code, such as printf, and the lost performance is inconsistent and very small.

So it really is not a big deal.

BTW it is possible to use inline assembly to jump to a label in both compilers. GCC has the builtin but it can be provided using an inline function if not available for either.

## The possibility of supporting super old compilers

This would mean C89 code only since that has a much wider range of support. C99-specific things which cannot be done with extensions would have to use a separate library, perhaps.

I can change printf to work in C89 and use long long for GCC and U/I64 under Watcom.

The code must still compile though, and it must comply with strict aliasing

I wonder why I should bother supporting OW though, other than virtue signalling. If I want to write in C89 style, that is fine, but supporting 2 different compilers which have totally unrelated methods of doing anything outside the standard is a bad idea in general. Not to mention the fact that OW 2.0 is not very stable and is quite crash-prone, and may have a higher number of bugs.

MSVC lacks a lot of the useful features and wasn't really that good at optimization until the 2000's, so compatibility cannot go that far.

I also don't think I have that much time to figure out how every compiler works.

So I am justified in using GCC for everything because I can carefully ensure that the oldest possible versions (within reasonable limits) can compile OS/90.

If that is the goal, then C89 it is.

## stdbool.h

This does not exist in C89 mode and cannot exist. It was offered as an extension before in several compilers because C++ had it but it did not have the same semantics as C++.

## `long double` and `long long`

GCC had support for this very early on. Not the case for watcom though, but it likely had an extension for it. I know Turbo C++ did.

long long was also supported and its pass/return semantics were probably stable at some point in the early 90's, since GCC 1.27 has long long and it was released in 1988, which predates the official release of ANSI (they based it on the pre-release spec).

Yes, the return semantics were exactly the same, using EDX:EAX.

So GCC it is. Forget the other compilers.

## The branch alignment topic

It is good to limit the alignment and avoid bloating the binary, which uses more RAM and storage.

## More on old compiler support

I still have to do effectively a partial rewrite of printf (although nothing too major).

# April 23, 2026

## C89 discussion

Designated array initializers are supported in C89 using a deprecated extension. The method is to use no equal sign.

This is still an extension and I would prefer not to use it

I actually can remove one of the DAIs and the rest of the arrays don't use them.

## Long long

1.27 seems to store the value in big-endian form. long long was technically not specified in any existing ABI, so this was within reason to do, but is critically incompatible with the C99 implementation of long long on these systems.

I tested this and it is the case.

This is a rather critical incompatibility, and I hope it was changed between 3.0 and 1.27.

Most likely they used the definition of a structure, and a small one with two machine words, hence why it goes in lexicographic order (not technically big endian actually, just two little endians out of order).

Next step: find out the oldest possible compiler that supports the correct long long. There is no work around if the ABI is not stable.

# April 23, 2026

This is an important determinator of whether or not any of this will work. There is also long double, which MUST be passed/returned the same way too.

Actually, 1.27 did NOT support a real long double, from what it seems. It is still 64-bit double precision.

long double actually did exist in the C language since 1989, but it did not have dedicated functions for it until C99. It is also legal for it to be 64-bit, and it was not yet specified in any ABI yet, so it may be an issue.

I still have yet to test an old but feasible compiler for either this or the long long int type.

The challenge is actually finding a compiler this old and getting it to work.

There are other things to consider, like the pushing of 80-bit float values, which normally goes on the stack, although it is not a multiple of 4 in size so it causes some problems.

> May 11 DBD PRESENTATION

So the goal is to get the following to work:
- long long
  - Pass and return
  - Data layout
- long double
  - Pass and return done correctly

Floating point clobbers and the registers saved were stable for a long time and specified in the SysV ABI. I checked the i386.h file and confirmed this too.

2.7-2.9 probably had a stable ABI.

This brings the minimum requirements for bootstrapping to something like:
- Pentium at 100+ MHz
- PCI mainboard
- 32M of RAM

## Analysis of GCC 2.7.2.3

I have it running in an emulator.

- Returning long long:          GOOD
- Storage format of long long:  GOOD
- long double conventions:      GOOD
- pragma pack:                  GOOD
- Attributes:                   FAIL

I wonder what builtins it had though. I think builtins predate attributes.

- Types compatible:             FAIL

Not having attributes is a big deal, but not that bad. I should reduce the use of extensions anyway.

I should not depend on their presence, but obviously they can be used if tested for (must ensure that GCC is new enough for each). I can use a header for builtins with macro definitions.

Inline assembly works well enough too. It has not changed much.

- Statement expressions       GOOD
- Auto type                   FAIL

## Decision

I am moving everything to C89 henceforth. This includes printf, for example.

I would like to confirm that printf actually compiles on an old version of GCC though, but I have yet to confirm this.

Most of the code will remain the same, and the original is still saved.

I am not sure why attributes did not work though. The header files use them. It may have been a syntax error.

# April 25, 2026

## Attributes

They should exist in this version, and are seen in the header files.

- Attribute packed: GOOD

What about alignment? It is not that important but good to have.

- Attribute align: Some problems

It does not work with alignments larger than 4 and gives a warning about maximum alignment of the object file.

## Portability

First of all, the cdecl calling conventions will be universally used because they are standardized. So no definitions for that.

Then there will be some MAYBE_ macros for things that are not guaranteed to be available. These will always be defined. Then I will carefully define everything else based on the GCC version.

2.7.2.3 will probably be the hard limit. There is no way an older compiler will be able to build the OS.

> char is unsigned char seems to work. This is good.

## The linker

The ELF format is basically required at this point, but I need to ensure the older linkers work too.

This is not quite as important because a newer linker can always be used.

I need it to be able to output flat binaries.

It does support it. And the linker script format has not changed very much.

## Next steps

I am not sure about GNU make though. But I have some other things to consider wrt the build system.

I think the way it will work is that I will install the desired modules for testing and uninstall the rest.

There are also emulator configurations. Bochs does not support certain ancient hardware, but 86Box and PCEM do not have any kernel debugging components at all.

QEMU does not have built-in instruction step through though. I do NOT want to configure GDB.

However, I think once the kernel is completed I will not need to step through assembly. I will also be able to use the COM port in both directions for keyboard communications.

Using the COM port is useful for debugging on real hardware (which I do not currently have) and for debugging on different emulators.

This can be done under qemu too.


# April 26, 2026

## Feasability of Win16

Running Windows 3.1 KERNL386 in OS/90 is not very realistic, but technically possible if extensions are implemented by DPMI, and a certain GDT entry is provided.

DPMIONE is able to do it, but DOS prompt obviously does not work.

While this is a neat idea, it is not that useful, and not something I would bother to test either.

DPMI extensions are much more useful though, because I can avoid having to implement additional system calls.

It costs little to have it, and it enables Win 3.1 to work at least in standard mode. Probably I should keep it.

## April 27, 2026

> I should read AST's OS book

> Disk caching should not use direct mapping exclusively, and have some other strategies to reduce misses.

> Also, consider things like disk scheduling, and reorder the requests to avoid seeking. Doing that takes at least 1MS on a fast drive, so it is important to reduce seeks.

> That does require sorting though, or the use of a constantly sorted array.

> Reqeusts can be optimized if they do not overlap/depend on each other. Calculating things like this is quite slow (possibly quadratic complexity) but very little compared to the slowness of IO.

I want this to be completely integrated in the kernel. Simple caching and scheduling can make even real mode INT 13H requests massively faster.

Also note that sector sizes are not always 512 bytes, although for ATA devices it almost always is. ATAPI uses larger blocks with unusual and sometimes not even power of two sizes.

## Bit array allocation

I can use a 16x4 table to make allocation easier. This will be the idea.

```
lut[/*Bit pattern of a nibble*/][/*N bits to allocate*/]
```

This requires making allocations based on nibbles, but it is a massive improvement over scanning each bit. (IS IT?)

It should be. It fits in 4 486 cache lines and 2 pentium cache lines, and 1 modern one. The LUT can also be used twice in the per-byte loop because it handles N=0 correctly.

This also makes it easier to fit the inner loop in cache and other things.

Which one should come first though? The number of bits is variable and does change, particularly in decreasing order.

Why would I do this though? It is good for other uses, but fails at generating virtual address ranges, unless I add that somehow.

It still requires iteration (this is faster too).

Virtual address space requires efficient allocation though. It has the possibility of being a significant bottleneck because there is more of it than RAM. They also have to be fully contiguous.

## The disk cache idea

What I came up with was basically a one-way associative or direct mapped cache. CPUs do something like this but they do not use one way.

It is like a hash table with a fixed number of entries for when there is a collision.

This is only really applicable to hardware which has inherent electrical parallelism though. In software, it makes things slower, if anything. We cannot perform comparisons on indices automatically.

So the idea of direct mapping can work for disk cache. It only has the risk of underutilization or storing less important data.

Actually, I think "associativity" does work. It allows a set to map several entries and have a "skew" in any direction based on usage patterns, which is not something done by one-way associativity. This would require a set of size 4 or so.

We would also be caching quantities close to the allocation unit or cluster size (although this can and should be avoided when doing partial reads of a cluster... more on that later).

Actually, it is true, it is necessary to avoid reading extra sectors because it wastes cache and disk bandwidth, in the case of cluster sizes larger than a sector.

So a sector is probably the best unit of caching here.

Associativity helps because if we consider very small sizes of cache space, perhaps 2M of cache for a 128MiB disk.

In this case, there are 4096 cachable sectors covering a space of 262,144 physical sectors.

# April 28, 2026

The main point of set associativity is to have cache replacement policies. It isn't feasible with a full-associative cache and impossible with one-way cache.

There are for example LFU and LRU.

# April 29, 2026

Older versions of GCC do not use `march` and instead use `m[3456]86`.

Using march would then be an error that aborts compilation, since -m matches with every following character and must be within a range of options.

Also, 2.7.2 has a bug which disables strength reduction even in O2, which should be worked around.

EGCS introduced mcpu and march, but the former is deprecated, and mcpu is not supported in 2.7.2.

This is annoying, but fixable. 2.7.2 had no Pentium optimizations and EGCS did.

So there are 3 cases, it seems:
- Old GCC (2.7.2 and before EGCS)
  - Only m486 , default is i386 code gen.
  - This is like mtune and march together, but only for 486
- EGCS-->GCC under 3.4.6:
  - mcpu is like mtune, march like today
- New versions 3.4.6 and newer:
  - march and mtune work as expected

# April 30, 2026

## TUI

ATM will be developed inside this source tree. It can start automatically, or a DOS prompt can be opened saying "Run startatm to enter user interface" or something like that.

I suppose I will use SDL for testing purposes. It will include some hand-rolled platform-specific parts (can they compile in C89?) for the visuals and input processing.

> Remember a few things for ATM
> Because signed coordinates are used generally, ensure there are runtime checks for overflows on certain operations. Points will be signed short.
> Add functions that test if the window allows scaling or moving somewhere.
> Consider using a totally switch/case method of handling events, so there is one place to search for issues and I can follow from there where everything gets dispatched from.
> Consider adding window classes like in Win32, or maybe an "interface" pattern?

BTW "overflow checking" and overflows are a MASSIVE issue in the C language. Assertions that cause an overflow can sometimes not go off when expected, and other similar problems (mainly if not casted to a larger type).

I should define some ATM interfaces now.

It is best to use a structure for the parameters in the draw library., because they are very similar. It makes code way more readable.

# May 1, 2026

## Clipping

> Clipping can be optimized for the screen bounds, instead of doing it twice.

## Error handling

Return codes from the draw functions are there to validate the input parameters, but why should I return at all? Panics can be inserted using nothing more than the C library. It is better to handle it like that than to make the error completely silent and give no indication as to where it came from.

## printf hex float

This doesn't seem to work.
123.45

## Implicit 1 bit

The double precision format has an implicit first digit which is always one except when the value is zero, NaN, or INF. This is what appears when outputting it as hex.

# May 2, 2026

Note that there is also a concept of a subnormal number, which changes the meaning of the whole digit to zero. This occurs when the exponent is zero, which indicates a power of `-1023`, and the fraction is not properly normalized.

This allows it to represent numbers smaller than something like DBL_MIN.

I have seen it working. The exponent seems to be adjusted for the subnormal form.

Leading zero bits when subnormal can be counted while shifting the mantissa to the left, and proceeding as usual.

I am not sure about the x87 format. It has the explicit integer bit, so I am not sure how subnormals can exist (I assume this bit would be turned off then).

ChatGPT says there is no real difference, and the J bit being on is pseudo-normal (not generated by hardware, technically invalid)

## Subnormal handling

First of all, the type of the floating point value does matter. double does not output the same way as long double on x86.

This was not accounted for, but it is possible to use a long double and truncate it, right? x86 surely provides such a feature.

Yes, the compiler truncates it by storing the value on the stack and reloading it as a 64-bit double.

Actually, this is irrelevant. There is a length modifier field inside the FR, so I can do the necessary operations on those.

Both need to be converted into the wide format and then passed to Ftox.

Subnormals need to be handled in the code that calls Ftox, because double gets an implicit digit while long double likely does not (if in x86). I would have to compile with DJGPP to test this on x86.

### Affect on other conversions

Subnormals cannot be represented accurately in decimal form, but possibly in exponential decimal form.

What? I will almost certainly be forced to truncate it, so I doubt the result will end up meaning that much.

It will probably look something like `0e-18` or some other number, but with zero. And no amount of precision will make the true value available (it would take 4800+ digits).

The only thing to make sure of is that subnormals don't crash printf, because arithmetic on them may not work as expected.

## Denormals are zero?

Intel compilers treat denormals as zero at all times. However, glibc accurately represents them.

This is because glibc and many other commonly used C libraries use arbitrary-precision arithmetic, and they accurately represent it.

DAZ is mainly an optimization because demornals are extremely slow to deal with in hardware.

Actually, it is possible to do regular math on them and extract SOME digits, but it is EXTREMELY slow, even more so on old computers, and doing repeated float operations makes it even slower.

So for %a I can represent it correctly, but otherwise, there is no real need to do more than print a zero.

## Is float decimal conversion safe when done "wrong"?

The exponential conversion is fundamentally based on the same digits, but represented differently.

Sure, but there are some things I did not consider earlier, mainly the implicit bit of double. It means the change of base is not as simple.

Using digit peeling for even %e will probably cause a redunction in even the precision of the resulting number, rather than just inserting zeroes.

But I am more concerned with decimal and whether or not it is actually safe (as in, the loop terminates).

Normally floating point values should never be used in a loop. I can probably have a way of terminating it as a fallback.

It is possible to do this without using fmod but it is much slower. It would involve /= by 10, copying the value, and multiplying that by 10 to get the digit.

This may actually not be that much slower. FPREM is supported by x87 but is a separate operation that does not divide at the same time. I would then have to issue a divide.

With pentium timings:
- FDIV: 39
- FPREM: 16-64

And the alternative method:
- FDIV: 39
- FMUL: 3/1

Even on older processors, it is actually more optimal to do it this way, and no dependency.

The only way to stop iterating is to do the proper operation for finding out how many decimal digits there are in the whole component. IDK about the fraction yet, but that already has a fixed number to it anyway.

If I multiply the bias-adjusted exponent by `0x1.a934f0979a3715c9p+1`, then it works, and gives the answer to the number of digits. This is tested too. The value does not need to be expanded any further, only the exponent is needed.

What? I don't have to use float operations. I can always convert to an integer if needed. x87 uses FIST for this. Then I can do a regular modulo operation.

This is not actually faster though. Not even on a 486. On a 386, it will be at least as fast.

So it is way faster to use floating point for all of it.

There is one issue though. I need to be able to separate the fractional component. That was the proof of concept I was working on a while ago.

I can also convert it into an integer and subtract that from the fraction. That should work fine.

## Note about the hex literal

This technically did not exist in C89. It is a C99 addition.

So I should convert this constant to scientific notation. It actually does not lose precision.

# May 3, 2026

Not quite. The compiler strength-reduces modulo most of the time.

It did not always do this though, which is a problem. I can do it manually and check the resulting code for quality. It should be about the same.


```
        mov     eax, DWORD PTR [esp+4]
        mov     edx, -858993459
        mul     edx
        mov     eax, edx
        shr     eax, 3
        lea     edx, [eax+eax*4]
        mov     eax, DWORD PTR [esp+4]
        add     edx, edx
        sub     eax, edx
        ret
```

It doesn't generate good code at all.

> It is actually wrong. I need to try again.

```
unsigned Mod10(unsigned x)
{
    const unsigned q = (x * 0xCCCCCCCDULL) >> 35;
    return x - (q + q * 4) * 2;
}
```

This generates optimal code on old compilers. Which makes integer modulo feasible for float conversions to perform digit peeling.

Wait, is it actually safe to convert to an integer though? This may lose data for extreme values, while a naive conversion does not.

Separating the fraction and whole can be done though, and I have written code for this (no idea where it went).

Yes, it is impossible to separate fractional and whole components using only simple arithmetic.

I should probably make a header-only library with these things. The strength-reduced mod10, and floating point-related code that runs on x86.

It will still not have a directly equivalent in x86.

There is an integer round feature, which should work if combined with subtraction.

## FRNDINT

This is the instruction that can be used for that.

No actually, unless the rounding mode is changed. But anyway.

Consider a value that cannot be converted to a 64-bit signed value. It is undoubtedly extreme. It cannot even accurately be converted. So falling back to exponential form is simple enough.

> Make sure that FP operations for doubles are performed on a long double to avoid accuracy loss.

> I may actually be able to convert double accurately with zero loss on the x87 because of the wider format. This needs to be confirmed.

Actually it only works to 17, according to ChatGPT.

So I will handle extreme cases with exponential form (it naturally adds zeroes from inexactness) and handle normal cases with casting.

> The mod10 thing actually generates semi-optimal code even in 2.7.2, although older versions try to use a lot more registers than are needed.
> I should really make this a library.

> True, but it is kind of useless without division. There is a strength reduction for that too, and that is way more important. It is probably a x2 speedup.

I should probably get printf to compile, though. In that case, it is good enough for the kernel.

## Big integers?

> BTW printf is affected by the rounding mode. glibc does not respect this, but musl does.

I can reserve their size because I can determine the number of characters in a float value.

Do I really have to extract the components at ALL?

The x87 format has a 64-bit significand which means any value requiring higher precision is either whole extreme or fractional extreme.

I will look at double
```
123.456: 405|EDD2F1A9FBE77
456.0  : 407|C800000000000

123.45678: 405|EDD3BE22E5DE1
45678    : 40E|64DC000000000
```

I probably have to use rounding (with altered rounding mode) to do the fractional component thing. It requires subtracting the whole, almost certainly. The significand is a binary integer multiplied by a scaled multiplier anyway, it has zero correlation with anything decimal related.

Why would I do this though? It will still be fractional. It does not make it whole.

For positive extremes, there is no fractional component. I can think of this whole thing as integer arithmetic on the mantissa. For simplicit, we can assume a positive exponent.

Calculating 2^n is the challenging part. If I were to do repeated multiplication by 2 it would take FOREVER, even on a new computer.

> I had a simpler solution than some kind of "recursion." Something based on searching backward with bits to generate the decreasing powers of two that must be encoded and then multipled in. For example, 2^512 is part of the expansion if bit 8 is set in the exponent.

I am not yet sure about fractions. In theory, I would divide them repeatedly.

When I had the idea of using an intermediate number to store the multiplcation carry, I forgot something.

I can just add it to the output number.

## The approach

- Create bigint for final result. It will contain the mantissa.
- Create bigint for the multiplication constant and init to 1
  - This will be multipled successively

Wait... I think I am misunderstanding how the exponent works. I have to evaluate it using minimal multiplications. This isn't really bounded by the bits at all because it is all multiplicative.

I think this requires a proper exponentiation algorithm, because we are not using the native radix.

If I have something like 2^16,000 or something, how would I actually compute this.

What if instead of multiplying by 2, you multiply by 8192?

I think there are algorithms that actually use a logarithm table. This is probably the right way to think of this.

Algorithms to generate this multiplication constant are floor(log2(n)) bounded, so they are not actually that slow. Also, the things we are multiplying are always small enough binary integers, and can be carried without an intermediate value.

13 multiplications is a LOT though, but it is at least possible, and will not take days, maybe only a second or two, in the absolute worst case. It also makes rounding easier, and allows me to claim true compliance.

# May 4, 2026

It is also possible to multiply by some really large power of two. It reduces the multiplications to something manageable. Simpler, but probably slower. The carry must fit inside an integer.

That isn't particularly helpful though, because the formats are different and conversion implies overhead.

Multiplying requires an auxillary accumulator to add the results into. There isn't really another way to do it.

Why generate the constant though? The mantissa is an integer that first in 64 bits. I can multiply it directly.

I can multiply is by anything that is feasible to generate from the exponent.

The formula is basically:
```
k^x = 2^(exp)
```

So I need some extremely large number that I can multiply. And BTW it has to be 100% optimal and I cannot fall back to multiplying by 2.

This still accomplishes nothing and is probably less efficient than other methods.

glibc supported correctly outputting floats since the 90's, so I don't really have an excuse.

## Float formatting algorithm

The hardest part is always generating the multiplier for getting large extremes.

This requires an algorithm that generates this value. I could use something ridiculous like a table stored in a file, but this file would be way too large.

Actually, exponentiation by squares does in fact have logarithmic complexity. There is code on the internet proving it with a spreadsheet.

It should require no more than 13 iterations, which is slow but not intolerable.

# May 5, 2026

The multiplication isn't that complicated, actually. The idea of using a wide carry variable is actually useless and has the same complexity. Addition of the shifted partial products is very easy to do in-place and gradually, with no auxillary space except for one partial product.

So a multiplication requires:
- Factor 1
- Factor 2
- Destination (partial product addition target, overwritten)
- Auxillary

It cannot be done directly in-place though.

I can add to the destination the digits gradually. The intermediary accumulation step done on paper is technically not needed here.

The number of digits needed for a multiplcation result is essentially the sum of the number of digits in the factors, so it can be allocated on the stack this way.

What auxillary? Do I actually need one?

# May 6, 2026

printf to C89 has been successful so far. All 106 tests are passing. It also compiles with stricter levels of C89 compliance. That means no mixed declarations and whatnot.

## Build system

The use of make to build the entire operating system seems unusual. All the makefiles are included into one. Can it be done differently?

I could go for a two-layer approach. A makefile can register each module and their dependencies (this can also be automated, as it often is with cmake and other C++ build systems).

Submakes can be used to build each module and they can include a definitions-only file with the right variables.

Then dependency tracking can be simplified.

```
crt: crt-fstd
        ...

krnl: crt-fstd
        ...
```

I could also iterate through each directory of the modules that are desired in the build and install/build them, and then uninstall the rest, but this would be less efficient.

This eliminates the present disorganization in the makefiles and makes the names shorted and less confusing.

> By knowing the size and associativity of the cache, it is possible to allocate virtual addresses is such a way that minimizes interference between similar indices.

# May 7, 2026

I wonder if old GCC can compile it and run the tests. I forgot the password to the Red Hat installation though.

> Password for RHL: 10293847

Actually, I found an extremely old version of DJGPP and it works under DOSBox. The patch version is 2 but it is effectively the same as the other one from Red Hat Linux.

It apparently does not support binary literals. Restricted pointers are also nonexistent and were not present until 2.9. This causes many errors.

## Dropping to 2.7.2.1

I have to re-evaluate the compiler for similar criteria. I have noticed that it does not support __builtin_unreachable, so that makes assume not possible. The alternative could be deliberately invoked UB like using an infinite loop with no side effects, which essentially conveys that it is unreachable (and GCC does insert traps for certain kinds of UB), but it is UB after all and the compiler can diagnose it in any way it wants (i.e. not predictable).

Other than that, it should be largely the same.

There is also no __has_builtin in this version, so I have to use the GCC version number.

Actually, there is no way to get the last number, and additionally, it does not matter. Unreachable does NOT exist in this version. I can use the infinite while loop trick instead. The compiler is technically allowed to reject the program though in the case where it is guaranteed to occur, but it can never guarantee it to occur in switch/case statements.

# May 8, 2026

## VGA text mode

A VGA text mode would not be 4:3 most likely. I can have 720x400 and a 90x40 text mode.

Or I could use a graphical mode that is 4:3 but render only text to it. This is difficult because it requires efficient generation of the text content.

I do know some hacks which enable fast drawing of text. It is also possible to do a proper bitblt using VGA hardware, although I don't think I will be doing that directly. The background and foreground colors can be easily drawn using a special bit mask port.

This still requires extremely slow IO.

I probably would get better perfomance if I did triple buffering with a text FB and a VGA FB in this case, but that uses WAY to much memory.

Actually the idea of a mask is bad, but what isn't a bad idea is simply using that to map a color to the incoming bits. It should be possible under VGA hardware.

Still much slower than text mode, but the screen in 640x480 and it is faster than a full GUI. It also allows for a real cursor.

It will be maybe 5x slower.

The ISA bus is locked at 8M but the ISA 8-bit (16-bit is probably no different) version of the VGA is no more than 1MB per second. 16-bit access leads to a marginal improvement on the Pentium-based emulator (more significant but still small on older processors).

This means I actually know how long it will take to perform the operations. I will need 3,600 byte operations.

It takes 0.00343323 seconds to do all the operations. That means 3.4 miliseconds, out of 1000 in a second. This isn't bad, and is only the worst case.

With the other advantages: this is completely viable and gives a proper 4:3 screen and sharp-looking text, a proper cursor (that can even be changed dynamically).

The VGA text mode format is also totally optimal for its size.

The code used to blit must be done in assembly (it is simple though).

## One problem

It is technically not the fastest solution because it requires port IO. The solution is simple. If the colors don't change, do not perform any port IO at all.

I may want to use the Write Mode 3 for this purpose.

It seems that it toggles between the latch register and the contents of set/reset register. The latch is only updated on reads and is consistent on writes.

I can write the background or foreground color and then read it subsequently (this should be done in ASM since C will optimize the dead read). and then use it to select the colors.

This is very effective for drawing text and was one of its primary purposes.

I could also, in theory, use multiple latched reads while memorizing where to perform them, and avoid port IO entirely. The colors, as they are encountered, can be stored in a lookup table, for example.

Or I can write to a portion of the screen and latch those. This would be entirely branchless!

This section can actually be outside of the visible portion of the screen too

> I should test printf under a newer DJGPP GCC (12.0). The test fail may be caused by a platform difference.

## Cause of the printf problem

It is because old versions of GCC do not allow redefining keywords, which is okay because it is still UB according to the standard, and C++ explicitly prohibits it.

In almost every UNIX-like system size_t is either `unsigned int` or `unsigned long` but the latter is FAR more common.

## SUCCESS

All 106 tests run successfully.

> Do arbitrary-length integers have to be represented as strings?
> It is mostly to avoid having to do extremely slow modulo operations to extract digits. Although, that could actually be done with a recursive divide-and-conquer algorithm to bring down the number of divisions to logarithmic complexity.
> Multiplication can be done, even in pure C code, using carry-out chaining, and there are ways for it to stop early. There is a procedure in the SDCC standard library that does such a multiplication. A 16383-bit number is 2048 bytes instead of almost 5000.

> Division is problematic but only needs to occur once anyway.
> Yes, about that... how will the division work? Handling negative powers implies division by `1/2^E`. How would I divide 1 by a number of I cannot represent exactly in float or get an exact result from?

> Division would be bit-bounded. This is slower than decimal division. There is also no relationship between a number and its reciprocal unless a derrivative is used and we know the previous one.

For the fractional part, there is still the issue of subnormals, so the integer does have to be slightly larger (not significantly so, only 64 more bits).

I am not technically required to output more than 4095 characters to begin with. However numbers with that many fractional digits minus 2 or so require accurate output.

Yeah, but 10 is not exactly represented. It needs accurate integer handling.

> Fixed point for the fraction?

## Is BSD3 compatible with GPL?

This is important, and I may need to change the licenses again, because this creates problems with integrating OS/90 sources with GPL-licensed code. I want other developers in the DOS/retrocomputing community to be able to use my code in their programs.

FSF says it is compatible. It imposes no restrictions in contradiction with the guarantees and requirements of any GPL version.

So derrived works can be GPL-licensed but the BSD-licensed source code remains and cannot be changed, because of the additional requirement that they cannot use my name to endorse a product using my software. This is dual-licensing, and is used on many open source project.

## Fixed point

Fixed point can work, and be used to implement the desired digit peeling, because floating point actually is a lot like fixed point (except for the fact it is "floating").

Multiplications should work by essentially multiplying the number by 10 and extracting the carry to get the whole component. This is not exactly infeasible. Because I have enough bits, it is possible to multiply by a constant like 10 repeatedly and accurately, perhaps even in-place.

Yes, I do need arbitrary precision integers, because obviously this is FIXED point, not floating. Something like modf would enable this to be done quite easily.

In the case of subnormals, they are often treated as zero by compilers (some offer this as an optimzation by default) and have almost no effect, but they do have a value.

The constant of multiplcation is 10. I can perform a chained multiplication using the overflows, which themselves can be based on something not actually a multiplcation.

Such as
```
r = (x << 3) + x + x;
```

This would be 2-3 machine instructions and way faster than a multiplication. GCC generates something like this in assembly.

Fixed point arithmetic will likely be useful for my calculator implementation because it allows for more accuracy, so I should keep my code adaptable.

That optimization is done by very old versions of GCC too. Not sure if the 64-bit part of it is.

GCC also does this for long long too, even the 2.7.1 version. It probably convers long long operations internally into separate 32-bit ones.

> Copying to the fixed point requires chained shifting between two long longs, it would seem.

# May 9, 2026

## Digit peeling

In the fixed point format, this is actually done naturally, and I can zero out the whole component for each extracted digit.

So altogether, I would seem that I have a good plan for formatting floating point values.

## Whole component

There are ways to theoretically stength-reduce the div/mod operation, perhaps, because it is a division by a constant. This transforms the resulting operation into multiply and add operations, that could potentially be chained, allowing for div/mod to happen much faster, and avoids a recursive approach.

This can also be combined with my integer formatting function which is highly efficient. This avoids doing 4932 or so divisions, and reduces it to more like 548 calls to the integer formatter, which split the numbers by division and uses optimizeable div/mod loops.

It may not be common case optimized like most common algorithms, but it is simple enough.

## Does my integer formatter work correctly?

I did some testing and it looks foolproof.

## strtod: does it require complete accuracy?

Yes, it does. DBL_MAX for example wuld have to accurately translate it from a string.

This is sort of the reverse operation. It will also require the big integer method, which would be used to generate the final floating point value (with rounding). strtof and strtod can be based on strtold and fail if there is a bound error.

I may need to convert these procedures into a library at some point.

## Header files

Since the C standard technically does not define slashes in header files, and because I do not want to have a conflict between macOS and OS/90 headers, I may want to include subdirectories explicitly using the -I option. Any headers not defined by C or certain DOS APIs can be used.

This would be useful for any of the needed libraries.

As for my GCC 2.7.2 testing environment, my solution could be to write a script that configures it to work on the current directory (as a D drive).

## Continuing with float formatting

It may be possible to convert one part of it using float and the other using either fixed point or an integer (same procedures used for them though). It has 64 bits of precision so 19 decimal digits in either direction should basically be the maximum. If one is under, the other is over, and MAY necessitate an expensive conversion for that one, but not the other.

ChatGPT says it is possible to perform stength-reduced division and format chunks of 9 digits. Division by into a 64-bit result are not feasible.

However, everything else should basically check out. THe whole idea is to make up for what the float lacks in significant digits.

> Experiment with bolded text for things like keywords, perhaps?

# May 10, 2026

## VGA mode 12h continued

I still have to perform port IO, although only for the background color, since that has the lowest variation vertically. This means the amortized time is usually better than the worst case, which itself is also manageable.

A branch is still required though, but it is much faster than the alternative. It is likely not taken.

This will support 8x8 text mode, and can even support a theoretical 8x9 text mode too, but I have yet to find one.

If I do, I would consider it. 8x9 gives a text mode of 80x53.

That is kind of the problem. I do not have enough characters vertically. Why did I not think of this? The alternative is to use a width of 7, which is misaligned but permits a text mode of 91x53 if I find a 7x9 font.

This negates any background filling optimizations that I could use.

Not necessarily. It just makes it slower and more complicated, but the write mode optimization can be used. It requires computing some error mask and filling in the previous column (it is no more than one basically) with the new background color.

Displaying text can also be done in a similar way.

I think most displays had decent support for 720x400 because it was frequently used, and they probably used overscan to compensate for the differences between that are 640x480. Both modes were used extensively, and probably looked okay because CRT monitors handle scaling properly.

I have to prevent column duplication (8/9 bit) and develop the cursor drawing with the font update functionality.

Something like this may also need to handle changing the cursor and having 4 quadrants.

> Not quite. Quadrants are just a different way of understanding offsets to the cursor itself.

## 8x9 font?

I found a nice 8x9 font from the TelePC. The thin look gives off a UNIX vibe. It is legible despite the size.

FRAPT is able to load it. I assume it is stored in the normal format with 9 bytes for each character. It actually has 2 rows of empty space, presumably for readability.

So this font is available and looks okay. I will be using that then.

For mode-setting purposes, I may want to reverse-engineer TM.EXE. The source code is NOT public, but I can obtain the IO port operations that occur within it (possible?).

It should be easy to configure this though. One bit change should suffice. I may want to test on different emulators.

How can I reverse engineer it?

Not really through analysis of the machine code. If anything in my code is inspired by the original in any way, it is copyright infingement, and I do not want that. It only has an unclear "freeware" license, which is even worse.

The best way to determine this is to instrument every IO port instruction between the entry and exit of the program given certain argument.

Bochs is capable of this using instrumentation but it has to be compiled. I have yet to get bochs to compile correctly, but I can always try. I currently have no bochs installed.

## Bochs taint tracking idea

https://github.com/googleprojectzero/bochspwn

So it already does exist. Interesting.

However, it is not a pointer provenance engine. Something more like a memory taint tracker. Still effective though, and has caught at least 50 memory safety bugs.

## Continuing with the IO tracking

For some reason bochs has memory region tracking but not IO port tracking.

The operations probably have no dependency on each other.

Anyway, I have zero confidence in being able to program the CRTC in a way that is safe to the user. But why would it be a problem? It should use similar timings to the 720 mode, right?

TM.EXE does not even have a copyright notice. It is just self-labeled as freeware. This is quite horrible. Making it a dependency is basically impossible because it does not have any actual copyright terms, and that does NOT mean it is free to use however I want, but basically all rights reserved by defualt because freeware is not an actual legal term, and there is no notice so it means even less.

I may contact the author if possible.

Or I can look for an alternative text mode changer that has public source or something friendlier.

The solution to all this is probably to do more concrete research.

ChatGPT failed to do it. It got the memory row stride correct, but the rest completely failed.

If I could just have an outline of what within the VGA was effected, that would be very nice.

## Found code that does it, and it works

The code is public domain, and it successfully sets 90x60 text mode. I have to adapt this because 90x60 wasn't originally intended. It will actually be 90x44.

The only issue with this is running programs that use 80x50 text modes, but 90x60 would be very hard to read.

So I can look at this example code and adapt it, and give proper credit of course. It looks like the CRTC controller registers are "locked" be default and need to be unlocked, which probably caused ChatGPT to fail.

## VGA bandwidth to system feature

There is something that stops streaming video to the monitor and reserves all bandwidth to the system. Terms like "black out" are used, but I am not sure what that means in practice. I suppose the monitor does not send any signals (leading to blackout) but it gives maximal bandwidth to the system, allowing for faster full-screen redraws.

If used liberally it would lead to black flickering and probably be intolerable on real hardware.

It is also possible to ensure that updates happen on vertical blanks only by polling a certain bit, or to use page flipping (supported in text mode, at least 8 pages exist, which is more than enough). The latter makes more sense and fits scheduling constraints better.

# May 11

I will be very busy this week, so I will keep this short.

90x44 text mode will probably be the standard is OS/90, with a 8x9 font. A 90x50 mode is also possible but it serves little purpose and does not help with DOS windows at 80x50, and makes the text harder to read.

I made one single change and it is the 90x44 now.

This could be executed as a real mode program or more likely, a subprocess of the UI process. That means it would suspend the execution of the 32-bit UI to do it, and then return. This is inexpensive, and the mode-setter could theoretically be replaced to support other non-standard configurations.

It may be a better idea to adapt all of it into C code though, and not have a program at all.

The next step would be to load the font RAM.

There is a claim somewhere that OS/90 is all original, so I should keep it that way by rewriting the code in C.

## Float formatting

The problem with the fixed point or binary integer approach is that while it is a natural solution for the fractional part, it is still ultimately a bizzare format for both the CPU and the decimal system.

The decimal-based solution is dependent on the speed of multiplication (which can be enhanced with lookup tables that are not very big).

The algorithm is supposed to be exponentiation by squaring which is log2 bounded and needs 13 multiplications, either by itself or by 2.

> I could use a LUT and 4-bit BCD format to potentially double the speed of basic operations.

These multiplications are probably insanely slow. There is the possibility of multiplying 4000 digits with another 4000 as part of squaring.

There are ways to add the partial sums to the total by doing the shifting and adding in one operation.

So the multiplication operation would be best described as probably "linear time" because it does not collect the partial sums or anything.

However, there is also the carry resulting from it which in the worst case is decreasing linear complexity.

So it is actually a sum.

Worst case looks to be 7.9 million.

Yeah, completely impossible then.

But this isn't really accurate at all. Maybe it is if I did 999....^2. Also, this is more complicated and takes more memory.

I should use fixed point and integers then.

In practice, it will take millions of clocks to complete, and the user will have to wait several seconds.

In fact, if I made a lookup table that is stored permanently on the DISK it would be faster to access. It would just be extremely large.

By that I mean the multiplier in the decimal approach. Although it would be extremely large, in the megabytes basically, and far slower than a proper algorithm.

The file-based table even if encoded in 4-bit BCD is still massive and at least 6M which is impossible.

Fixed point to decimal can be done using divide-and-conquer approaches too, by the way, and I think that makes it much higher performance. The total number of divisions is consequently reduced drastically.

Divisions by some massive power of 10 could also be possible, and they can be precomputed to some extent.

# May 12, 2026

## Directory cache

The idea can be very similar, perhaps utilizing an LRU or LFU replacement policy, although the sets can be based on the parent directory of a file after hashing.

The best way to test the effectiveness is to perhaps get OS/90 running and compile open watcom (preferably 1.9) with itself. That involves a LOT of directory lookups.

The sets would have to be very large though. At least 32 entries or so.

The dentchache should, like the disk cache, have some default size. This makes it easier to state how much RAM OS/90 actually requires.

LRU is difficult to implement with high numbers of entries.

# May 15, 2026

## What comes next

- Changes to the build system so that it uses per-module makefiles
- Complete the string library, perform more tests
- Updates to documentation
- Getting the kernel to compile
- Basic scheduler operation

## MM interface

My idea was to use opaque structures to make errors less likely.

```
PgAlloc((Page_count)10, (Page_flags)(PG_RW|PG_U));
```

Or I could use a structure for calling, like in the ATM draw API. That would be less useful.

I could also use macros to make it look different.

```
PgAlloc(NPAGES(10), PFLAGS(PG_RW|PG_U));
```

That is probably better.

## Virtual address space allocation

VAS is less scarce and could be managed using larger chunks.

> Add the commit count to the allocator!

> The difference with VAS is that it must always be contiguous.

> I did come up with a certain "no-aliasing" rule. That means more than one mapping to the same physical address is impossible. This was to allow for taint propagation to work more easily. I should still uphold this.


## Executable format

In practice, dynamic libraries almost always require special support for exporting symbols or they are just object files with some symbols stripped which are not necessary.

On UNIX it is possible to build a DLL easily by simply linking everything into one object, although definitions of the library are generally preserved. The linker usually supports this. ELF has visibility and allows the default visibility to be set so that implementation details can be hidden and whatnot.

However, I do not need to use ELF at all, and most DJGPP binaries do not support it, but instead use the GO32 format.

IDK about that alleged bug I found anymore, because my printf test suite runs after being converted to compliant GNU/C89. Both the macOS and DOS hosted DJGPP versions worked. So it should be good enough.

The DJGPP compiler will be required for anything that needs to produce a valid OS/90 executable, like a driver, program, or library.

The COFF format is very simple and supported by all the common binary releases of DJGPP.

> Use a fixed structure for COFF loading? It shouldn't need that much allocation, on the stack or the heap.

## Converting float

ChatGPT is just yapping about random nonsense at this point, I won't even bother to read it.

Arbitrary-precision integer division can be implemented without worrying about that strength reduction nonsense. In fact, it may not actually need to be bit-bounded if lookup tables are used.

What lookup tables? I doubt that. I haven't seen an implementation that does it, or at least a totally portable one.

Anyway, something with strength reduction CAN be used, but to a fixed degree, not a fully recusive solution.

I just need ChatGPT to tell me what the constant actually LOOK like. They should just be:
```
0xCCCCCCC.... whatever
```
That is what they look like most of the time.

If I perform the optimized div/mod a few times at a limited depth, I can make everything a lot faster, and then downgrade to a generic iterative solution.

4933 digits means I can split it into 4 chunks using 3 div/mod operations.

And by the way, it does not matter what solution I use, so long as the CALLING of the division is minimized and done optimally. I suppose if I avoid the complicated optimization that ChatGPT has been yapping about, a fully recursive solution (not technically that hard) would be essentially for keeping the time bounded.

# May 16, 2026

> Strength reduction would imply the use of a multiplication and subtraction to implement the remainder. This uses extra space.

> Technically, integer conversion can be made faster if it was done through divide and conquer, right? Maybe, because strength-reductions can be made faster. What I already have is an example of this. However, if I try to generalize it to each digit or something, it would probably make everything slower due to cache misses and more difficult branch prediction.

> It depends though. I doubt there exists a number that could I multiply by a decimal number and get something in 8-bit BCD, even for 2 digits.

> This is not a bad idea actually. The compiler can strength-reduce 8-bit divisions to 5 instructions with no branch. But can it be avoided.

Is there a number C such that multiplying it with the number N which is in range [0,99] gives (N mod 10) + N * 256?

This is all probably useless unless I want to have a loopkup table, which is best avoided due to the size of it. If it were to hit cache often, maybe it would be justified, like for extrema, but it isn't that useful, it seems.

## Multi-word division

This can of course be done by a multiplication by the inverse, provided there is enough precision or something.

The idea behind strength reduction is a certain formula.

```
C = ceil( 2^{2w} / d )
```

Okay... but the remainer! It is more expensive than the quotient to generate, because it requires a subtraction.

What? Because of the nature of what I am multiplying by (predictable constants) basically I use a true fixed point format and just multiply the fractional part or something, right?

The space complexity should be O(n log n) if I do something like this, although technically a bit less once the integer can be converted as 64-bit quantities.

> Can the fractional part be multiplied in-place, such that no intermediary space is needed?

So if I do it like this, I may be able to avoid any divisions (such as Knuth's algorithm D) but it may require lookup tables, where the number has a decreasing length.

The idea is to compute the reciprocals for each level of recursion. This requires being careful because 4933 is not even number of digits.

... what? I still have to somehow perform digit extraction.

> Decimal-based approaches do not have to be that slow.

## More important things

I need to proceed with kernel development. printf is suitable for it.

To do this I need to update the makefiles.

Makefiles will handle each module separately and only include the relevant definitions. Environment variables will NOT be used.

## Documentation

I separated the doucmentation into the official documentation and notes which are useful for implementation details.

I have a habit of writing specifications that become outdated immediately. That needs to end _now_. I will work on the memory manager spec.

> The COFF-GO32 format has been selected. That means DJGPP is the official compiler of OS/90.

## Uncommitted memory

One of the problems with some common UNIX-like systems like Linux and FreeBSD is that malloc often does not return null because the kernel constantly gives uncommitted memory that it cannot allocate, which causes the OOM killer to be triggered.

A hard constraint in OS/90 is that this should never happen. There will never be an OOM killer because programs are supposed to check for errors (and back then they often did) and terminate if they are not recoverable.

This makes me wonder if uncommitted memory is necessary as a feature. Having a VAS significantly larger than all virtual memory backing makes sense because we can have stacks that are some massive size and use only as much physical memory as is needed, and never overcommit.

The inherent problem with that is that it can cause a random program to get a stack overflow when it otherwise would not have, which is less predictable.

However, for regular memory allocation UCM does not cause any significant problems because the ability to back up virtual memory can be evaluated by the memory allocator in userspace, for example.

True, and this also requires the use of a critical section which may have to last in both kernel and user mode, which may not be currently possible (it can be done though).

The above problem can be reduced with a minimum commit, and this is basically about the same as not having UCM at all, but better.

Is that critical section stuff true though?

Tasks trying to allocate are blocked until the memory manager is done with a previous operation. The MM can fail an allocation if there is insufficient backing, but this defeats the purpose of UCM.

> I would avoid this for now. Most DPMI programs do not take advantage of this at all.

# May 17, 2026

## Build system continued

I dislike environment variables and I wouldn't use them for this project.

There will be one GCC compiler for the whole project that provides the freestanding and hosted environment, or it isn't hosted at all and uses sysroot flags to function.

There may never be a freestanding compiler for OS/90. People will probably use some dual-purpose DJGPP compiler that can be given the flags to compile for OS/90 or regular DOS, which is convenient for me because any necessary utilities can be compiled as DOS programs and run in regular DOS mode for testing purposes.

Environment variables are not that bad because they are encapsulated inside a build script, and can be directly accessed by makefiles.

> The current makefile code could be incorrect.
> It should use pattern matching, or it may match headers with C files, or match all C files with all objects.

> Consider making a custom build system. For this sort of project it is very important

## Custom build system

First of all, I need to make sure that the build system works as expected. I probably need to use pattern matching correctly. The current method may either have C files depend on respective headers or all objects depending on all sources irrespectively. I do not yet know.

But also, I would like to consider the possibility of a custom build system. If GNU make is too much, I can write my own. It isn't that hard for this sort of project, and has benefits.

The main issue with that is the number of variables that exist. They will probably be in the environment and configurable by each module if necessary.

The other issue is dependency tracking. If I use separate makefiles (which I would like to do) it is impossible to do this except if there is a higher-level makefile.

This isn't really that important though. There are few dependencies in the OS in general, and I will keep it that way.

So I can build everything in order.

```
mk90 bootldr crt-fstd krnl crt-hstd atm desktop -i /Volumes/Image/OS90
```

Drivers may depend on each other but they can always be built separately, and dependency errors can be handled at runtime.

Slackware has no dependency tracking for its package manager, so it probably doesn't matter.

The freestanding C library has to be linked without anything removed, though. The linker by default removes unused sections (or with gc-sections). I will porbably have to link the C library explicitly using the linker script to reference it and include the sections.

## I will NOT

I will not do that. Time spent on the build system is not spent on more important things.

# May 24, 2026

## What comes next

I would like to specify some of the interfaces for MM and other things. The proof of concept WILL have extended memory support. It will also have drivers in the GO32-COFF format.

> Stack usage macro/function?

## Stack usage

A common idiom for faster memory allocation could be to check if there is sufficient stack space before allocation.

This is a feature that could be easily supported, but it is usually a very bad idea to rely on it because allocating too much can risk an overflow if an allocation is followed by a procedure call.

Stack allocations are basically free, but the space is limited and will always be preallocated.

## Memory manager

I have settled on a few points so far:
- No uncommitted memory, but permit it to be supported later
  - While it saves memory, I dislike the non-determinism and the fact that programs can crash without any incident report, or one program can cause another to fail an allocation without a clear cause. As a general rule of thumb, it is better to preallocate everything. Basically no DPMI servers every supported ucomm.
  - It is also slower than just pre-allocating once and succeeding
- Bitmap allocation to physical space and linear scan for virtual.
- TODO: memory detection

### Detection

Currently, no information is given from the bootloader to the kernel. This may need to change.

The physical address of the kernel is one example, although it obviously can be calculated (with really ugly casts).

Another is the size in bytes of this physical region.

I need as many linear regions as possible. The XMS manager is currently required to limit available memory, but this isn't the best idea.

OS/90 is centered around no configuration on the part of the user and just working with all the software a person needs.

The XMS manager already does memory detection using the best available method if it's any good.

So anyways, here is the plan:

- The kernel is loaded into a sufficiently sized region and the base and size of this region is reported to the kernel.
- The kernel makes a list of linear regions by performing direct XMS allocations. This is done repeatedly until nothing remains.
  - Watch out for the reported size being in counts of 1K.
- Create the allocation bitmap with this information.

The allocation bitmap is another issue though. My idea was to allocate it directly after the kernel, along with page tables.

Another bitmap is needed for the page file.

There are different ways to handle virtual memory with a disk drive. One is demand paging, where in its most basic form, the memory is used to cycle data on the disk.

> Use something cache-like? Have some way of doing LRU? Then I can perform real swapping by keeping statistics. This may need something cache-like, and viewing the memory as a form of cache.

Yes, it is possible to literally swap, as in, not use a page file but a swap file, and put data there to free up main memory.

The issue with using demand paging globally is that there is no policy for page replacement. It would be rather suboptimal, and pages that are transparently allocated to be demand pageable would stay that way. Modern OSes do both technically.

The ideal method of swapping would be something like LRU but global to the entire RAM. That means the candidates for eviction are pages that were used a long time ago, because it is less likely on average that they will be used again. However, LRU does not directly apply here because we do have such data anyway.

Because of how slow VAS allocation is, I could probably use this to gather usage information based on the accessed bit.

VAS allocation shouldn't be slow though.

# May 25, 2026

Linear scanning for virtual addresses can work for a time but it is really slow. However, on memory constrained systems, it isn't actually that bad.

## Swapping

Proper swapping, not necessarily demand paging, requires the collection of statistics on what pages are most frequently used to decide which ones to remove from RAM.

Doing this segment-wise is not a good idea for DOS programs because they tend to allocate all their memory in large chunks for more efficient memory management.

As for malloc, it will 100% need to use sparse page allocation, although preallocation can ensure that the heap is SOUND, so that it cannot be corrupted easily without incident. That means all information used to allocate stays off the heap.

malloc will also use buffer break pages for additional error checking.

Back to swapping. For things allocated by malloc segment-wise LFU or something resembling LRU, it would be much better for native OS/90 programs.

This is fine though. Windows 95 actually did not allow DOS programs to allocate all of the extended memory because in the multitasking environment, it would cause immediate thrashing with no recovery until termination (Old New Thing says so).

ARM on Linux implements page replacement using page faults to collect usage data because the processor does not natively have accessed and dirty bits.

These bits are used by page replacement algorithms to select what to evict from memory.

## Swapping is important

DPMI has support for "demand paging" although I am not sure why Ralph Lipe called it that, since it does not necessarily require it. A function called "mark demand paging candidate" and another called "discard page contents" permit some tasks which are not yet possible at the moment.

The idea of discarding pages requires a different method of allocating memory that permit the removal of parts of allocations (the virtual address space would also be released).

This is important for space-saving reasons.

This is why OS/90 originally went for a FAT-like approach for allocating memory. It permits easier reuse of memory blocks (because we can follow recently freed ones, which can even be stored in a buffer and get guaranteed free pages for new allocations) and it also a had a local index so that parts of it could be evicted from memory and then reallocated and then merged back in.

Only 20 bits are needed to address 4GB of space, however, I only need like 1GB or so. This means 18 bits can be used for the address. 6 bits is still not even close to enough if I want 24-bit entries.

Unless I simply don't worry about indexing beyond the first 256K of allocations, which can work.

For 4M of RAM total it takes 2,592 bytes, which is very little.

The only issue with the 3-byte format is that it is somewhat slow, although the entries contain indexes and multiplications by 3 are reduced to additons.

# May 28, 2026

## Debug registers and BDA trapping

Specific memory locations can be trapped in x86. There are up to 4 and they must be naturally aligned.

This could be used to implement switching on the BDA. I have to ensure that it causes no slowdown though.

ChatGPT says it may cause minor slowdown in the form of lost microarchitectural optimizations.

I should probably avoid this anyway.

# June 9, 2026

GCC has the `-M` option which automatically generates makefile header dependencies. Only the preprocessor runs.

I could use `gcc -M *.c` to generate them and evaluate the text. They only match headers with C files.

GCC had __builtin_classify_type and provides it as a target hook for variadic functions. The documents claim that variadic arguments work for pure stack passing with no modification. I cannot use the source code though, because it is GPL.

> Direct block IO accessible to stdio?

# June 10, 2026

## Kernel type aliases

I don't use code completion of any kind (too annoying to set up and breaks on updates) so it would be nice if highlighting was done for such types.

Anything that ends with _t is given a color.

Also, the `_t` suffix is safe if I use capital letters (with some exceptions.). It is only reserved by POSIX but all these types are lower cased.

## I cannot use FreeDOS as a reference

The source code of FreeDOS is probably illegal to use if I BSD license OS/90. I can use the symbol table as a reference (I do not actually need most of it) because that is technically part of its public interface, but the source code cannot inspire een structure definitions.

So I have to wipe out the header containing that stuff.

## Preemption count

I can remove the preeption count check from the interrupt handler entirely by changing the ISR of IRQ#0 to one that handles the preemption-off case. The function should disable interrupts for atomicity.

> Remember to save/restore the ISR

How does this apply to switch actions then?

It could. And the IDT entry can be pre-generated.

This would not be a major improvement though. Except maybe the avoidance of a cache miss. I will consider this.

## MS-DOS image

It may be a better idea to use MS-DOS because it will implement the Windows-specific functionality more accurately. I should not depend on the implementation details of FreeDOS. Both should work though.

I will install some useful software in the VM, like GCC 2.7.2, NASM, and some other utilities (maybe MASM?).


## Build directory

Does there have to be one? I can build directly into the disk image without having to copy anything. I doubt this would be slower.

Something like having sysroot-like directories.

The source tree is intended to be a sysroot. The OS90 directory will look like this:

```
OS90
  BIN
  \-ATM.EXE
  LIB
  |-ATM.DLL
  |-CRT.DLL
  \-CMD.DLL
  SRC
    KRNL
    CRT
  INCLUDE
    STDIO.H
    STDLIB.H
    ...

```

So the target file should be built into a proper prefix, which can be outside the source tree, of course.

This isn't really necessary, though.

## Dependency on the header files

All headers must be included, although each of them are considered system headers.

## Argument length problem

Because of the use of absolute paths and already very long argument lists, there will be many problems with building OS/90 in a DOS environment.

Response files are a simple solution but they require creating a file for that purpose. DJGPP supports it as an extension.

The problem is that it is inconvenient. There should be other ways to pass long command lines on DJGPP.

This isn't actually a big problem. DJGPP has many ways of avoiding the issue when DJGPP programs call each other. It uses a special environment variable to pass the arguments.

A sufficiently-sized environment is important for successful compilation.

On Windows, the argument length is 8191 which is more than enough. Linux can go up to 128K. On macOS it is 1,048,576 which is an entire megabyte.

OS/90 should be able to build on Cygwin environments if it has a DJGPP-based cross compiler.

## Dependency tracking

The rule generated by the -M option is to build the object file.

It is acceptable to add additional dependencies using repeated recipies.

The only requirement is that the path to the object is correct.

# June 11, 2026

The output of the `-M *.c` options is still line based after inclusion. The backslashes are removed. I can still add a proper prefix to each rule, or replace the %.o pattern with `$BLD/%.o`

## Use files?

Invoking the compiler driver is very slow, especially on older computers and toolchains where CPP is a separate program (still is?).

## Assembly file dependencies

The kernel includes other files to build the main file. This was inspired by the FASM source code which does something similar.

It is also possible to assemble the files automatically.

NASM actually has an option for generating make dependencies.

# June 14, 2026

OS/90 should have support for loopback devices, either as ramdisks or disk-backed. This makes it way easier to work with floppy images, which are common in websites like WinWorldPC.

## Disk scheduling

OS/90 will need some basic disk scheduling. Seeking was extremely slow, often much slower than the transfers. For contiguous access, the performance was decent and would range from 4-15 MB/s depending on the CPU and transfer mode (DMA and PIO modes).

Modes are an interesting thing to look into, because they provideenhanced transfer speeds on hardware that supports it. I know for a fact there was an "ATA enhancer" for DOS that would reimplement INT 13H to use ATA's block read function.

Point is, seeking was extremely slow, often much slower than actual reads.

This is why defragmentation was so important back then. Depending on workflows, it could multiply performance.

For that reason, very effective caching is needed, but more importantly, I do need a disk scheduling algorithm.

This will be specific to the underlying disk driver, as it knows better how to schedule such accesses.

I could also consider auto-defragmentation, which is a feature in Windows ReFS. That is mainly for scalability.

Also, it may be a good idea to fully cache the allocation table. Netware used to do this. It is quite large, though.

With a cluster size of 4096, a directory can hold 128 entries with one cluster. I think it is very important to keep the dents compact. This would avoid needing to seek more than necessary. It isn't always feasible, though. If I have thousands of entries, this becomes expensive.

Why not, upon deletion or insertion, swap with the topmost one? There is the risk of seeking, but it keeps everything compact automatically.

> Consider that approach. It will keep the dents compact, but it could make allocation a bit slower.

## Size of cached FAT

In FAT16 the entries are 16-bit. The maximum volume size for clusters of 4096 bytes is specified to contain no more than 65,524 clusters, which ~256M of space available and also a FAT size of 128K.

The issue with the FAT is that it is always at the start of the disk and is frequently seeked to. Caching it is a good idea in general. Read caching (for reliability reasons) makes allocations somewhat faster, even if writes must be done to finalize.

128K is a lot of memory, but computers with 256M of disk space usually have at least 8M of RAM available.

## General events

I should change the events so that they are messages. That is, they won't have a function code but instead a string with the operation specified in text.

Something like:
```
"PNP DOCK"
"FLUSH BUFFERS AND LOCK IO"
"OS90 CALLOUT: FINISHED NON-PNP INIT"
"OS90 CALLOUT: FINISHED BUS DRV INIT"
"OS90 CALLOUT: RESPOND IF BUS DRV"
"PNP REPORT FORCED HARDWARE"
```

It is easier to add and remove things, and it is also in user-readable form. They can even have built-in descriptions and documentation references.

And I can make the header files simpler.

This is already done by objective C so nothing wrong with it.

Handling will work by string comparison, which is fine because the structure used will be a pascal string.

Additionally, there should be a way to store a human-readable interpretation of the return code, which varies between drivers. Some codes will be common, while others will be driver-specific.

> OS/2 was allegedly able to boot different DOS kernels. Maybe I can reconsider the whole VM idea. While it is less efficient, it is guaranteed to always work.

> Yeah but there is state that should be shared, like files and whatnot. I need to use proper instancing, either using my own research or relying on MS-DOS itself (maybe safer, but IDK).

> I would prefer to have an exact size of the instanced information.
> There would simply be no concievable way that it could work with pipes between DOS programs.

# June 15, 2026

Technically, not really. VMs can share memory for things like the SFT (which has to be moved and I'm not sure how). There are also things that really should not be instanced at all.

The ways to do this are either to implement instancing using public documentation or to use the MS-DOS interface, which limits the host DOS possibilities.

# June 16, 2026

To be clear, the makefile has some kind of problem, but the source code is not compiling because my headers are broken. I will be fixing the headers.

## FILE type

DOS supports no more than 256 files, and so will OS/90 because it will use the same interface.

Technically there can be 65536 handles, but they can only map to 256 different actual SFT entries. Compatibility with DOS is an inherent limitation.

Anyway, I believe the handle should hold some of this information, including the 8-bit file handle. Then I can use a statically-limited global array with the other information.

### Line buffering

Line buffering is generally used only for input streams. It means that each new line separator (in our case `\r\n` for DOS compatibility) indicates a stream flush. This is useful for implementing waiting for user input.

### The buffer

OpenBSD (I am allowed to use the sources) defines it to 1024 bytes. DJGPP defines it to 16384 for some reason, likely because of the slowness inherent in transfering data through DOS, although it underperforms with random access as a result.

I do not need more than 256K of buffers if I go with a size of 4096. That means 64 pointers. FILE can reference the index and subindex (local to file) for proper memory management (freeing when no longer needed).

User-supplied buffers are different, though.

The buffer needs other information, though, such as local position, where to write, and other things.

FILE can store the buffering method.

Why would I use this size, though? stdio.h could instead use the cluster size and maintain the seek position as a count of clusters. This requires OS support but not necessarily a full FS driver.

Line buffering isn't that different.

## Cluster-based disk access

This is not necessarily faster, but maybe simpler. The disk cache does not cache clusters, which is something to possibly reconsider, as that eliminates read-ahead benefits.

## Disk caching

Read ahead is extremely important for performance because of how slow random seeking is. I may want to increase the cache unit size and maybe use clusters.

However, there are situations in which reading that many is not necessary, like the end of a file, so slots in the cache can always be partially filled to avoid frequent cluster-sized transfers.

## Interval-based events and Time

Performing a bitwise modulo on the milisecond timestamp allows the scheduler to activate threads at precise power-of-2 intervals. Using a full division would simply be too slow.

I could use this to perform delayed write operation for disks.

There would be a fixed number of slots starting from a feasible starting point, likely from a half-second, which is actually the FAT time resolution.

This would actually make OS/90 partially real time. Interval slots will have a very strong time guarantee, although perfection isn't necessary.

Checking for these events should not be that expensive either.

Time slices are not necessary for this at all, and interval-based dispatching (which can be done on user-mode threads too) can yield using the correct interface for doing so.

## Use `-fbuiltin`?

I have to check compiler support.

Yes, 2.7.2 supports it.

This will cause stdlib functions to be recognized as built-in functions. In general, I do not want them shadowed even in kernel mode, and because there are many freestanding functions used, I do not want to shadow them.

I do not need to worry about explicit builtin invocation for freestanding builds because it makes the headers disorganized.

Specific functions cannot be made builtin, and GCC does not have anything like MSVC's intrinsic selections.

Yes, I confirmed it. GCC does not have a way to do it in the headers like VC++.

I can enable this function for the kernel then with no problems. This makes freestanding compilation safe to use anywhere, although programs should assume a hosted environment in user mode.

So I will use normal definitions.

# June 17, 2026

## Contiguous malloc region array

If I use an array, dynamic or not, to manager the active regions of memory, freeing can use the exchange with top trick so that it's always contiguous.

> I still have to manage page frames correctly, though, and allocations can live in the same page, but it can work. It would possibly make free expensive (unless I store a pointer inside the heap segment itself (can be optional), but it would make malloc fast, and can use better fit).

## malloc - continued

The free/inuse list will be a static array. It can handle a large amount of memory segments with pure preallocation on all target systems. (it could use parallel arrays but I am not sure yet, as this could hurt cache locality for scans).

This array manages the page frames. Allocations >= 4096 will be allocated using the kernel page frame allocator. Smaller allocations can use a pool-based approach using bit scanning.

Using a pool-based approach leaves memory unused, though. And if it does not fit in the segment, it will require page allocation.

I should probably not use strictly page aligned pointers then.

Having pages be partially allocated makes the idea of a free/inuse array quite useless, and different sized pools will be intermixed too.

## Managing sparse pages

I could preallocate heaps but no modern operating system would do this for the kernel.

The pages themselves can be tagged, although I plan to use some of the available bits.

> Why not resize the heap when it gets overrun? So long as there is enough VAS this can work. But the MM needs to handle preallocation of virtual memory, which it currently does not. Consider making something like `open` or `VirtualAlloc` that is variadic and takes complex function codes, so one function performs all tasks.

I suppose just resize the heap within reserved memory.

## Bits for allocation and mapping

The current idea is to use a 32-bit page operation mask, so it can modify only certain page bits.

Allocation can be mapped or unmapped, but they will not be movable for now. I could make them movable to allow for growth.

## malloc - continued 2

The idea is simple enough, but it will have a very heavy cost for freeing memory. malloc() will be essentially free, but teardown will be quite slow for small allocations. That is, unless I risk heap fouling by storing more information.

# June 18, 2026

## malloc

I will make a semi-freestanding version of malloc that can be integrated into kernel and user. It will require a function call for page allocation.

This should be able to run on macOS too and can be portable.

### Making free() faster

I can store an index into the allocation table on the heap so that the region can be freed. This has some nuances.

Freeing invalidates the pointer on the heap for

### Out of heap allocation

Most modern malloc implementations use elements of pools of power-of-two sizes and allocate directly from the operating system for very large allocations. I can use the system allocator for large blocks, but keep in mind that not everything >= 4096 needs to go out of heap.

If I want to allocate 5000 bytes for example, that would require 8192, which is a very large waste. I would not use a purely page-based approach unless the size is at least 8K.

Will this make a difference though? Allocations can still be split into two free ones, using the same exact swap-top method. There will also be null entries.

### Why O(1)?

While it is true that I can find free memory instantly, it does not guarantee a match unless I can somehow ensure that the rightmost block (which is the majority of the memory for most use cases) remains somewhere in the freelist that is predictable (so I always start by iterating on it) or I keep track.

Then it would be true O(1) amortized time.

> How is this better than a linked list if the LL is in separate memory, though? Well, because we have to do the same thing with the LL for allocation reasons.

We are still doing this. But keep in mind that the "inital segment" is not guaranteed a position. We can only swap an arbitrary one with the top.

For freeing we fill in what is freed with the top allocated one.

## Planned changes to printf

I can use bitwise or/shift and and a signed variable to eliminate the gotos and one switch statement.

I will avoid this, actually. printf already works well.

## C library security

I could add an assertion feature so that the C library can be built with assertions that trigger runtime messages. They can be used for common functions like `printf`, `str*`, `mem*`, and more.

OS/90 will be very succeptible to "segmentation faults" because of the single address space.

# June 19, 2026

## The scheduler changes

I should write a note so that I remember to do this. I will use modification of the IDT to handle switches. But there will be a new feature: interval triggered threads. That will require a branch and a lookup table most likely, but does not cause a significant problem.

I will need that for delayed writes to the disk...

Do I really, though? Writing data every 4 seconds does not require extreme precision. A thread with a 1 MS time slice is only guaranteed 1 second intervals between reschedules if the task list is not changed, but if I check the timer ticks themselves, I can get a somewhat inexact interval that becomes less accurate with more tasks.

But all this still requires the cooperation of the idle thread, and I have considered making the scheduler simpler and relying more on yields to distribute time and deliberate halts if I can determine there is nothing left to do except wait for an interrupt.

There will hardly be a concept of the process drawing CPU power and I have very limited metrics to make scheduler decisions, and the 1 MS time slice gives little time to make a correct and accurate decision.

I will be using round robin and 1 MS slices for now.

## Significant identifier characters

It appears that ANSI C only requires 6 of the first characters in an identifier's name to be signficant when external, and 31 for local.

GCC does not seem to care though. It imposes no limit, and is not required to either.

Case sensitivity is also not guaranteed for external characters. This actually explains why so many C functions were defined in this way. Like strlen or memcpy.

OS/90 would never impose such a restriction though.

## Scheduler

No major changes, but the scheduler will instead use modification of the IDT

## What to work on next: FAT or COFF

The FAT driver is technically not an "essential" part but it isn't actually that difficult as far as data structures go, but I have yet to specify a consistent block device interface. I may work on COFF though.

Only the kernel will have a coff loader, but it will be written as a library that is build as a separate object (with references to other functions for open/close/read).

The read call does not need to return a status, because failing to read the correct number of bytes is an error.

### How much information should remain resident?

We will need the ability to delete process memory when it is exceeded. This is a basic feature that the MM must have. Keeping records for the executable may therefore not actually be necessary. DLLs will be resident in memory until explicitly unloaded, and in that case the information about the executable must remain.

Regardless, there should be a structure with information about file offsets, number of symbols, sections, and other things.

GCC has the tendency to emit many sections, such as `.rodata.*`. The linker generally merges these. A static limit of 32 sections should be enough to cover most cases.

> To test correctness, try to load the libc.a merged into one object file and call things using DJGPP. This could also work on 32-bit Linux but not on any common library.

## Pascal strings

Windows NT has this in kernel mode with UNICODE_STRING and similar types. I think there should be pascal strings for any OS/90-specific interface. They are faster and safer.

> The initial block should stay at the end right? It gets "swapped with the one above"...
> Not quite. If one of the free entries is allocated, something needs to fill it, which is generally the top in the list, which then would get replaced with a null, keeping it contiguous.
> The alternative might be to swap the just-allocated free entry with the second-to-last whenever possible (only if possible).
> This allocation will remain the largest for most malloc() calls, so this is optimal and practically instant.

> Swapping with the second to last isn't really a choice I get to make. Really it should be swapping with anything that isn't the last one, so that we keep it at the end no matter what. Next time we free, we can move the top up into the null space and place the recently freed entry.

# June 20, 2026

## Some nuance on swapping

Second to last is again the prefered possibility, it is not something that is chosen, because the size may not be suitable. Otherwise, keeping it at the end would be O(n).

Instead, I should keep track of the "initial block" and check it first. The order of traversal does not matter, and the less fortunate cases are still fast because the memory is sequentially accessed to find a match.

Parallel arrays may not be the best idea though because of the worse cache locality. While unaligned memory is not good, it may be better than having a size array.

The size component cannot really be shrunk that much, unless I put it on the heap, but that would be bad for heap integrity (already at risk if I put backpointers into the segments) and does not help locality either.

Technically a 16-bit value is sufficient to hold the size and even more information because sizes that are too large are deffered to the page allocator. If I use 1-byte sizes (the original idea) and 16-byte boundaries, I can use single bytes with zero being 16 bytes and cover 4096 bytes, which is one page, and then use the page allocator for anything >= 4096.

Most malloc implementations avoid using mmap except for very large blocks and primarily use it for making arenas.

To be clear we know how many free ones exist and we scan their sizes first, so making the sizes very small means the cache locality is massively improved, and allocations are way faster. An 8-bit size can only represent 256 * 16 = 4096 so I would be forced to allocate off-heap using this size.

That would singificantly increase memory usage, unless I increase the AU size to 32 bytes, which has an obvious tradeoff. Incidentally it is a cache line boundary for the 486 and 586+. Then the original plan of 8192 and above going off heap can be used.

However, most allocators only use page frame allocation for extremely large sizes, because it is generally slow and leaves the allocated arenas underutilized. On 32-bit systems the threshold is 512K, which is massive.

OS/90 will allow heaps to resize to a virtual limit and no further.

## Use this method in the page allocator?

The page allocator has essentially no use for "best-fit" or anything like that. I should change it to a "space manager" library.

## Instancing

Is there unsafety that comes from over-instancing?

Some commands require IO and will use state within the DOS data segment. Critical sections are not a concern since OS/90 already makes it one.

For example, chdir or mkdir.

They try to modify state that may or may not be instanced. For chdir, this is correct and safe because the CWD is a local field.

Then there are fields related to free clusters left on the drive and other details.

The issue with that is even with proper synchronization, the data could just be WRONG because the changes are not reproduced across each instance. Such data is global. Changing it in SV86 mode (requires locking BTW). The result is system failure and data loss!

That would actually be worse that under-instancing, which could just cause some select programs to crash each other or something like that.

Knowing what to instance is a challenge but with DOS not being developed I could find the correct information allowing this to easily be done.

The choices are to reverse-engineer it and make it work on any DOS version (that is close enough to the MS-DOS internal data formats) or rely on the MS-DOS interface.

Because PC DOS and most DR DOS versions are closed source it may be difficult know for sure, but I do believe DR DOS could run Windows 95 with modifications that were never published, and probably Windows 3.x in 386 enhanced mode.

I found Caldera OpenDOS source code, maybe I will take a look. It seems written for as86.

DR DOS definetely had instancing support built in. There is of course no open source version, so FreeDOS is the only option for a fully setup.

However, that covers three versions of DOS: FreeDOS, DR-DOS, and MS-DOS, which all support the simpler interface.

I am not sure if I can use DR-DOS source code. It has the Caldera copyright but Caldera has been defunct for many years.

This does not give me the freedom to use the code though. It is called an orphan work because all the companies involved in it are gone, but it still has copyright for 90 years after publication until being public domain.

## Instanting -- continued

There is no reason to do it manually, since DOS knows better what needs to be instanced than I do, and it handles differences between three possible DOS implementations in the most correct way. I am not sure about IBM PC DOS.

# June 21, 2026

OS/90 intends to make DOS programs run better than under actual DOS by allowing programs to get UBMs despite there not being any UMB support. This is planned to use extensions to the memory allocator.

It is also possible to support non-standard memory configurations and allow programs to perhaps 720K or so.

The only issue is the high chance of interference with other important structures.

At most, the VGA controller uses 64K for mode 13h, but it can use anything within the first 128K. This depends on the type of program. Text mode needs B0000-BD7FF or so.

So here is a map:
```
(32K ) A0000-AFFFF  Graphical RAM
(32K ) B0000-B7FFF  Monochrone, free to use
(16K ) B8000-B8FFF  Color text, up to 160x40
(32K ) C0000-C7FFF  VGA BIOS
(160K) C8000-EFFFF  ???
(64K ) F0000-FFFFF  ROM BIOS
```

There can be option ROMs, which are detectable by checking every 2K boundary and performing a checksum. I have documents on this topic, which describe the boot protocol. The PnP BIOS spec defines a superset for the PnP component.

ROMS are aligned at 2K boundaries, generally. This can be used to discover free pages that the allocator can be configured to use.

This means there are 64K bytes given to the program if it uses text mode only.

If there are no additional option ROMs (such as in perhaps a 386 board), 160K of memory can be given to the process for a combined 224K.

Usually it is less than that.

Some people used special programs for this sort of thing to optimize UMB allocation. In my case, I will use it to give the program more conventional memory but transparently.

## Space manager (spacemgr)

malloc and page allocation (more on that later) could use a library instead of the same boilerplate. That means nothing will be malloc-specific.

The library will also be completely portable.

## Documentation cleanup

I will be removing out-of-date documentation and also updating some of it too.

Some of the information is good, so I have been reluctant to remove it.

The reduced usage of notes is concerning. I have many good bits of information in this journal that are easily forgotten.

## ROM scanning

There is a checksum component. Adding all bytes including the header must result in a value of zero. This is sort of slow at bootup.

The count is in 512-byte pages which goes back to the 512 byte bootstrap code from the IBM PC.

PnP and PCI option ROMs add extensions to it but all are based on the origial format, and the 2K boundaries.

OS/90 will need something like dmesg and a log buffer. It will be like on Linux and will output text to the screen. This will be intended for the user.

## Instancing is thread-local

NOT process local. There are not many things that are strictly process local.

Usually on UNIX, threads are basically just copies of the last program but may sometimes share state. In OS/90, they will simply get a different instance.

This begs the question of where the instance data will be stored and what degree of certainty I can have on its size. I will have to write a small program to get this information for MS-DOS first.

MS-DOS may use more than one range, so be aware.

THe prefered interface seems to be `INT 2F AX=1607h BX=0015h`. It also allows patching critical sections, since they are essentially of no use (OS/90 already handles critical sections by terning off preemption within SV86).

It also has patching functionality to turn STDIN into a polling loop (which has has another messaging callout for that purpose).

In practice, this has little use. However, it also raises the question of DOS using internal interfaces, and that includes reading from the keyboard. Perhaps for the critical error handler, which needs to come from CON.

The keyboard BIOS commands are hooked so CON should not be a problem, even if its code is called directly, and echo should not have any problems either, since INT 10H has additional hooks.

The IO functions will be hooked to allow for cleanup of files opened by DOS processes, since threads will share by default.

## JFT and SFT

Handles 0-4 cannot simply be stored in a process ownership array. Do I need a local SFT? After all, the stdio handles are in fact local.

> This is manageable. I can put the local SFT at the start of memory along with the PSP (that was the original idea).

While this would allow for duplication and stdio to work, it does not allow DOS programs to share handles. This is problematic for implementing things like pipes, because the OS needs to be able allow pipes and the SFT may be involved.

The JFT entries are essentially just references and can be replicated between programs, subprograms, and what they communicate with. I would need pipes to work correctly even if the filesystem remains unhooked.

Does the SFT therefore need to represent pipes as well?

I could find another way. Perhaps a special pseudo-chardev can be created to allow for pipes to be implemented.

I should be more specific. Let's say the output handle is directed to a pipe's input descriptor.

> Header for variadics is wrong. The "want" system doesn't work correctly
> if the header is included later, since the other definitions will be removed by the include guard. It is better to do the size_t/ptrdiff_t method.

I changed it.

A comment says that problems can occur if a different JFT is used to open a file. This seems... unlikely. DOS supports opening the same file more than once and will probably give identical handles, although this is of course not specified anywhere.

For some reason RBIL says one of the SFT bits indicates a named pipe, but I need to support anonymous ones, and the API was never standardized. I know for a fact DOS never had proper pipes (they can be emulated though).

I could trick DOS into thinking it is a character device, but give each different names so that they respond correctly. Those names can be "$P9999" or something like that.

I would have to somehow initialize the SFT entry properly, and I do not know a reliable way to do that. DOS has changed the SFT format on numerous occasions.

By default, DOS opens character devices already in the SFT. Creating new ones requires changing the driver chain to install a stub and adding the SFT entry.

I can copy the existing stdin file and change the driver pointer then. This would be replicated.

# June 22, 2026

So programs will not be able to share file handles. They can of course open the same file, which is good enough.

DOS has file sharing and locking. This may involve pipes then, which adds additional synchronization properties.

BTW the pipe actually does need two files in the SFT. That way force duplication can allow them to chain.

## Instance data size

Under FreeDOS, the instanced data is massive. It is 6,584 bytes. MS-DOS probably uses multiple fields for a smaller size.

## Critical sections

DOS will make heavy use of critical sections, so I see little reason to allow preemption in SV86 mode.

They can be patched out using offset -11 of the SDA. Usually they all are 0D0Ch.

## MCB chain

The MCB chain should be preserved inside the non-changing part. The only component that changes and is implicitly "instanced" is last one, which needs to point to the remaining MCB chain by containing the correct size (and owner) information.

The MCB can extend into the UMA, where discontinuities are handled by inserting memory. I am not sure if MEM.EXE could handle such a thing. DOS should, though.

## The HMA

Currently the entire HMA is reserved. It is ring 3 which is potentially dangerous but necessary to direct V86 code there (was that the plan?). It also contains the startup page tables.

Reusing it isn't really feasible unless I regenerate the page tables or move them somewhere else and change the bootloader.

Or an MCB can be used to skip the in use sections.

This would be part of the TUMB system.

A minimal DOS configuration with 600K of memory (still possible) will have 224K+600K for a total of 824K for all DOS programs if the user choses.  Only about 16K of the HMA will be used so that gets us to 872K of memory.

I am not sure if the MCB should be used at for TUMB. Partial hooking with fallback to DOS is a good idea.

## Safely accessing the filesystem

DOS uses caches which may interfere with a 32-bit driver, even if properly synchronized.

Because DOS is theoretically allowed to access the disk with its own internal interface, I have to do something.

If that means creating a fake IFS driver, then so be it.

Or a more simple solution is to create a fake device driver and force flushing of all protected mode caches.

The DPB is also instanced information and is done per-process.

What? No. There is a CWD structure and a 64-byte path within the DPB. There is a difference. DOS using these structures and possibly not instancing the DPB's path string is concerning.

It seems DOS has a CWD which supports UNC paths and includes the drive letter. This has to be instanced.

Then there is the DPB which has to be partially instanced out of necessity.

It should work by default, but I want to make sure there are no issues when I implement a filesystem driver.

## FAT Driver and sharing with DOS

The structures used for directories and files should be considered essentially opaque and DOS will be expected to declare the correct instanced fields.

Changing directory or opening one can be hooked but we still have to call DOS to update its internal data. Upon things like INT 13H it is necessary to flush basically all PM caches so tht coherency is maintained.

The SFT will also be fully used. Seeking, truncating, everything must end up changing the internal data.

Seeking, maybe. Truncation is a separate problem because it modifies both the SFT and the disk structures.

Nothing stops DOS from making disk requests. If it does so, preemption is turned on again and a PM handler can convert it to an OS/90 blockdev command.

That raises a question about SV86 though. Multiple threads can enter the kernel. Sometimes the kernel calls DOS or it redirects to it, and DOS can also call out of SV86 mode and reenable preemption. Is it sound?

> Once a proper disk driver is loaded, we can convert and handle INT 13H requests. But once a FS driver is active, does DOS even need to know there is a drive C: at all? If I used a more complete virtualization method (not ruling it out BTW) I could have it boot from a tiny ramdisk in drive X: or something. Then FS calls are just handled in PM and who cares anymore what DOS wants to do? If not though, we call the DOS that booted the system since it knows better how to access the disk.
> I think the OS/2 compatibility box had the ability to boot other kernels, so consider it, I guess.

Yes, OS/2 Warp had a full VDM. It was an ambitious operating system for its time, even if I hate the fact it was layered model slop. The point of OS/2 was to totally replace DOS.

OS/2 had these features since 2.0 which came out in 1993 and exceeded the NTVDM. It is not ideal for OS/90 to not have a feature of its (technically) namesake so many years after.

I should reiterate that OS/2 was really ahead of its time, and matched the capability of NT while requiring a fraction of the computing power. This is despite my dislike of its APIs and architecture.

## The VDM concept

OS/90 will rely on DOS to perform many tasks when drivers are not available in protected mode. There will be support for legacy DOS drivers (more on that later though).

However, if I control the high level interfaces and ensure that DOS is fully replicated in the emulated environment, DOS need not care about the existence of a C drive and the clusters and MBR and other stuff, only that if a change drive is issued it can "go to it" or something.

Internal structures? Irrelevant, because to DOS it is as if it never happened, because the call is intercepted.

This still has little to do with the VDM concept itself, though. In fact, it may not even be the best idea.

IFS could instead be used to ensure that the real filesystem driver is called or at least the kernel can intercept filesystem requests.

IFS was never part of DOS though. The only feasible method is to use the network redirector, which I have very limited knowledge of.

OS/2 2.0 required 4M of RAM while Windows 3.1 needed 3. So when Windows 95 advertised 4M as a requirement basically everyone had at least that much. Win95 performed much better on a Pentium though.

## Memory requirements

I am aiming for 2M, which is less than WfW 3.11 and it should be less anyway. If I use a VDM method, more memory will be used, somewhere around 24-32K more per process, which makes it harder to designate DOS as the sole userspace of OS/90. A more lightweight concept of a process/program may need to exist based on threads.

## Back to VDM concept

The idea of passing calls to DOS is made complicated by the fact that it would necessitate address space manipulation and may not work very well, and I have not researched the possible points of failure.

INT 10H and INT 13H may work but using the bootstrap DOS is complicated. It would require specific calls to have their parameters translated somehow and the address space would have to change.

It worked well for OS/2 because it was a complete replacement for DOS that only provided it as an emulated environment. Its native interface had nothing to do with it, and they even tried to make a protected mode BIOS just to eliminate real mode as a system component.

The alternative may be to use DOS only for boot services and completely ditch it once done, like with UEFI. There is nothing wrong with this idea. It wasn't what I originally wanted, but multitasking DOS is very hard.

There is not much room for innovation in system software. Basically everything has been tried and done before. It is truly the most done-to-death area of software development.

I got into this because it looked "impressive" for someone to claim such an experience and I wanted to follow in the footsteps of Terry A. Davis and others.

I am not stopping though.

Anyway, I could always ditch DOS entirely and make OS/90 only use it for basic boot services. To be perfectly correct, that was the original idea. In fact, I did not even want to make it DOS compatible at first.

The idea of using it after the DOS subsystem exists is impossible without doing it manually for whatever feature I want redirected, such as INT 13H or something.

While DOS VMs would have an inherently high memory use resulting from full-OS emulation, the original DOS can essentially have its buffers flushed and then be wiped out completely.

And yes, this means 16-bit driver support would no longer exist except maybe through arbitration at the per-VM level so that it can access the right hardware, allowing games and programs that need the sound and network to function.

I would also need to emulate things like the PIC, IRQ masks, and more.

## Current directory

Okay, but does it matter if I hook things that change it? DOS doesn't need to care about it. Disk-local directories maybe matter, but why some theoretical global CDS?

It does not matter what DOS "thinks" because I decide what to pass to it.

This is a special case, since I doubt that DOS would ever change a directory on its own.

## More on VDM model

I would need the ability to give an IRQ to the process, either a real one or a totally fake one (sent by hardware or driver respectively).

I do not know if x86 even allows ring-3 to handle an IRQ. The IRET instruction poses a problem (although it can be emulated to prevent a crash).

ChatGPT says no, but I will read the manual.

Normally interrupts do not go to higher rings than the current one.

They do not. The 80386 manual explicitly says "The CPU does not permit an interrupt to transfer control to a procedure in a segment of lesser privilege"

I can "redirect" the interrupt by other means. So long as the ISR is in the correct memory, it can be jumped to with one iret, but I have to save

## Why do this?

Win386 and low-level DOS multitaskers were essentially just incremental stopgap measures. OS/2, while not my prefered system design, should have become the standard desktop operating system, because it was technically superior, was more stable, and had more features. Warp 4 even included multi-processor support, something that even OS/90 could support if I want to.

## Decision

Yes. I am tired of stalling because I have to read obscure documentation and endlessly theorize about it. The VDM model will have essentially no impact on the user experience and will lead to a cleaner and more scalable design.

Surprisingly little changes. The scheduler will remain the same.

## "Scheduler"

I should rename "centcom" for "central command" to "dispatch" because the meaning is clearer.

## DOS emulation

The DOS kernel will be booted in the VDM now, which simplifies a number of things, but it also introduces new challenges while other things are the same.

DPMI will have to be implemented in the kernel because it is responsible for switching between PM/RM.

SV86 as it exists now will probably cease to exist.

Then there is interrupt reflection. It will be active during boot services.

# June 23, 2026

Now I can design the OS I always wanted to.

OS/90 will need native system calls because it will probably not be able to rely on DOS anymore. DOS will work as a "personality" of the OS and can share the filesystem, but nothing more.

I can still use DPMI to perform module loading and other system calls to spawn threads for native programs.

The use of boot services permits the total removal of DOS at the boot stage and potentially using UEFI instead, although 32-bit computers almost never used it. GRUB could even be utilized as well.

OS/90 would no longer be "DOS" anymore but an operating system of its own with PM driver support.

Drivers will not change much and will work essentially in the same way as before. Mainboard bus drivers repond to initialization first, enumerate devices, and report forced hardware if detected.

Some drivers can be in PnP or non-PnP mode and this can actually be dynamically determined. For example, parallel and serial ports that are mounted to ISA PnP or PCI, although they generally exist as built-in devices.

## Role of DOS and possible SysVM

A system VM can exist but with multithreading. It would not have instancing (although it would technically be possible). This VM can run with elevated privileges and provide hardware support to native programs. However, this creates problems when trying to use such services in other VMs. Network drivers could exist in such a VM but it would disappear when using another VM.

The OS/90 VDM design will allow for low-level drivers with direct hardware access options or arbitration controlled by a PM virtual device driver.

IRQs that go to real mode for the process may actually use the same code that I wrote about 2 years ago.

The SysVM can exist so that threads running in it can use DOS drivers. Perhaps the network (packet driver), NetBIOS, printer driver, and other things. DOS drivers exist for thousands of hardware models.

The actual DOS that it runs, however, is probably not to be used generally. Running subprocesses for instance could not possibly be done outside the main thread because of the stack-like method by which tasks run.

The only purpose of DOS in the OS/90 SysVM will be like that of DOS in Windows 98 and more so ME: the loader of legacy drivers.

IRQs can be fully emulated, by physical (that is, the actual IRQ is directed to the process).

Can I perhaps consider a Windows NT-like object model? I would go much further than that though, and probably add methods too. It could also use symbolic links. The UI could also be tied to it and perhaps support using the library in user mode without mode switches if possible. These would be nodes and not folders/files.

There are costs to abstraction, and situations where it becomes counterproductive. There are less extreme solutions, but they must be built naturally.

Regardless, OS/90 needs to emphasize the user and give them maximum clarity on the inner functioning of the computer. Memory usage, hardware resources, and more. However, each module should define it in the way that best represents the information rather than using one strict hierarchy.

OS/90 will have a resource manager that allows drivers and programs to own hardware resources like DMA channels (DMA would have to be fully emulated by the way since there is no natural way to share it), IRQs (program-owned, driver-owned, and simulated)

## Executable format

It will remain the GO32 COFF format because it is simple and supported by DJGPP.

Loading is always the first thing done before running anything in the executable, and that requires maintaining the segment table and the relations of each section. Once they are no longer needed, they can be eliminated, but there has to be some kind of "handle" the the executable that was loaded with references to each part.

COFF really isn't that complicated though. It also has things like line numbers but I don't use line-based debugging at all.

Executables have relocations but never have symbols. At least within DJGPP, but in OS/90, this will not be the case. The executable usually has an AOUT header and only the linker can produce it.

The AOUT header isn't that useful though. It only contains an entry point and some redundant information. A reserved symbol can be used for the entry point, like `_start` and can have limited visibility.

# June 24, 2026

The point is that a the COFF format has to be the object format and only export the relevant symbols. The strip command can be used to finalize it, but I would need to provide a list of symbols to keep.

COFF unfortunately has no symbol visibility, so I cannot handle this in source code. I could instead use export tables and require a hidden one for the `start` function (part of crt0).

I can use reserved namespaces for visibility but I want the whole process to be frictionless.

I could do this:
```
void* malloc(size_t) __asm__("$malloc");
```

On UNIX, DLLs are just object files. On Windows they are more complex and there are export tables with listings of the functions that are made public, while the linker presumably removes the rest.

I think this solution works. Code that implements DLLs requires the use of non-portable features or assumptions. On Windows DLL is an output target of the linker at times distinct from the inputs. On UNIX, it is a simple object file.

So on such systems, they are just defined normally? On UNIX it took a lost time before visability was utilized.

Actually Windows uses `__declspec(dllexport)`.

> pipes, but hook the con driver as several separate ones

This should not be a major problem. For the system libraries, it is acceptable.

## Symbol names

It can be any of `@$~%`. I believe GNU headers do such a thing.

They do. It has __REDIRECT_NTH which may possibly turn it into an `__asm__` expression.

This doesn't work though. Making a prototype without the header will always lead to linker errors, which is not allowed by the standard.

The best solution is to use a segment for symbol exports and strip the proper COFF symbol table entirely.

Importing would use the actual symbol table, and the module loader will import them from the DLL import list.

## Symbol Interposition?

On UNIX it is possible to override symbols depending on what was loaded first, so something like malloc can be overridden by a different implementation.

I will probably avoid this though.

## Export table and the C library

Using the literal names in the C library is done by musl libc but it is because the executable format supports doing that and the ABI is stable. Our ABI also is stable.

However, the executable format does not support native dynamic linking and visibility, while the MS DLL and ELF both do (using declspec and attributes, respectively).

So there is no reason to name the functions what they actually are and inhibit easy testing on the host target.

```
os90_printf(const char* __restrict __fmt, ...);

__xpsym(os90_printf, printf);
```

Static functions can be used to define anything in the standard, and glibc makes use of such things all the time.

For instance:
```
__extern_inline int
__NTH (atoi (const char *__nptr))
{
  return (int) strtol (__nptr, (char **) NULL, 10);
}
```

Extern inline means it can call the function with that name. This pattern would work here too, because `os90_printf` and `os90_malloc` would be removed from the file and the names `_printf` and `_malloc` exposed.

Therefore, it is a good idea to think of OS/90 as having modules rather than executables and DLLs, just like in Win16. The only difference is the lifetime of some components, such as the symbol table and relocations that are only used once. Sections remain because they may need proper cleanup, or users may want to explicitly discard sections from memory (technically dangerous, but necessary for removing init code).

Removing init code was very common back then and costed very little on startup.

So anyway, I know what to do with the library. This will make it much easier to have test cases embedded in source code.

## Module Loader

The COFF file has a virtual address space. Symbols defined in the module use such an address in their symbol value, which is relative to where the executable was ultimately loaded.

Every module will have a base LMA and one contiguous memory allocation must manage this entire space - most likely, or some manner of gap page would have to be introduced (unlikely).

Loading the symbols will not be very fast. I have considered using a public symbol namespace for all programs, but this makes it impossible to use a debug or hardened version of the C library.

Hardening is something I am considering.

Checks would include:
- User-level assertions and internal bug checks
- memcpy destinations don't overlap
- Runtime buffer overflow checks, knowing the size of a memory allocation.
- Null pointer checks
- Correct pointer alignment (more on that)

alignof can be done like this:
```
#define alignof(T) offsetof(struct{char _; T x;}, x)
```

However, defining the structure inline is UB per the standard, so it would require a different method.

Actually, GCC 2.7.2 has `__alignof__` which works correctly for types and variables. There are some hacky methods but they aren't necessary for GCC.

GCC will probably be the only compiler supported, along with SysV compliant C compilers such as those of Oracle or IBM.

Debug and hardened are different profiles, although debug would probably have hardening to catch bugs in the client and the library.

To the user it can be:
```
STDC.DLL
HDNC.DLL
DEBC.DLL
```
> Export strings can be padded by adding twice the alignment count, as usual. By that I mean concatenating spaces or zeroes.

# June 25, 2026

I am currently working on the module loader.

It will need synchronization and a table of modules that must also contain a reference count for preventing circular imports.

Currently they store a file descriptor, but I do not want to keep the file open if the needed data is already in memory.

Module names can use one namespace, as the often do in other systems, no more than 8 characters as usual for fat (otherwise it would truncate). It may need a way of telling apart an EXE from a DLL.

# June 26, 2026

## OS/90 heap

Allocating off-heap is okay so long as the starting heap size is relatively small. It should act as a "small bin" while the OS page allocator is the large bin.

The page allocator won't be that slow and will use a very similar allocation method.

A typical program can use perhaps 16K of heap space and grow up to a maximum. This is what the Java VM does. It reserves a maximum address space but it doesn't use all of it at once.


The kernel will also have a growing heap, but it will probably contain locked pages for simplified IRQ safety.

## Space manager

Reusing the same library to allocate virtual, physical, and heap memory is quite interesting. I should get it done soon, though.

Bytes CAN be used for the sizes now, because the initial heap will be intentionally small to justify the cost of allocating off-heap pages.

Knowing if the pointer is on-heap or off-heap may use a thread-local variable if I decide to add thread-based arenas, but then I have to decide their maximum allocation.

It probably requires tagging the page table entry.

8-bit sizes allow reserving 1M to an allocation, but this is still insufficient. I will have to use 16-bit sizes except for the heap manager, and have 4 functions for both.

I really do want the cache locality that comes with 8-bit size counts. It allows for finding free space quicker. However, it isn't optimal when the user has 32M of RAM (technically not that bad? Still can do better for little cost.).

Virtual addresses will probably use a best fit approach, or perhaps best of n/4 fits. The VAS is still quite scarce because allocations must be contiguous. It will usually be no more than RAM + swap.

Swap space will also be contiguous because seeking is extremely slow and use a best fit for mimimum storage use.

## No coalescing AT ALL???

It is possible to coalesce memory blocks, but it is only necessary if running out. It can be added as an extension to the space manager.

That requires knowing where allocations are located in relation to each other so that spaces can be combined, or in other words a linked list.

Alternatively, I could instead rely on handles and use spacemgr as the backend. That was the original idea. The only issue with it is that I have to maintain lock counts, and that would require another array (probably of bytes).

Handles are usually superior to pointers and provide more opportunities to catch memory errors.

Having MM structures on the heap is something that I want to avoid for integrity reasons. There are still many errors that can occur without incident with heap structures exposed, so an alternative solution could be to place LL structures inside the list itself, with the links of course being indices.

The link is just an index and doesn't point to memory. Using perhaps a 16-bit link size has the effect of limiting the allocator to 65536 allocations of any size. The sizes can be stored separately to faster searches, or course.

Coalescing is a bit complicated but uses similar principles.

So the structure is basically 8 bytes because it also needs a reference and alignment.

This makes "swapping" slower and uses more cache, but makes better use of free memory, and still has the same theoretical advantages without risking heap integrity.

## Handle allocator

Handles can make better use of bit tags. It can contain type information and other things. Unlocked memory can be copied to a write-protected secondary heap with the bytes left in the writeable region turned into shadow bytes to catch memory corruption.

Another idea I had was to to use a CRC and check if the memory was changed unexpectedly while it was unlocked.

## Other ideas: multiple address spaces

Switching between address spaces would require updating the PDE in most cases except for threads which are exclusively in the kernel.

The amount of space allotted to the process should be something reasonable, like the size of RAM+swap.

Better memory protection is gained from doing this, but some things like the DLLs are not secured (this is fine). It also does make task switching slower and it is harder to maintain 1MS switch speed if I have to perform up to 16 DWORD transfers for a 32M address space. Computers with high amounts of RAM may need too many transfers and slow everything down.

The alternative is keeping an entire page directory for each process, but this adds massively to the already large overhead of every process.

If I do that, I have to change kernel stacks and register dumps to use a procedure and index, which is technically slower (not by much? Costs one cache miss, probably).

Still does not fix the problem, though, except for allowing larger stacks in the kernel, or optionally smaller and more lightweight ones. I certainly have to use copying, although it obviously depends on how much the process needs, and isn't always slow.

I actually do need to perform all the transfers even if not all are copied, because leftovers from previous tasks would still be visible.

There is another advantage to multiple address spaces, although at that point I might as well give each process a PD, and it is that I can add PAE support and allow for even more memory, although it is slightly useless on 32-bit processors.

### Conclusion

No, because it slows down multitasking too much and is time-consuming to implement. Only DOS memory needs to multitask.

## More flexible stack sizes

This is a feature and it comes with a tradeoff. The advantage is that threads are a more lightweight concept. If I want a thread to do nothing but poll for a hardware event and then yield, I don't need to give it much stack space. 3-4K will probably be standard, but a thread running one function in a loop or just waiting for an event to call some flat procedure shouldn't take 4K of memory for a long period of time.

One page here, one page there, eventually we end up using way too much and it adds up quickly. Running full DOS VMs that boot up the kernel and drivers is much more resource-intensive than what I had before.

Another advantage is being able to compress a thread ID to 16 bits, which allows the memory manager to perform cleanup with minimal space.

### Conclusion

I will be changing the scheduler to operate like this. The space savings are worth it and in accordance with my principle of not paying for what I don't need.

The cost is quite minimal, really. Setting the ESP0 of the TSS will happen anyway.

## Overview of changes this week

- VDM-based multitasking with more controlled access to devices and BIOS
- Flexible stack sizes
- Space-saving changes to the allocation concept
- Message-based driver communications

## Implementation of threads

The FPU context can be handled more appropriately without reducing stack space. The context is 108 bytes while the general registers are 80. It will use lazy load/store.

The FPU is actually very complicated because there can be a 287 instead of a 387. The Deskpro 386 is a known example of this because the 387 wasn't available to the market at the time, so it supported the 287 as well.

There is a control register that can be modified, I think called EM, which indicates if the FPU should be caught by the OS or not.

I should probably require the presence of an FPU, at least a 287. C programs expect to be able to use them, and I really do not have the time to develop the emulator for it, at least not with high standards of accuracy in results.

Most threads do not actually use the FPU at all. I do not need that many FPU contexts.

> The current task can be written using self-modifying code into the task switching code.

# June 27, 2026

## Self-modifying code

This would actually reduce the cost of getting the address of the current task slightly, because it would avoid having to load a non-temporal variable and gets it directly into the icache (separate in Pentium and above, which is even better).

## What will happen next

The kernel will basically be rewritten with existing code used as a reference. main.c will have major issues with GCC 2.7.2 compatibility due to the extensions it currently uses. Although I have said that I am "proud" of it, that is still very hard to read code and would look better in assembly.

I would rewrite in assembly, and use hardcoded offsets for the critical data structures.

Second of all, the scheduler and V86 stuff needs to be re-evaluated. Sending IRQs to real mode is actually no longer possible because we lose the MMU, and I have to handle IRQs in virtual 8086 mode like in old days. Until I can theorize how that will work, I cannot do such a rewrite at the moment. Hopefully, there will be zero BIOS interrupt handlers used, but they should work too (BIOS is always mapped in memory and functional).

## Redirecting interrupts

My interrupt redirecting code is no longer functional because it switched to actual real mode, and neither is by SV86 code, because SV86 effectively doesn't exist anymore. There is no such thing as calling an INT 21H function from the kernel, because OS/90 isn't DOS anymore. Once it terminates boot services, DOS can only be virtualized. Past that point, functional drivers are expected for the filesystem and maybe the disk if we don't use INT 13H (we won't, anyway).

However, there could concievably be times in which we want the VM to change control flow and implement an interface with existing functionality that it already has provided through the OS running inside it (could be XENIX, MINIX, ELKS, or DOS).

Access to the filesystem is complicated for non-DOS operating systems, and this may necessitate special support for each, but this isn't too important.

### Redirecting IRQs

I got the idea to send physical IRQs to tasks. The difficulty is doing this with V86 mode, because switching to real mode negates the MMU and cannot work alongside real mode drivers.

It depends on how ISRs work. An ISR can in theory switch to any thread it wants to. Linux has sched() or something like this to decide the next thread to run. The interrupt is able to do this, and a normal thread also can do the same by invoking a task switch procedure. The plan for yield was originally to call the ISR directly and pre-decrement the timestamp. Time is another issue I have to manage (and the RTC).

Updating an uptime counter is fine. It can be used for various purposes.

But anyway, can switching tasks be a procedure like in other kernels? It may be necessary to allow IRQs to change control flow within a VM.

### `sched()`-like method of switching

1MS time resolution is very high for an old processor, so complex context switching needs to be approached carefully. I have outlined some ideas for making it very fast. However, the switching is not the part that take the most time, but the interrupt itself.

An interrupt is 99 clocks for more privilege and in PM, and 119 clocks for V86 to PM ring zero.

Hardware task switching is also extremely slow and take about 300 clocks just for the switch operation itself. For some reason Linux used it in 0.1, and wrote registers into a field in memory and "switched" to it.

To optimize it maximally, I should modify the IDT so that whether it calls a procedure to help perform it or not. It should only perform what is necessary for the switch.

However, the switch operation can be called at any point, technically. Including an arbitrary ISR which could be used to activate a thread that is immediately ready to service an event while having the advantages of T2 mode.

The only issue is reentrancy. The task shouldn't be switched to while it is itself running. I suppose the "thread table" should use "swapping" to prevent this. Or I could reserve such threads specifically for interrupt handling.

## Schedule - continued

None of that is technically necessary, because V86 mode can still be considered T0. However, being able to handle an interrupt with a task switch is very flexible. Linux added this to the real time variant.

How does it work under DPMI though?

SS0:ESP0 is used to determine the new handler in protected mode. Sending anything directly is basically impossible. The stack used to service interrupts is not provided by the client.

In real mode, however, it may be.

Even if I use threaded ISRs, they would have to presumably switch the thread into kernel mode and jump to it.

No... I can change control flow and have it execute as expected, and handle IRET.

Yes, but I need to ensure there is a locked protected mode stack for safety reasons. It still isn't perfect though, since the atomic context can cause a crash when it accesses paged memory. I could have methods of recovering, however.

I can use a threaded ISR but before switching, change the control flow. Memory under 1M will always be locked, but it won't be in a non-preemptible context then.

All I have to do is reserve a protected mode stack that is safe to access within the ISR that switches to the thread that needs to handle it. This is different between user and kernel.

# June 28, 2026

IRQs will now be threaded, but this is not a strict requirement, only an optional feature, except when the IRQ is handled by user mode.

This needs to work in kernel and user mode.

So an IRQ can be:
- Regular atomic T0 context
- Dispatch to ring 0
- Dispatch to user

Instead of modifying the IDT, I will instead modify a variable that decides how to switch to the next task. When we do switch, it will then be updated. If I can, I may want to put it in the modrm fields of a NOP sequence just to avoid the cache penalty. Missing cache can completely ruin fast thread switches.

I determined earlier that 300 clocks is an acceptable cost, but it will be about that much just for the interrupt. It could reach 400,000 clocks.

The slowness of the actual switch is partially incurred by the inevitable IRET instruction. Going to a lower ring from PM is 83 clocks for PM ring 3 and for some reason only 60 clocks for V86 mode.

IRET is avoided in some of the transitions, and even then, isn't that slow.

I should consider a 2MS timer resolution then. Alternatively it can be configurable. However, it was typically very hight back then.

If switching took 300 clocks with 1MS frequency, the percentage of wasted time is ~2%. I would prefer to avoid this. Reduced frequency does not cause problems because OS/90 will have threads that either put themselves on a blocked list (to avoid schedling them entirely until further notice) or yield to another one.

BTW the time used to switch is important but for timing purposes, it causes no real issues. Consider for example when I want to handle an event that is millions of years in the future, then those microseconds add up and could cause a skew by days.

No... the scheduler pretending that 1% of the time spent handling IRQ#0 doesn't matter would cause skews much sooner than that. If I wanted to do only one thing for one entire day, then 864 seconds are actually spent on down time, which amounts to 14.4 minutes.

The RTC is probably better suited for this kind of thing, although it only has seconds resolution. It does have alarms and interrupt signalling, which is probably something I should consider using separately for things like cache flushing instead of forcing the scheduler to use it.

## Simulating interrupts

One of the things the kernel must be able to do is call interrupts in the VM from protected mode ring 0. SV86 will still technically exist, but it will not work the same way, and is totally local to the VM.

Perhaps I hook onto a driver and that driver needs INT calls to handle a request. How should that happen?

The algorithm is somewhat the same conceptually, but it will probably require some thread-local state to coordinate the transitions instead, since it no longer uses global resources and the preempt-off sections.

This is necessary to direct initialization. VM startup requires a kernel thread to enter user mode and then return from it directly.

The current layout of the context is that user is always in the trap frame (starting area of the stack) where registers are saved before calling a higher level exception or INT entry point.

I can save a restore point like setjmp but thread local, and have a variable for the currently handled INT vector.

Yes, it would basically allow EnterV86 to exist but locally. In fact, I already do this using a register save area, but most of the registers are destroyed (because it is safe to do so).

Other than that, transitions within the same thread are essentially unchanged.

Hooking will also exist, and will be global as well (which is sufficient for localization).

## The registers structure

Unions are very underspecified in C89 and what I already have will invoke UB in many cases. I know it was never really a problem, but it is technically UB.

Not really. If the fields do not overlap in memory, then yes. Like if I zero out EAX and then fill AH with a function code.

GCC and clang support type pruning as an extension because a lot of code expects it, but I am not sure there is documentation indicating this.

Technically it is not UB, but it is unspecified. However, the possiblilities are not enumerated so it could be thought of as UB.

Regardless, compiler support for type pruning makes it implementation specific and based on simply reinterpreting the bits as is normal.

Anyway, I will remove it because it makes the code look worse and it does not harm to remove it. Just shift 12 and cast to byte (actually already done in register xL).

It takes away from the definition of a literal context, so yes, I will change it.

## The setjmp approach

I only need the ABI-mandated register saves to do it. The rest can be clobbered.

That means EBX, ESI, EDI, EBP, ESP, and there is also ESP0 which needs to be properly set for restoration. As in, set to where I will want to continue.

If an IRQ or switch occurs it will save the current ESP0 and switch to a new one, so no problem.

This stuff is not that hard to develop, actually, since it involves very little conditional logic, iteration, memory safety, or anything else that usually goes wrong. And if there is, I can always find the exact line, which is actually an interesting benefit of assembly language.

So main.c has to go and then be rewritten in assembly and use specific offsets, and more portable alignment directives.

### Rememebering what was serviced?

No need, the context switched to does. This was from an earlier idea.

## Exception handling

Essentially unchanged. 20 of them are supported currently.

## Dispatching

INT has to be simulated in the event of exceptions. If an INT is found in the instruction stream for anything lower than 20h, disambiguation occurs.

## Really replace `main.c`?

It is probably a bad idea to remove functional code, especially on what is effectively a rewrite.

## Space manager status

Coallescing is useful for page allocation because it still reduces the number of iterations. It can occur with the previous and next block, meaning that fragmenting free areas is no longer a concern.

It is not AS useful, but it does make it faster.

An 8-byte structure with 16-bit indexes will be used, along with 16-bit descriptors.

> Remember that dummy ports (for delays) need to either be reserved or

Still does not work, though. 18-bit indices only allows 4M or 8M heap size depending on AUs being 16 or 32 bytes. Ideally it should be a cache line.

This is fine, though. The header will be the library, and it can (and should) be configured to work properly.

What???? The indices are only a limitation on the number of total allocations, not the addressing space. Why am I forgetting this stuff? There will be an actual pointer component, however. The entry is 8-byte.

I could make the next/prev indices larger (I probably should anyway) because 32 bits are not needed. There can also be an option for auxillary bits for thread ID.

The TID doesn't have to be that big, because OS/90 won't run that many tasks. I doubt it will ever run more than 500 if they all get 2MS time slices.

# June 29, 2026

## Disk cache - Use B-trees?

I can preallocate the structures for it, and also use the B+ tree because it keeps the leaves at the bottom only. It would simulate a fully-associative cache and eliminate contention. The linked list part allows iteration.

Removals and insertions are slow but nothing compared to the disk access penalty, while reads stay optimized and consistently fast.

> Binary search should be used here too. While cache hostile, it would still be fast for large numbers of leaves.

Replacement also works because arbitrary items can be easily removed, but it cannot use global LRU. LFU would make more sense in this case, but it also has disadvantages and can cause cache lines to not be flushed when they should be.

## Space Manager Changes

Next/prev indices are not necessary. It is better to hold pointers in the heap because they do not get invalidated when things are coalesced.

The space manager is useful because it uses a free list which makes allocations faster due to cache locality. I then scan 16-bit sizes in an array.

I think I should rename it to "free list" but it does contain unfree entries too.

> Why should it contain unfree entries? I have the information to free them. Basically every malloc implementation uses a free list, and some sort them by sizes. It can be kept contiguous using the "trick" so no point in holding the nonfree entries at all. We never actually iterate through them. Maybe for page frames, this could be useful. But anyway, there should be separate implementations for all these issues.

# June 30, 2026

I can have multiple free lists. Many malloc implementations do this. The ranges should probably be either x2 the size of the smaller one or maybe something like 1.5. (This would not work well with the OS/90 shell which uses 1.5 as the dynamic array growth factor. Probably 1.75 is a better idea).

> The only problem is that I need conditional logic to find the right free list.

## AU Size

In ideal allocation unit would be the cache line boundary, because holding the sentinel bytes of a random previous allocation is pointless.

However, other data is stored in the header but not returned through the pointer. It is the pointer itself that should be aligned.

So while I can manage chunks of, for example, 16 bytes and no more (a commonly used value), I need to store heap information with it.

The free list sizes are only advisory, though.

Why use a free list at all, though? If the goal is memory integrity, it has already been discarded. There is no actual need for best or better fits at all because the heap has coalescing on free which will make the correct choice basically 100% of the time (combines up to 3 segments, never leave more than one free block next to each other).

Splitting is not always necessary and some extra space can be given in the case of realloc.

## Address space partitioning

The address spaces can be partitioned to allow software to detect the origin of a pointer. These would be regions that are not served by page bits handled by hardware.

That means:
- Stack
- Static data
- Heap

It could allow for more opportunities to harden code against bugs, such as out of scope references.

For example, structures with pointers may have issues if the pointer ever goes to a stack region.

Pointers to uninitalized memory are another example.

I could also add mirroring to the address space so that costant pointers are never actually written. This still requires a macro like `CONST_P`. It costs essentially nothing though except one OR operation, and the compiler still knows it is constant.

It can also be used in-place to prevent modification on accident.

The only issue is that on the 80386 this cannot be enforced. The 486 added ring-0 write protection.

It only guards the pointer, though, and not the memory itself.

## Sure about the DOS VM Idea?

Yes, actually. It is full circle back to where I started, where DOS is simply a provider of boot services. OS/90 could even boot from ELKS or GRUB so long as the boot services compiled in the kernel are adequate.

This uses way more resources but is still more stable, has better performance for most software, and allows experimentation with DOS internals without causing fatal and untraceable errors.

It requires more effort but is a better choice in the long run.

## Timer interrupt

DOS does actually hook the timer interrupt, but it normally uses it as a callout through INT 1CH. Some TSRs use this although HelpPC recommends against doing so.

Windows probably hooks it too, although Windows Standard Mode compatibility is not a major priority to me (although it is good as a proof of the effectiveness of the design).

It would not be accurate and may require multiple calls of the ISR to simulate lost time and with respect to the configured time divisor. The most important thing is ensuring that timing-related functionality does not malfunction.

There are also devices which send interupts and also have to be totally simulated, such as the RTC.

The issue is that it cannot possibly be accurate, because the timer prequency in OS/90 will have 2-5 ms intervals, so anything more than that is impossible. More than that is possible but requires simulating bursts of IRQs.

This will not cause any critical failures, but it will cause issues with anything timing-related.

Lots of software likely thought it could hook the timer ISR. The ISR itself would be set by the BIOS and then it would update the BDA. In our situation the BDA is process-local.

So the timer ISR has to be completely emulated or software will not work. It will certainly cause degraded performance, but it can be mitigated.

I can expect that DOS itself will hook the timer ISR. Games did this all the time, for instance, and used it to measure time. Sometimes they adjusted the frequency.

The scheduler will be round robin and can be made to send a simulated IRQ#0 to threads in ring-3 periodically.

Real mode memory is always locked and safe to access, and the ISR can use a hidden stack for protected mode that is guaranteed to be locked.

The RTC should only send interrupt on alarms, which is a feature that may not work for some time.

I will need to switch to writing more documentation, especially on interrupts, system calls, and mode transitions.

## Preemption of and off

Thread local or global? Probably global, because I can avoid a condition check.

Anyway, I will be updating the documents now.

VMM32 allows threads to enter critical sections and even offered this as a service to user programs. The issue is running code that yields, which would make it not a critical section, but it technically is for the thread that asked for one.

Preemption off is something that will not happen very often and has many of the same hazards as interrupts being off. Pageable memory is inaccessible and many services are not safe to call, such as the memory manager, except if one checks if safe to reenter, therefore making it mostly pointless.

It is useful for implementing atomic operations.

Regardless, there are possibly times in which I may want a thread to enter a local critical section, such as for code that renders to the screen and needs adequate CPU time.

I will leave it as global.

# July 1

Instancing is a reliable way of multitasking DOS even if it lacks the ability to use different versions of DOS. It also reduces the memory requirements. I have also spoken of the means by which PM filesystem and disk drivers would take control from DOS. Little changes with the VM approach.

However, things like VME cannot be used because the interrupt vector table isn't replicated across VMs.

Not necessarily. The idea behind VME was to redirect to V86 mode using a redirection bitmap in the TSS.

That means if an INT was called and it wasn't hooked, it would go directly to real mode. This would improve the performance of programs that used hooks.

It isn't really that useful.

There is also the virtual interrupt flag.

Anyway... an advantage of having one copy of DOS is that 16-bit driver support, which I will rely on to make OS/90 useful on many computers, is much easier. It does not require deliberate configuration, and devices are visible to every program.

16-bit SCSI drivers, RAMDRIVE, and more can all be accessed even if 32-bit alternatives are prefered.

Using redirection and modifications to the SFT, I can ensure block devices are always accessed by DOS through hooks as a last resort in case DOS decides to issue block device requests using the native FAT support.

Compared to other hobby operating systems, OS/90 will have one of the highest levels of compatibility with existing software by supporting DOS and also many common features like multithreading and (eventually) pipes. This is also important for drivers too.

DOS drivers exist for USB (I would prefer to have it be 32-bit), TCP/IP, CDROM, and many other devices.

## Return to instancing

The issue becomes whether processes are instanced or rather, the threads. It would seem that threads would be a better choice, or specifically the ones that enter ring-3.

The issue is that DOS is not designed for this sort of multithreading and there are many things that could go wrong.

UNIX usually clones nearly everything, but some operating systems like Linux have a special system call that decides exactly what gets copied and what is shared between the threads of one task.

Creating threads within the multitasking DOS environment would have heavy overhead (about 6K for instance data).

Switching out the first 4M page table is also necessary and requires 4K of memory.

The total overhead is the DMR (still keeping this) space reserved to the task, around 200 bytes for the context, 3K for the kernel stack, and about 6K for the instance  data.

I need to make sure the instance data is not allocated using the page allocator. The space needs to be maximally used with reduced internal fragmentation.

> That, or I can use the heap allocator instead. If MM is ready, I can use the kernel heap.

# July 2, 2026

## Instancing and memory management

In theory, threaded instancing could allow processes to execute subprocesses independently of each other.

# July 3, 2026

What matters is instancing that is adequate for the OS, since there are no written rules. The JFT will likely point to the same location for all threads.

The original idea was to allow all processes to access the same JFT because 256 files is the global limit anyway. Although, this does not actually need to be a limit at all if 32-bit drivers are used.

The JFT can be 65536 bytes long but the entries are always 8-bit.

Calls to any interface specific to DOS must result in switching the instance data if necessary.

This feature was commonly used by software like DESQView and a number of other multitasker programs.

Some TSRs hook a callout to report instance data. I know for a fact that DOSKEY does this and that allows it to work in Windows.

## Task switching

First of all, a page table entry is needed for each process.

Second of all, IRQ#0 has to be emulated to some degree, although less than before because DOS is not fully emulated any more, and it is only required for programs that need it, which can work unmodified but wil incur a loss in performance.

# July 4, 2026

## Structure initials in members?

It seems to have been a common practice historically to put initials or abbreviations of the structure's name in fields.

`struct tm` is one example. `struct dirent` also has the fields `d_ino` and `d_name`.

This makes it easier to do code completion in IDEs that only have non-contextual word-based completions.

# July 5, 2026

## Notes about modldr

I have made some changes to data structures to make the loader more efficient.

However, I am currently thinking about the impact of seeking on the performance. Virtual seeks to not translate directly to physical seeks.

I think OS/90 will implement a combination of automatic partial defragmenantion, contiguous allocation, slack space (for certain file types, can be based on extension too), and other methods to avoid seeking.

Otherwise, it may be futile to avoid seeks, although it would still reduce them somewhat.

When I say seeking is slow, I mean it is REALLY SLOW. Seeking is usually slower than reading and writing, and the latency is considerable. Random access can bring a transfer speed of 4 MB/s typical on a i486DX system down to 64 KB/s which is a little faster than a floppy disk on sequential access. Seeking is even worse with the floppy because it is not designed to have the motor on for longer than a few seconds, and it takes about 50 ms on a newer floppy drive to stabilize.

Executing programs requires slow reads from the disk but the idea that IO shouldn't be optimized because it is "already slow" is advice that only applies to modern PCs and SSD storage.

It should go in this order:
- Read header
- Read sections (usually in the same sector as the header)
- Read section data
- Read symtab and strtab
- Read and apply relocations

After that all memory that is not essential can be freed.

## Importing symbols

This will probably be one of the slowest parts. Some relocations will reference symbols. These then have to be looked up, and the exact library that they come from is not clear. UNIX goes by the order in which they were imported, so I suppose it will depend on the order in the ILT.

# July 18, 2026

## Executable compression

Using a mostly predefined dictionary/opcode set to compress code segments may be a good idea.

# July 19. 2026

Reminds my of how UNIX on a certain ARM architecture worked. IDK what version of UNIX from the top of my head.

The hardware had a really horrible MMU that used 32K pages and there were up to 256 pages available for up to 8M of RAM.

It was a very bad design, but the kernel supported dynamically decompressing code from the executable to minimize memory use, but it had a performance impact.

Regardless, having just 128 or 256 pages available for EVERYTHING must have been a nightmare.

VAX by comparison had a page size of 512 bytes which is really tiny. Linux (does it support VAX anymore?) combines it into 4K groups for virtual memory purposes.

## The compression idea

The heaviest overhead comes from procedure calls, which are 5 bytes and usually followed up by a cleanup instruction. Then there are register pushes.

The most common call targets can be accounted for, however, and substituted with 8-bit or 16-bit operands in the bytecode. That means 5 is reduced to 2 or 3 bytes.

Pushing EAX, EBX, ECX, EDX happens quite often, but there is also the order to consider. The encoding must be lossless and convey the order correctly.

### Bytewise or nibblewise?

I can allow opcodes to exist at nibble boundaries for reduced space, but this does add substantial slowness to decompression. However, results are much smaller.

For example, if I have imm32 compression (perhaps separated for code/data targets that are presumed)

The byte can also contain another field for the instruction that is always encoded (or used as an escape for more options). This would be from a selection of common and specific one-byte (and maybe 0F xx codes) that are commonly used, such as mov modrm and similar codes.

```
push imm32
push imm32
call function
add esp,8
```

8 + 2

This can be encoded as 10 bytes. The original code is this:

```
0:  68 80 95 0f 00          push   0xf9580
5:  68 80 95 0f 00          push   0xf9580
a:  e8 11 00 00 00          call   20 <_main+0x20>
f:  83 c4 08                add    esp,0x8
```

So minus 6 bytes, which isn't that bad.

However, if the frequency analysis decides it is worth it an 8-bit code can be used for the immediates, which are meant to be understood as 32-bit pointers.

Only 32-bit immediates are seen as worth compressing. They can be separated by small constants that just happen to be 32-bit.

BTW this is a great excuse to finally write something non-trivial in Rust, since it will never be a required feature in OS/90, and can run in a Linux compatibility box (this does exist by the way) or even using bootlin (does that even work anymore?) if anyone wants it.

Nibble coding is the best idea. I should come up with a list of common opcodes and see how nibble coding can help.

The "opcode" field is obviously optional, of course, for sequences that take compressible operands (most).

It is very critical to separate small immediates from large ones so that we do not waste space in the frequency analysis phase. Things like 1 or 4 probably occur many times but...

No? If they occur frequently, then compression gives the highest benefit.

# July 20, 2026

## I need to do better

The algorithm and encoding need to have instruction tables so that I can recognize the format of it easily and generate consistenly compressed encodings.

I will ask ChatGPT for the longest encodings. I know for a fact floating point is quite large. Other sources of lost density exist too.

Also compression should be somehow disassembly based to be truly effective. That means I need to understand how large each instruction is at best, or the format (or conditional formats depending on modrm and SIB).

I can use ndisasm but that does make compression quite slow, but it is supposed to be worth it.

I wonder if UPX could be extended so that it supports OS/90 executables, but perhaps only compresses data sections, since code will yield very little, if any, gain whatsoever.

## Instructions to compress

The 0F prefixed instructions are something to look into. MOVZX and MOVSX are used extensively by GCC and other compilers. Often they appear in sequence to load data in memory and prepare it for 32-bit calculations.

Blocks that cannot be easily compressed will only cost two nibbles.

## General algorithm details

I need to build a list of every single instruction in the segment and keep track of whether they are compressable or not. There will be ways in which multiple codes could be used to compress just one instruction, to be clear, such as substituting zeroes and repetitions.

MOVZX, MOVSX, and long displacement branches are probably the most common 0F instructions (conditional too). Long jumps are commonly used for tail calls, but probably not too common.

MOVZX and MOVSX with compression for modrm variants is probably worth it.

## Worth it to use nibbles?

x86 has quite a few undefined opcodes, or things that are almost never used in 32-bit code.

Here they are
- 62: BOUND
- D6: SALC (UD)
- 26: DS
- 36: SS
- 67: Address size override
- C4: LES
- C5: LDS
- F4: HLT
- F0: LOCK
- F1: INT1
- 60 and 61: pusha/popa
- 9E
- 9F

The entire F0-FF range is heavily unused, so I can use some of the current tricks to get more range for namespaced selectors. 4 operations can exist similar to the current ones and they can use an additional 2 bits of information.

## The language

Rust can be used for the encoder, but the decoder must be written in C...

Not necessarily. It is simple enough to do in both languages, and the definitions are not complicated either. Only the encoder can be written in other than C.

## Basic operations

- Encoding NOPs of one byte of more than one (eg. 66 90 or 90 90)
- Instruction with one-byte opcode that has modrm/sib/disp fields.
  - Using indexing, of course
  - This really needs to be generic and work with a wide range of opcodes
  - It shouldn't be that complicated, just a list of opcodes that I know for a fact can be encoded like this.
- Sequential pushes and pops
- MOV constant to register (constant bucket)

## The benchmark

It will be the code segment of the DJGPP libc as a raw binary.

## Why Rust?

This is how Rust adoption always is, it is a completely unnecessary pain for most. Less people know it than C and C++, it is forced somewhat, Rust has no stable ABI, it is portable to less platforms, and other problems.

Regardless, I do think the experience is necessary and I can always write the encoder in C because it isn't that complicated. Even C++ may be a good option because it can at least compile and run under DOS (although pre-ISO C++ is completely incompatible with C++98 and above).

It has nothing to do with the actual project though and will require some extensions to the executable format. I am not too interested the rest right now. I will surely regain interest when this vacation ends.

# July 21, 2026

x86 is a very dense instruction set, and among the most dense of any modern non-obsolete ISA. Some instructions are basically as compact as they will ever be. For that reason, it is important to focus on the ones that are easily compressible and define a set of non-compressed ones recognized by the enc/dec parts.

## UI

I am still not sure about doing a TUI and not a GUI. There is the problem of making it efficient for VGA 16 color mode (I have some ideas though) without using a massive framebuffer although it may not be that bad as a cost.

The other thing is that if I am able to use my limited artistic "skills" I can add a very unique look and feel to OS/90. It can be as graphical or text as I want it.

### Efficient drawing

There is no real need to have a framebuffer at all. Drawing operations can instead be scheduled and optimizations can be applied, such as occlusion detection (which can be done in amortized O(n) if done right), hole-punched pattern-based flood filling, and more.

For 1024x768x256, 1M of memory is used for the framebuffer, which is quite large, even for a system that would likely use such a display, like perhaps a fast i486DX or Pentium with 16M of RAM.

This would be a substitute for more dynamic methods like blitting and masking.

Not really. Both can be used, and are used in other APIs. Undamaged pixels can always be reused. I am saying that algorithms can be used to only draw things that need to be used, and to this transparently unlike the GDI and its complex region mechanism.

I need to think more. However, the double buffer method is not bad because main memory is substantially faster than the real framebuffer, is cached by the CPU, and can be accessed with 32-bit writes. It also enables WAY faster reading for cursor draw.

OS/90 needs to run with only 1M of RAM. That does not mean it will run well. Conventional memory (physical) will still be appropriately utilized by the kernel.

So if I have a light DOS setup, 150K of memory for the framebuffer is not that bad.

- DOS:      ~64K
- SMARTDRV:  32K
- ANSI       16K (OS/90 should provide this instead)
- RAMDRIVE   20K
- HIMEM      10K
- Env        2K


This takes up about 147,456 bytes so adding in the framebuffer brings us to 294K of memory in use by DOS and the framebuffer

OS/90 will try hard to eliminate unnecessary drivers and reclaim memory, such as the environment, init shell, and probably HIMEM of FDXMS. These drivers are not needed after init.

Other things:
- OS/90 kernel: ~40K (it may in fact be smaller)
- ATA and FAT drivers: ~20K (I can surely manage this)
- C library (no math): 32K (I need to set this as the hard limit)
- Shell: 40K
- Desktop env: 100K (being generous)

That is 526K in use, and I am being generous for the desktop environment. The C library can surely be made to fit in 32K. printf for example without float is 6.5K and probably about 8K when I do add float (doing it in a compliant manner is really complicated).

This is about half of the memory left over, including the framebuffer, and a typical DOS setup for the time. This config would be usable!

## Framebuffer continued

The entire framebuffer or modified regions can be very easily blitted into the screen with no transformation.

The framebuffer should be blitted without the use of cache at the end of the target, since the VGA bus is the ultimate bottleneck.

I calculated how long it takes to draw to the VGA display somewhere, I should look for it. It certainly isn't fast.

The bandwidth of the 8-bit VGA interface is no more than 1M/s which is an order of magnitude slower than main memory.

153,600 bytes must be copied to blit the entire screen, which is rare but is the worst case, which is a lot more than what I previously calculated for text mode.
```
    1000 MS           x MS
--------------- = ------------
1,048,576 bytes    153,600 bytes

1048576x = 1000 * 153600
x = 14.64 MS
```

This is very slow, and in the worst case happens 60 times per second, which is the maximum FPS of VGA in standard graphical modes, it would use almost all of the CPU's time! Although, it is possible for a demo.

This is of course very rare. It will be necessary to use sufficient dirty region tracking.

For a Compaq Deskpro 386, the memory is extremely fast.

ChatGPT says memory instructions completed in 187.5 ns. To fill the entire double buff, it only needs 7.2 MS, which is... half the time. It is important to optimize further.

Are my calculations correct?

No, they are not, I think I missed a zero. It takes 146 MS, because 153,600 is 14.6% of 1000 MS.

So actually, the memory interface is WAY faster than VGA. It does depend on the card though, and also if it is PCI or not. PCI cards are much faster, although they usually offer higher resolutions.

I think the extra memory is worth it, even for systems with only 1M of RAM which is surely the minimum for OS/90. That much was obsolete for even 286 systems.

## Issue with this

What I have described should be added together for the true blit speed, because I have to perform transfers. That means 146 + 7.2 for a total of 153.2 MS.

It is a bit slower because MOVSD has a slight overhead for each iteration to complete each. Regardless, there isn't much that can be done since REP MOVSD is the fastest method of copying.

The only problem is that I may need to repeatedly call it.

## VGA memory speeds

Technically, the VGA, even 8-bit versions, are not actually that slow. ChatGPT is saying 2-4 MB/s is more likely.

This is strange. There are hard disks which are faster than that for sequential access. I don't doubt it though, because memory was so slow, and disks were bottlenecked mainly by seeking and other mechanical delays.

## Disk scheduling

Because there is a lack of knowledge of the actual disk geometry and some use encodings where tracks are not the same size such as in denser and more modern disks. Even heads are usually bogus, with many disks reporting up to 8 or so (which seems unlikely given the size).

So is it even worth it to optimize seeking itself? I would prefer to avoid it entirely, since the time that it takes is very unpredictable.

The FS driver for example needs to use contiguous allocation of maybe even progressing defragmentation for existing files, and maybe slack space, which FAT does allow using clusters.

It may not be a good idea though, because it is unlikely that it can be easily reclaimed. Contiguous allocation for new files is probably the way to go.

The FAT itself it the most valuable part of the filesystem and damage to it is the hardest to recover from. I would keep a cached copy of it in memory but only for reads.

> Framebuffer redraws can be made faster if I enter an MMU-disabled mode.

## Disabling the MMU?

Framebuffer updates can be made faster if the memory used for the double buffer is contiguous and perhaps some segmentation scheme is used within a preemption-off mode so that page translation overhead does not slow it down.

This has to be done in assembly and requires kernel support.

Segment descriptors add no significant overhead, however, since they are always cached as part of an explicitly documented feature.

Without paging, interrupts are impossible to service. This is unacceptable.

That is, unless interrupts have some mechanism to re-enable normal operation. It could be permissible for a kernel-only context.

Why is this a problem, though? The TLB of the 386 and 486 is 32 entries according to ChatGPT and is fully associative. That is perfectly sufficient.

# July 22, 2026

## FAT FS, and drivers in general

The problem with writing drivers is that I have no computer to test them on. If it doesn't work on real hardware, I cannot use it.

It is also theoretically risky to look at BIOS source dumps, even really old ones, or SeaBIOS code since the licensing is incompatible.

## GUI Topics

The GUI would require some level of artistic input and a lot of procedural methods of drawing things. I will probably limit it to 16 colors for the most part.

There are many ways to design a UI toolkit. One of them is the stateless model, where an application event loop creates and manages the elements of a window.

## Rectangle encoding

I shouldn't use structures because passing them by value in C89 is annoying. I macro and 64-bit value can be used instead, which is enough for signed 16-bit values. The width and height also can never be zero. I do not need a structure for the point or w/h because they are 32-bit unsigned integers. I can use opaque types for safety, I suppose.

```
xywh(x, y, w, h)
r_x(rect)
r_y(rect)
```

## Stateless WM

I do not believe this inhibits optimization substantially. Objects can be reused if they are given some unique signature and memory management is made sequential.

Yeah, but for optimization, there are things that need to be tracked dynamically. It is more viable to do this in modern toolkits, not here.

## Structure of the UI

The idea I had before was a bit like this.

- Low-level drawing
    - Rectangle fills
    - Possibly simple patterns
    - Bitblt
    - Lines, columns
    - Basic bitmaps (like text glyphs)
- High-level drawing
    - Clipping, masking
    - Tracking of regions (maybe)
    - Most of the same operations, but with clips
        - Probably not bitblt though, that is complicated
    - DIB
    - Monospaced text handling

Rectangle manager:
- Occlusion tracking
- Visible region computation
- Does not need to happen immediately

7 MS just to fill the in-RAM framebuffer is quite severe though. It adds up quite fast when drawing things like text, which will likely be one of the slowest parts, and other additional background fills.

## Proving Itoa

I need to create some kind of lemma based on a function defining the "length" of a number for all integers. This is the basis of the buffer validity constraint.

# July 23, 2026

Just do a TUI and move on with life. There are ways to make it look nice. I have little need to reinvent what already exist.

I already tested the possible weak points of the integer converter too, no need to verify it. The division loop is essentially pure math.

## The purpose of OS/90 and why a TUI

A TUI allows for dynamic window movement and is a lot faster for the things OS/90 would normally be used for. The 90x44 8x9 font is useable, and extended video modes exist too.

I could maintain a database of video cards and their extended text modes.

OS/90 is not the only project I want to complete. The GUI is time-consuming and not worth the investment, since I plan to build graphical software with more modern toolkits.

I also need ATM to be ready to prove that DOS multitasking work correctly.

## How to build ATM

There are options
- Use DOSBox, run entire UI in emulator or just one program.
- Use SDL3 and develop on macOS
  - Ensures portability

I will do development with SDL3 on macOS. The platform abstraction layer will handle all communication with drivers or SDL3.

The platform layer should be its own library and present services at the ABI level. The platform kernel (PK) can be a DLL for instance, or be statically linked. Windows does something very similar and has USER, GDI, and a number of other libraries.

The ATM library does not need to be packaged with the OS/90 PK because it is irrelevant for many people that will use it.

ATM itself will be a provider of services, so whether it is used by multiple threads will not be relevant. PK will provide minimal syncrhonization functionality, but NOT threads.

## Coordinates

Signed short coordinates are not a problem, because they can be extended. Be careful though, there are still edge cases.

My plan is to panic the current thread if an overflow occurs on all builds.

Why though? It means that windows being at 32767 will immediately crash the program in most cases.

Okay, but under what circumstances would this ever happen?

If in theory there existed a screen that large. There needs to be a screen size and a maximum quadrant size which is twice the width and length.

## Executables

What I do not like about the COFF executable format is that it cannot be loaded in memory with low overhead and run just like that. Sections are not aligned at 4096 as well, for instance, and records are somewhat disjoint in relation to the order in which they would ideally be loaded. Strings also are null terminated which is slower, and they aren't sorted either such that binary search could work, which would be necessary for fast symbol lookups.

Technically they can even work as a pre-generated hash table.

I can use existing code and convert binaries into a more optimal format. One read from the filesystem should be enough to run the program almost instantly.

There are only ever two types of relocations in COFF modules as well. They can be stored separately because 12-byte relocation records are WAY too large.

There is PC32 which is always used for an external symbol and could be compressed to maybe 6 bytes if I can tolerate misalignment.

It should probably be 8 bytes though, to be safe, because that is closer to how COFF defines it.

I may also want to optimize having the same symbol be relocated. Calling the same function requires performing the lookup again.

> Symbol lookups are more complicated than described though, because while the namespace is global to the module, other programs do not see the same content. I would need a table of imports from a specific library, and then perform optimizations for which ones are actually used.

### Optimized excutable format

The OXF file is meant to loaded into memory directly from the disk, hopefully from a file that is not fragmented (which will be handled by OS). Read only files will probably be defragmented on application of the attribute.

The goal is to allow perhaps one single disk read to load the executable in an semi-usable state.

Even file offset fields could be converted directly to pointers with simple offsets.

What COFF and other formats lack is file alignment of sections and the data is spread out in a way that would require seeking, which is slower than sequential access.

BTW the ATA interface does not require an actual seek command. I don't think even the CHS geometry reported by the drive from IDENTIFY is worth anything.

I wouldn't optimize seeks. Instead, avoid them entirely with sequential file allocation and defragmentation.

Directories are a good example because they are usually read in their entirety into memory and are quite dense. An entry is 32 bytes.

ATA does have a SEEK command but I don't think it is of any use. Denser and more modern hard drives have non-uniform track sizes for instance.

Also, it is not unlikely for files to not exist only in one track, which means some seeking is required, although significantly less with contiguous allocation.

So I wouldn't bother optimizing seeks except to avoid them whenever possible. Contiguous file allocation is the most important FS optimization that I could possibly do, along with delayed write caching.

## Block device support

I am thinking about making this a library that could be tested on macOS.

## Can .SYS drivers be MOVED?

DOS multitasking so far depends on a contiguous range of memory, but it does not have to. The process will get a full page table entry, so I can switch out whatever I want.

So it should be possible to reclaim memory from DOS, or perhaps relocate drivers manually (it does not create many problems, really). Perhaps I can then avoid non-standard memory layouts.

True, but I actually DO want non-standard layouts. Well-written software should not rely on 640K being the limit, except maybe software like MEM.EXE.

Regardless, I will have to try and run such a program before being sure about whether this is a problem.

No, I will stick to "hole-punching".

## Designing the OXF and a relinker

It is actually important because it improves startup times. 10-30 MS to seek becomes very slow when many files need to be initialized.

Suppose we load something like this at startup:
- ATA.DRV
- FLOPPY.DRV
- PCI.DRV
- FAT.DRV
- LIBC.DLL
- ATM.DLL
- DESKTOP.EXE
- SH90.EXE

If I seek only once to load the file (due to contiguous allocation, hopefully) it takes only 1.6% of a second to seek. Reading the data is something else though.

Also, I may want OXF to support the compression algorithm. Implementing it in Rust is actually a horrible idea since I have to maintain the encoder (a built tool) out of tree and not be able to perform compression directly on the executable.

Unlike COFF, everything will be at the start of the executable that is useful for preparing. The rest is ready to go once all relocations are processed.

I will use the following optimizations:
- Relocations will be grouped by the symbols they reference for efficiency
- Strings will be stored in 16-bit pascal format with zero padding
- Sections will be entirely fixed
- Symbol table will be sorted for binary search
- Code compression will be supported

Sections will not be disjoint, which is good because page allocation will be used anyway, and VAS will be less fragmented in the end.

Where the symbol comes from isn't really that important. It will have a list of libraries that it will load at startup. If the symbol isn't in it, there is no match.

# 26 July 2026

## OXF

Considerable space is wasted, though. Code compression should be basically standardized throughout OS/90 because it has very low overhead and will probably be a net positive for loading times.

Code compression is actually problematic unless I place it at the end of the file, otherwise the "one read" principle wouldn't hold.

> Why not allow variable sections and no-progbits ones?
> Depends on the order. It will depend.
> Maybe I should work on the compressed encoding.

## Decompression

A buffer must be used to make it in-place. One code can generate up to 64 bytes of data, so the buffer should be 128 bytes.

The reason is that if we generate 64 bytes using one of the codes that does it, we need to translate 64 bytes of other codes before we can perform replacement.

Technically more than 64.

Actually, no. If I have multiple "encode n" codes I get a difficultly of being able to fill the buffer with enough codes that can sufficiently replace the n bytes.

I guess just move the codes themselves into the buffer and then generate them. Why generate into the buffer itself. Move them to the buffer (while knowing their sizes) and then decode.

Decoding will be quite slow, however. It will require conditional branching if done in-place.

> Beware of successive nops too. It appears in some code.

# 27 July 2026

Compressing common instructions verbatim is a waste of time and only gives a 2% reduction in size.

It is more important to concentrate on the largest instructions and find ways to make them smaller.

32-bit immediates or displacements are consistently the worst for code density and are common in offsets and bitwise operations.

Jumps in the i386 can be 8-bit or 32-bit. There is no 16-bit version of any of them. Large functions may be forced to use 32-bit displacements in certain cases.

Jump targets should be in their own bin.

> I need to verify correct compression and decompression for EVERY instruction encountered in the test data.

## Why bother with OXF?

Seeking is only done when switching tracks, which is rare for an executable file that will be contiguous in storage already. The worst case is waiting for the disk to make another revolution. A adjacent track seek isn't that slow either.

The only disadvantage with COFF is that symbols are stored inefficiently, which makes DLLs slower to load.

Loading the entire executable in memory could be possible, but it would require memory copying.

> Consider using ELF instead.

## Call table

This worked for Vmm32 for 20 years so it can be acceptable for OS/90. I can use hacks to change the CALL instructions to near calls for speed improvement (essentially a dynamic way of relocating.) VMM did something like this (self-modifying code).

It would have a fixed position in memory and in theory be hookable (bad idea though). Calls are only one byte longer than usual.

I wouldn't worry too much about the speed though. Most calling mechanisms from the time were not particularly optimized.

### The near call hack

The idea is that the function pointer would be initialized to a thunk that knows the exact target is. It can then use the return pointer to insert the offset, although it should be done with another function call.

Drivers can have a simple format that is just a flat binary with some relocations. A proper format will be decided on later.

## Why it cannot work

C library functions will not work in the kernel with the call table approach. I will have to use COFF. It will be sufficient.

# July 28, 2026

## Stateless WM

A single-threaded window manager can exist that manages event loops as callbacks. Programs will run as threads on their own, but the UI side should be one thread.

Stateless is the wrong term though, it very much has state, but it is a different method of handling it. The correct term is _immediate mode_.

In ATM there should still be some retained hierarchy in the form of event handlers that call down the tree. The library and every active UI component would run in one thread but with several threaded clients.

> Should I reserve memory for screen extents?

## Window extents or masking

???

## Configuration

I had an idea to use a configuration file format that is human readable and contains in-line documentation.

# July 29, 2026

## Back to ATM

If a have a screen that is 132x60 on an i386 (unlikely anyway), it will take 15 miliseconds to blit to the screen.

To flood fill the in-memory buffer, it will take 0.7425 MS.

It would probably be slightly slower with the one clock penalty of the MOVSD operation.

I would also obviously use central double word alignment as well.

Drawing to the screen with the final data remains very slow and will have to use dirty rectangles or maybe a damage mask or something. However, some of these approaches can slow down the blit process further.

The key is to not do it often, but only when every relevant window has painted itself on the buffer, which would be initiated by the desktop window.

15 MS is significant but only 1.5% of the CPU time in one second. It would not be noticed by the user.

The slowest things will probably be scrolling and also DOS programs that modify the framebuffer. I could hash the framebuffer to detect changes, for instance, which would require significant memory bandwidth but avoids having to update the screen and is still the only way to detect modifications to the local framebuffer.

## Simulating IRQ#0

I will probably NOT simulate this, since it will serve no real purpose.

I do have to at least somewhat accurately simulate the official DOS timer interval in the BDA, which is a part that will not be switched out.

I wrote somewhere an outline of the variables in the BDA that need to be switched out. The rest are reserved for BIOS use and are or little meaning to programs.

The BDA should be obtained in kernel mode using a specific call to avoid scheduler overhead when switchng to ring-0 threads.

## Changing `main.c`

An earlier hack I came up with was to transform the IDT entries at boot time so that they are valid for the CPU.

I will probably do this, although it will require explicit type pruning, which is technically UB and I am not sure about old GCC versions.

This allows for a cleaner array initialization and not having to perform redundant BSS zeroing. It is probably worth it.

Exception handlers should also get better names. They will have assembly-based entry points that call a handler written in C.

Currently they use a handler table, which is fine. Most DOS functionality is accessed with non-exception codes and can be entered directly.

The IDTE looks like this:
```
    u16 off1;
    u16 cseg;
    u8  _res;
    u8  access;
    u16 off2;
```

It is enough to swap the code segment with off2, or maybe just make it a 64-bit integer, since the IDT only needs to be assigned once.

I don't know if that can be done though. The 32-bit address is relocatable. So I will probably need to use two 32-bit values.

All IDT entries except the IRQ-related ones are ring-3 accessible. It is redundant to byte swap, just move the 32-bit upper half and write the rest.

## Exception handlers?

Are they directly callable with the INT instruction?

No. Obviously, the Linux kernel for instance will not let uses call exception handlers with INT. Here it is essential because the BIOS reserves some of those INT calls.

The different way of initializing technically adds more data to the executable, but consider that the information has to exist somewhere to generate everything, along with call sequences. The total memory use is very little more than what is strictly needed.

## System entry mechanism

OS/90 will use interrupt gates so IF=0 on entry and it is later enabled. This is because it may need to do some atomic operations.

System entry through the fast method could work in a way similar to exceptions but without the error code handling.

# July 30

## Initalizing with a structure

The LDTD and TSSD require addresses to be stored. However, if they are offsets known at compile time and the segment is at the start, it is possible to compute the offsets using something like offsetof.

This method can be made to look very similar to what I already have, but is a better solution, and loads faster too (it probably uses less executable space too).

## Changing the port IO operations

I will implement the `pc.h` header for OS/90. It will be used for driver development. This was provided by DJGPP only.

Okay, the changes are done, and I switched to a macro for the string instructions. All variants are implemented.

## Segments

I can switch to a 64-bit integer, since this part isn't speed critical at all and I can eliminate the definition.

What is the point? The code already works and was tested.

## System entry methods

I prefer to centralize it as much as possible, even at a very small cost. Handling an INT call as a exception should not be done except for the functions that need it.

I have reserved a few vectors for IRQs. I think they start at A0.

It is hard to find a vector that does not collide with some existing software, but I found that A0 was the best location a while ago. It appears to be almost entirely unused.

DPMI obviously handles exceptions using a different namespace since BIOS interrupt collide with it but also it allows reporting a different base IRQ vector for the master and slave controllers. That means they cannot be dual purpose.

Really?

DPMI does not do this, actually, but most of those are either exceptions or never even called by the software directly. If they are exceptions, they already have handlers.

So this was never an actual problem.

The 70h-77h range was always reserved for this purpose and OS/90 should absolutely continue to use it in protected mode, since it cannot collide with common software.

None of the 08h-0Fh vectors are called directly and were always reserved for this purpose, and each collides with an exception so they are not a problem. They are practically reserved for IRQs.

I still have to remap one of the PICs to a different location, which is okay. The A0-A7 range works well because it isn't used by any common software.

## IRQ simulation

I did have the idea before to simulate IRQs directly or allow programs to completely control them. I can still do this, . ..

However, I should use a threaded handler so I can get into a more convenient context to continue handling and not risk faults in the case of a software bug. I do not want to "hope" that the program correctly locks memory, for instance.

I could have one of the IRQ handler threads handle reflection to the process that caused it.

This would allow the program to service the interrupt while keeping the scheduler design simple.

I am not sure about IRQ#0 though, but it probably isn't too important.

# July 31, 2026

## Memory management

The XMS manager will be used to get the size of the memory under the ISA memory hole. It is required that HIMEM is configured to report no more than 15M of extended memory.

The BSS section has to be in the allocated region, however.

I could check to see if the BSS section is in accessible memory, but it is technically not allocated at all.

No, that isn't really true. All available memory is allocated. The bootloader isn't that robust though. It does not check if the kernel even fits in the allocated region.

This is an issue, and the memory used for the kernel includes BSS which could always overflow into another memory segment, even if ours is the largest one.

I have to convey the true size of the kernel to the bootloader, or at least the size of BSS since it isn't in the image.

This is necessary for the memory manager too.

Why not report it in the file name? It can be in hexadecimal and supports up to 16M of BSS, which is more than enough.

I will do that. Although to avoid wasting time, I can have it convey the size of the entire image. Then I can avoid seeking to find the size.

EOF is detected by returning zero bytes read, so I do not need to know the physical size.

I will be doing this then. Also, seeking to get the file size isn't even needed.

## Encoding the size in the extension

I will use decimal. This allows a 4M file, which is enough. It is easy to convert using multiplication and addition.

## Changes to BL

I am not sure why the error strings are at the top and the data at the end. I should reorganize the bootloader.

Is it necessary to resize the bootloader's image in memory? OS/90 is supposed to reclaim it along with the shell, so I suppose not.

The stack is at the top of the allocated space of the COM file. OS/90 only uses 2K of space for the bootloader code so there is plenty for the 4K transfer buffer.

Should I really use a 4K buffer, though? The kernel will be very small for the time being, but in the future I expect it to grow substantially.

I will leave it for now. Unless the cluster size is larger than 4K (sometimes it is) there is little reason to bother with it.

I should move the data to the start so that the code is more clear.

# August 1

## Multithreading and instancing

Copying instance data is extremely expensive, and it cannot be changed out using a page table entry. It must be physically copied.

Is it actually that large, though? I should write a program that determines the size of the relevant data instead of looking at source listings. How it is reported could vary.

I may or may have not looked at DR-DOS code and saw that it was 6K, but I doubt it actually needs this much space.

There is a way for software to hook onto instancing and report more information to instance, which should be supported, although I doubt it was commonly used. DOSKEYS is one example of a program that used this, and it worked under Windows as a result.

The only reasonable way to use threads is to have each of them get one DOS context, although they could in theory have the same standard output target, same VGA memory, and other things.

The BDA will already be partially instanced.

Anyway, lets write the program.

### DOSMGR callout

This functions looks insufficient. What about the break/echo flags, current PSP, and other instancing information?

Not really. It has a field for the swappable data area. That data is mostly program specific.

There are 4 defined instanced areas. Even if it has no documented purpose, I still technically have to instance them, so it appears there are up to 16, with only 4 documented.

DOSBox-X will likely not emulate the behavior exactly. It only reports the CDS size.

Reporting the size is fine, I guess, but what are the locations?

If there are only 4 defined regions, then it means I cannot instance more than there 4. I also have to know their locations, which are "undocumented" but known.

Instancing the wrong data can lead to catastrophic failure, in theory. DOS should know better what to instance.

Successful operation requires instancing process-local data and also not instancing global state.

### SDA location

The SDA location and size can be obtained using an internal function. The format has been changed and there is a 3.x and 4.0+ format.

INT 2FH/AX=12xx can be used to get the CDS location for a drive.

There isn't one single CDS, but one for each drive.

I don't actually need to use these functions at all though. Using the FreeDOS source code as a reference, I can find the instance areas. From looking at the source I don't think FreeDOS even implements any INT 2Fh/AX=16xx functions at all.

Map file of FreeDOS:
```
0079:0000*     DATASTART
0079:0000      _DATASTART
0079:000e      _NetBios
0079:001a      _NetRetry
0079:001c      _NetDelay
0079:001e*     _DskBuffer
0079:0022      _inputptr
0079:0024      _first_mcb
0079:0026*     MARK0026H
0079:0026      _DPBp
0079:002a      _sfthead
0079:002e      _clock
0079:0032      _syscon
0079:0036      _maxsecsize
0079:003c      _CDSp
0079:0040*     _FCBp
0079:0044*     _nprotfcb
0079:0046*     _nblkdev
0079:0047      _lastdrive
0079:0048      _nul_dev
0079:005a      _njoined
0079:005d      _setverPtr
0079:0065      _LoL_nbuffers
0079:0069      _BootDrive
0079:006a      _CPULevel
0079:006d      _firstbuf
0079:0079      _bufloc
0079:007a      _deblock_buf
0079:0086*     _VgaSet
0079:0089      _uppermem_link
0079:008c      _uppermem_root
0079:0090      _os_setver_minor
0079:0091      _os_setver_major
0079:0092      _os_minor
0079:0093      _os_major
0079:0095      _version_flags
0079:0096*     os_release
0079:0098      _winInstanced
0079:009a      _winStartupInfo
0079:00b8      _winPatchTable
0079:00cc*     _firstsftt
0079:01fb*     MARK01FBH
0079:01fb      _local_buffer
0079:027b      _kb_buf
0079:02fe      _PrinterEcho
0079:02ff      _verify_ena
0079:0300      _scr_pos
0079:0301      _switchar
0079:0302      _mem_access_mode
0079:0303*     sharing_flag
0079:0304      _net_set_count
0079:0305      _net_name
0079:0315*     _CritPatch
0079:0320      _internal_data
0079:0320      _ErrorMode
0079:0321      _InDOS
0079:0322*     _CritErrDrive
0079:0323      _CritErrLocus
0079:0324      _CritErrCode
0079:0326      _CritErrAction
0079:0327      _CritErrClass
0079:0328      _CritErrDev
0079:032c      _dta
0079:0330      _cu_psp
0079:0334      _return_code
0079:0336      _default_drive
0079:0337      _break_ena
0079:033a      _swap_always
0079:033a      _Int21AX
0079:033c*     owning_psp
0079:033e      _MachineId
0079:034d      _break_flg
0079:0350*     _DayOfMonth
0079:0351*     _Month
0079:0352*     _YearsSince1980
0079:0356*     _DayOfWeek
0079:0358*     _dosidle_flag
0079:0359      _abort_progress
0079:035a      _CharReqHdr
0079:035a      _ClkReqHdr
0079:037c      _MediaReqHdr
0079:0392      _IoReqHdr
0079:03b6      _ClkRecord
0079:03be      __PriPathBuffer
0079:043e      __SecPathBuffer
0079:04be      _sda_tmp_dm
0079:04d3      _SearchDir
0079:04f3      _TempCDS
0079:054b      _DirEntBuffer
0079:056b      _wAttr
0079:056d      _SAttr
0079:056e      _OpenMode
0079:0572*     _Server_Call
0079:057c      _term_type
0079:057e*     term_psp
0079:0580*     int24_esbp
0079:0584      _user_r
0079:0584      int21regs_off
0079:0586      int21regs_seg
0079:0588      critical_sp
0079:058a*     current_ddsc
0079:059a*     current_device
0079:059e      _lpCurSft
0079:05a2      _current_ldt
0079:05a6      _sda_lpFcb
0079:05aa      _current_sft_idx
0079:05ce      _current_filepos
0079:05f0*     _prev_user_r
0079:05f0*     prev_int21regs_off
0079:05f2*     prev_int21regs_seg
0079:05fd      _ext_open_action
0079:05ff      _ext_open_attrib
0079:0601      _ext_open_mode
0079:0620*     apistk_bottom
0079:0620      _sda_tmp_dm_ren
0079:0635*     _SearchDir_ren

0079:07a0      _error_tos
0079:0920      _disk_api_tos
0079:0aa0      _char_api_tos <<<

0079:0faa      blk_stk_top
0079:10aa      clk_stk_top
0079:11aa      int2f_stk_top
0079:11f2      _swap_indos
0079:12b2      _p_0_tos
0079:12b2*     _nul_strtgy
0079:12b7*     _nul_intr
0079:12d9      _int22_handler
0079:12d9      _int28_handler
0079:12d9      _int2a_handler
0079:12d9      _empty_handler
0079:12de      __HMARelocationTableStart
0079:12de      _int2f_handler
0079:12e6      _int20_handler
0079:12ee      _int21_handler
0079:12f6      _low_int25_handler
0079:12fe      _low_int26_handler
0079:1306      _int27_handler
0079:130e      _int0_handler
0079:1316      _int6_handler
0079:131e      _int19_handler
0079:1326      _cpm_entry
0079:132e      _reloc_call_blk_driver
0079:1336      _reloc_call_clk_driver
0079:133e      _CharMapSrvc
0079:1346      _init_call_p_0
0079:134e      __HMARelocationTableEnd
0079:134e      _ENABLEA20
0079:1350      _XMS_Enable_Patch
0079:1353      _XMSDriverAddress
0079:1359      _DISABLEA20
0079:135d*     forceEnableA20
0079:1385      _ExecUserDisableA20
0079:138c      _int24_handler
0079:191e      _Dyn
0079:1920*     _markEndInstanceData
```

About 6.4K, but it is partly because FreeDOS handles it inefficiently. It tries to align one of the locations which causes 303 bytes to be unused yet still instanced.

Some of them also do not actually need to be instanced at all, and are probably constant, such as the null strategy and interrupt callbacks.

After the _int24_handler variable there is a very large space of 96 words. This is called the "process 0 stack" so I assume it is either used for the first process that runs (COMMAND.COM perhaps?) but this seems unlikely given the very small size.

I looked at it and it should be the case that it is not necessary to instance it. 192 bytes therefore do not have to be instanced.

OS/90 won't actually use this stack space when it runs the initial process for VMs. It is FAR too little, and most shells probably change the SP to something reasonable.

This means we are at -495 bytes less, but this isn't a massive improvement.

> All this is just theoretical. I want to have an idea of how optimally instancing can be done.

There appears to be additional stack regions: 384+363=747.

That means 1242 bytes appear to not actually need instancing at all.

There is also the local keyboard buffer but that does actually need to be instanced. The keyboard DOS call will probably use it as a temporary buffer.

In theory stacks do need instancing because VMM32 allows multiple threads to be in DOS while OS/90 explicitly does not. That means if I tried an alternative method of instancing in OS/90 for FreeDOS (ignoring license issues ofc) it may very well not work in Windows because it may expect those stacks to be VM-local.

It seems cleaner but the cost is paid in slower and more expensive instancing and it delivers little in terms of performance, plus it required a lot of hacks in order for multi-threaded real mode system code to work reliably back then. I think IFSHLP checked INT 21H for hooks to inserts critical sections or something like that. OS/90 avoids this with no loss.

## Other DOS kernels will instance a lot too

They will assume that stacks need to be instanced. If they are compliant with the standard form of the DOS DS they should have them at fixed offsets, which allows me to negate them from the region.

Anyway, I will write a more proper program, make a floppy image, and try to run it in emulators.

Results will likely be much the same. I don't know what FreeDOS used as documentation but I have to be very carefuly if I decide to use it.

Technically, it should be fine, since interfaces are not covered by copyright.

It is likely that I will need to write my own instance tables and get a more accurate picture of what I need to instance. It should NOT be that large.

The stack areas are useless to replicate and quite massive. OS/90 will only let one program access real mode at once and critical sections will basically be implicit. DOS will switch to its internal stacks every time it is entered and have complete control while in SV86.

The algorithm used for SV86 should be sound. Even if it is being called multiple times, it is fine, since it is also exiting.

IDK I have to think about it.

Okay, consider a case where it is using one of these internal stack regions. Then it calls a 32-bit handler and that one then uses SV86.

As far our context goes, it is fine. But there is one critical detail.

SV86 itself must be locked and only one thread can access it. It is not really a "lock" but rather a resource that has a single owner.

This lock must occur when servicing any and all INT calls and SV86 is used. All other threads must wait until the current ones finishes.

> This is a very important detail!

# 2 August 2026

It would be a recursive mutex that is locked every time SV86 is accessed....

No! It should remain locked from the moment SV86 is used all the way to completion. By that I mean at a function like INTxH rather than the recursive implementation.

> Consider the possibility of deadlock

## Locking SV86 mode

SV86 cannot be used by more than one thread at once. Not only that, it also only be used by one thread and must render a service to the client, and when finished, only then can it allow other threads to use SV86.

We don't want to lock SV86 if it isn't necessary to do so, only when it is first used, and then it remains locked until the service is completed.

I think the best way is a counter but it is immediately reset to zero on completion.

This should be sound. Stacks regions are a shared resource but the OS syncrhonizes them by ensuring that one thread and one service call is using it.

Actually, no counting is needed. I can perform an atomic OR operation.

Normally, a mutex does not allow being locked more than once. That is generally a software error.

> Can I avoid instancing the CDS entirely? It interferes heavily with LFN support and adding LFN and longer paths for software that uses the proper API. In fact, I don't really want

There are a number of internal redirector-related calls.

Some of these functions reference the SDA and use its data as parameters. I don't think eliminating the CDS is actually a good idea. Maintaining it does not seem to be part of the redirector.

That is used for UNC paths.

Writing a redirector FS is very difficult. I will have to do it, but with FAT because DOS cannot ever be allowed to access the disk directly.

## Current directory of a drive

DOS 2.0 stored a 64-byte ASCIIZ string for each drive, but this doesn't exist for newer versions. 4.0+ used the newer format.

> I could also just eliminate drive C and above and use the custom drivers, but there are edge cases. Not really though.
> Really? It is probabilistic. A simple thought experiment is that DOS can access the filesystem on its own which is potentially dangerous.
> Using the redirector is the only safe way. Each drive should be redirected, preferably even without FAT drivers so that adding filesystems can be done in PM by other drivers. ISO and High Sierra will also be needed at some point.

> IDK about this. DOS is fairly real-time and doesn't really access the disk unless told to. There is, however, the issue of disk caching programs doing things like delayed write and whatnot, which probably wouldn't work since IRQ#0 isn't redirected.

ChatGPT says that windows used something called IFSMGR.VXD to trap access to the DOS FS (and maybe provide 32-bit interfaces for Win32) and then it would pass it to a proper driver.

I supposes IFSMGR had a call interface to directly initiate FS calls without using INT 21H (even though that was extended).

So OS/90 will probably need to do the same thing and use the redirector. It may be poorly documented, but it is the only way to be sure. I will do a write-up on the interface.

> I should write references to this journal in source code.

ChatGPT claims that every drive gets a CDS, but I am not so sure.

## Allocating memory for DMA and INT 13H disk transfers

INT 13H is likely to use DMA transfers for floppy drives so it needs physical addresses to operate on.

The most likely options is the UMA although the space will be limited because it is currently used for interrupt reflection and initialization pages. 57,328 bytes should be available though.

The XMS spec strongly recommends against doing disk transfers to the HMA, but that is because of the A20 gate.

Another note is that I will need space for real mode callbacks.

DPMI calls for at least 16 real mode callbacks. These are often used for interrupt handlers so that an IRQ can be sent to protected mode when the program is currently in real mode.

Translation is a necessary feature for True DPMI as well, and it requires splitting 32-bit sized operations into chunks of the buffer's size.

## Real mode callbacks

OS/90 will only support INT calls as a way of making any kind of request to the system, which is fine. There are, however, exceptions like XMS and a few other interfaces which use far calls.

## Current Directory Structure Array

The DOS data segment has an MCB-like structure that allows identifying the CDS structures. It is hard to find in FreeDOS source code because it is dynamically allocated.

The list of lists contains this information. This is defined by lastdrive.

The APIs for instancing do not actually define it for this purpose because it does not have a fixed location, but must be obtained dynamically.

## VxD Compatibility?

In theory, if done right, I can expand the compatibility of OS/90 with an even wider range of existing software if this is done. However, there are major challenges because VMM32 works very differently.

Some sources of issues include:
- Strange way of handling critical sections
- Function-based page hooking
- Multiple address spaces with permanent mirrors
- Making another VM enter a critical section
  - Preemption disable is thread local, OS/90 doesn't do this!
- The VMM is non-reentrant
- Exception handlers can be changed (technically not that bad)
- Global enable and disable of IO port trapping
- Reliance on MS-DOS data structures
- Undocumented API calls that are required to function correctly

So I don't expect OS/90 to ever be able to run Windows 95 or even Windows 3.x in enhanced mode.

The last part is probably the worst. There are probably VMM calls that are undocumented.

Another issue is that even if a VxD does work, it is usually tied to Windows software. Consider video and network drivers. Sound has a chance to work if it is emulation based, but windows had its own interface too.

There are other issues too:
- Multiple threads can service an INT call
- Critical section calls (2A) are meaningful

However, this does make me think about multiple address spaces.

## Multiple address spaces

Because OS/90 has no support for uncommitted memory (this is a permanent decision) there is no reason to give threads more local address space that can maximally be allocated at any given time.

If I have 32M of memory then 8 page tables are needed and would be copied during context switches (or I can allocate a PDE).

I don't think VMM32 allocated multiple PDEs but that's irrelevant.

There will be regions of memory that are shared and it needs to work properly. I may need to implement, for example, a malloc/free API for global memory or DLLs will not be able to maintain pointers indirectly allocated by clients.

That, or do some address space mirror trick that works like a transparent far pointer.

Win16 actually did something like this but with handles. They both returned far pointers when locked but LocalAlloc was relative to the heap assigned to an HINSTANCE, or something like that.

Anyway, the point is that there can be issues when pointers are passed to DLLs and maintained with the expectation that they are valid across threads.

The solution is to simply make the heap global, or make it the default.

Heaps are also meant to be resizeable and have their ranges pre-reserved.

### Advantages

DJGPP programs are quite secure but the rest are NOT. However, the most dangerous memory corruption issues are still possible.

The first page for instance is one of these issues. null pointers are one risk.

### Null pointers

The first page would have to be hooked so that data accesses to divide by zero are caught. Unfortunately, it contains the BDA.

It would have to always be not present and each access needs to be checked for a null data access in 32-bit protected mode.

This can happen, or I can use segmentation for OS/90 programs.

Segmentation is a better idea. That is what DJGPP does.

### Multiple Address Spaces

Anyway, the advantages of multiple address spaces are significantly diminished in OS/90.

# August 3, 2026

## How to redirect the drive

The redirector list I have read about related to network drivers and other things I won't be using. OS/90 will do what MSCDEX does and modify the CDS array.

The CDS is a critical component to all this. DOS accesses it FIRST before it reads anything in the DPB and calls my hooks if it is redirected.

Supporting LFN requires maintaining private state in the VFAT driver. It is very unlikely that LFNDOS will ever work because CDS infromation needs to be instanced, even if technically part of the driver's state.

OS/90 cannot tolerate certain types of system extensions, especially those that maintain private data that isn't reported using the multitasker functions, which is often the case.

MSCDEX should be functional however, because it uses thread-local CDS structures.

## Instance tables

The FreeDOS data segment is very close to the MS-DOS version, and I also have the DR-DOS source code containing it.

Known stack regions should be eliminated from the instancing ranges because they add significant slowdown and are not necessary.

> One header with all prototypes? This reduces the overhead when compiling. It makes it easier to find where functions are implemented without having to do global searches.

## FreeDOS implementation

Most of the parameters are in the SDA. This means it isn't a great source of documentation.

## Necessary right now?

I could make IFS a driver, although most people will want to use it, and it needs to hook into the initialization process somewhat. I think the kernel should implement IFS.

## The SDA

DOS is allowed to access things outside the SDA. For this it enables a critical section so that it doesn't have its other state swapped or cause torn access to unswapped data.

In OS/90 critical sections will be implicit.

There are things outside the SDA that are instanced. Memory control related information is NOT because it will always remain consistent, and the DOS multitask region will be at a fixed position with a reserved MCB entry.

The CDS array is one example of non-SDA information that is instanced.

Drivers like ANSI.SYS may need instancing though. I think the DOSMGR support call reports the locations of drivers.

I wouldn't instance drivers though, since this can cause problems with block devices and whatnot. ANSI.SYS services should be provided by the OS instead.

There are many TSRs and drivers which access global data and sometimes it can cause problems.

The stack regions in the SDA are well-defined with exact sizes. They should be removed from instance data on startup.

A total of 1,099 bytes are used for stacks and do not need instancing.

There are also buffers for file names which are 128 bytes (large than a path for some reason).

## FreeDOS additions to the SDA and how to handle

Buffers related to the file name likely do not need to be instanced, since they are rarely expected to be valid between INT 21H calls.

Technically, this is conveyed by the type of swappable region. Some fields are swap always and others are swap in DOS.

Consider:
```
1Ah	WORD	value of AX on call to INT 21
```

This is never valid between INT 21H calls, so it never has to be swapped. This is a very important detail, but the good thing is no immediate harm is done by swapping it.

Fields that are called swap-always are valid across calls are are legitimately global state. For example, the current PSP.

Only swap-always regions need to be instanced. Stacks are not considered a part of this area. OS/90 will already synchronize access to swap-indos regions.

While those regions are valid between calls, the successing SV86 calls will be in a local critical section and will not be interfered with until a service is completed.

Time and date are in the swap-indos region.

FreeDOS has additional private stack areas that are larger than the standard ones but it won't matter.

## How large is the swapalways?

I will write a small program to find out the size.

> Because the swappable data area is not context switched, the kernel must use it by calling a function to ensure the right one is loaded.
> Should each thread get its own PSP? If not, we might have a strange situation where they technically instance the PSP segment but multiple DOS programs can be subprocesses of one parent process. It would require special support.

# 4 August 2026

## Floating point unit

OS/90 will require a floating point unit, but it will support the 287 as well and implement detection for it as well.

CR0 must be localized to threads but the switching can use lazy methods along with the FPU context itself.

The difference between the 287 and the 387 is the handling of negative infinity. I do have to detect it.

Additionally, I need to do CPU detection. The best way is to use the invalid opcode excepction until it is confirmed that CPUID is supported, which was added to the Pentium and some 486 processors (existence of CPUID should be confirmed by executing it if necessary).

The CPUID instruction can be detected by toggling the ID bit in CPUID. It does not confirm a pentium though, since there are 486 processors that implemented it and won't have Pentium-only instructions.

The only way to confirm a pentium is to use CMPXCHG8B, while for 486 the align check flag can be used.

It is already known to be a 386 processor if it booted into OS/90. If it allows AC to be toggled (it does nothing in ring-0 by the way) then it's a 486.

If it does exist though, we can check if the CPU is a 486 or pentium. If not, we stop at it being a 486.

I found these lines in the DOSBox-x CPU emulation code:
```
		if (CPU_ArchitectureType>=CPU_ARCHTYPE_486NEW) CPU_extflags_toggle=(FLAG_ID|FLAG_AC);
		else if (CPU_ArchitectureType>=CPU_ARCHTYPE_486OLD) CPU_extflags_toggle=FLAG_AC;
		else CPU_extflags_toggle=0;
```

Newer ones allow the ID and AC bit to be toggled, older 486 models only allow AC, but it does work as expected.

So it can be done without trapping.

## CPU detection

I wrote a routine to do this, although it will need testing on actual hardware.

## SDA

The DOS 4.0 SDA call does not work on Windows 95, so I suppose it is specific to DOS 4.0. However, the other call probably works and gives the correct address, which can allow for wider compatibility (hopefully).

### Meaning of swapping

DOS has data that is valid between INT 21H calls are data that is valid only while DOS is running.

An example could be the cluster related fields. These always have to stay valid. They could be swapped, but doing so while DOS is currently running is potentially dangerous.

I don't think it matters. Swapalways is 32 bytes long, which is 8 double words. It gets copied any time DOS is entered or it needs to be accessed by kernel.

## VFS

Because DOS does not recognize drives which have no CDS entry, it is possible to vanish entire drives, but the first two are expected to be there because they are floppy drives.

If the drive does not exist, DOS will just not ever access it. It can be made to forget it ever existed.

I think Novell did something like this for its network drivers, where non-existent drives could be processed with front-end hooks, because DOS has no chance to ever access it.

However, eliminating the drive entirely may be complicated.

Is it though? Changing LASTDRIVE should completely eliminate it. DOS will never access above it.

Floppy drives can use the network redirector to implement it, but the rest of the drives can use a fully 32-bit interface that hooks INT 21h directly.

### This cannot work

DOS assumes that it can always access the boot drive and doesn't expect lastdrive to change. It will have opened buffers and other structures.

It can work for drive letters that are higher than lastdrive (which is a good idea anyway) but certainly not for the boot drive.

So network redirection is the way to go.

It only needs to happen for drives that will use non-legacy drivers.

The FAT driver will be very important. I plan to use extensive caching and other optimizations, which will be very important for OS/90 as a retro development platform.

## What to do next

I need to finalize the bootloader changes.

OS/90 will allocate the largest possible extended memory block. I may have a way of allocating additional memory that could result from fragmentation, but that will be done in the kernel, and would require calling the real XMS (not the emulated one).

Usually XMS blocks are allocated in very large chunks, but that isn't always the case, especially if previously executed DPMI applications allocate memory.

Some XMS drivers such as FDXMS (there are different versions of it) and the original HIMEM (source code was released by Microsoft, I believe) have an API that provides a handle array with the sizes and lock counts.

I think it will be enough for now.

## Time slice length

A ten ms timeslice would be one microsecond. It would decrease the slowdown from constant task switching, which is worsened by the BIOS data area instancing (not the whole thing but still matters) and INT 21h will cause more switching of instances with a higher frequency.

What was the smallest time slice length in Win386?

It was 1 ms, but often adjusted by drivers and the system software itself.

I may reconsider the round robin approach, then. 1 ms is still a very low priority. It was probably not used often in practice.

> I should really consider the ideas of thread priority and background/foreground/focus which VMM does have.

In general, when the user is focused on a window, the application that they are focusing on should enter the foreground.

Priority as a concept should be based on the order in which background threads lose time slices, and slices should be a limited resource representing a fixed period of time, like a second.

> I should return to the previous method, and add a sorted thread priority table.

Threads can be assigned priority based on things that the software knows about. Foreground threads should exist as a concept.

Sometimes it is desireable to have threads suspend when they are in background. Windows 3.0 did this by default with DOS VMs, so other ones would stop running. After all, a text editor for example does not need to do anything if it's in background. Only the UI knows this.

> Variable for current time slice count?

## Implementing priority

One interpretation of priority is that the lowest priority threads should be a providers of time slices to higher priority ones.

Based on my reading of the Win386 documents, it seems that it works essentially like time slices in the earlier scheduler, but priority is more of a scale than the exact time.

So if I make 1000 the maximum priority (basically exlusive?) or rather 999, then the idea can be that threads with the same priority run for the same length of time, and higher priority threads run longer.

> Remember that what VMM32 did does not necessarily apply to OS/90. But some concepts are important, especially the idea of a background task.

# 5 Aug 2026

## XMS

I do not need to use a callback table to implement XMS, but instead I can patch the location and make an INT call.

## Device tree?

I could have a device tree and then let devices own resources.

This can allow users to look at the resource assignments and also issue requests to restart or enable/disable the device, or find out what driver is responsible for it (the one that controls it).

Thus I need to have a concept of a controlling bus driver, a unique identifier, user-readable name, and the driver responsible for servicing the device.

Resources can then be allocated by drivers and assigned to either themselves, or by the kernel PnP support, as well as the user's deliberate resource reservations.

Regardless, I would expect PnP and non-PnP drivers to report the devices that are confirmed to exist and their resources, fixed or otherwise.

Resources should be reassignable if possible, but can be configured to be completely non-configurable or require negotiating with othe drivers.

I would prefer resource assignment to be automatic if possible, requiring little input from drivers.

Some devices have limited configurability for cost-reduction or legacy compatibility. For example, an ISA card that implements missing COM or parallel ports. I am not sure why something like this would even be PnP to begin with. But the OS could take measures to give it one of the possible locations. That requires knowing which devices owns it, and consequently the bus/device drivers and possible resources.

The driver needs to be notified if resources need to be reassigned. This is an implementation detail.

Non-configurable devices must take precedent because they cannot be reliably disabled and are often critical in system operations (e.g. mainboard devices).

If non-configurable resources cannot be reserved, then PnP devices should be uninstalled and fully disabled.

The issue with negotiation is potentially recursive calling of the driver event chain, which I want to avoid.

> No? We will only allocate another resource that can serve the PnP device.
> Yes, but if more than one device is affected, we would have to send more than one request. This will be done sequentially.

> While PnP is unavailable on some very old systems, OS/90 will still have an active PnP manager. ISA PnP also does work on systems that have no PnP BIOS but it requires doing serial isolation while not knowing where the read data port is located.

## ISA PnP cards in a non-PnP system

Usually the card would be jumpered to not use PnP at all. Drivers exist that recognize PnP cards and initialize them correctly, perhaps with some conflict resolution.

The read/write data port should technically exist and be accessible, but it would require unsafe probing.

> I will check the specification. This is not an idea situation, though. It would have to assume the user configured everything safely, and need tables to blacklist standard resources.

## PCI Last Bus

It is possible to avoid having to scan every bus by calling a function provided by the PCI BIOS, which can be called from real mode or protected mode (I will use V86).

This will be useful, but not all computers support it. The other issue is the configuration mechanism.

The BIOS call should be the only way to know for sure PCI exists at all.

The BIOS spec was introduced in 1992 so it should be present.

The issue may be with losing hot-swappable device support, which PCMCIA used.

PCMCIA was a special type of bus and it may have used PCI, but it also had BIOS routines to manage it and some other concepts. They also were hot pluggable.

It seems they were actually implemented as a multifunction PCI device with each device getting a configuration space. Bridges should be expected to operate like this, and any other multifunction device.

This means things get complicated with either a hierarchical bus design or instead making it a simple subordinate device and registering the CardBus as another bus (I will do that).

Regardless, the PCI bus driver does not need to scan the functions of bridges.

## PnP as a separate driver

This can be done and is a good idea for computers that are not PnP or don't have any PnP hardware attached.

# 6 August 2026

## Scheduler changes

- 1 ms time slices are acceptable, but that does not mean every thread switches in that amount of time.
- Priority needs to exist as a concept
- Scheduler can progressively collect information about IO and idling and alter time slices based on this.
- Background and foreground must exist as concepts. Foreground threads are the ones directly interacting with the user.

> Time slice table with the counts?
> Thread reference table, thread timeslice table

## Maximum threads

I should consider the HMA for this, since it is allocated and should be maximally used, but it may be used for a DMA buffer.

## The HMA, DMA buffer, etc.

DMA transfers can use up to 64K bytes, so placing a DMA buffer is the HMA is not possible. Usually, nothing uses that much.

Having more than one buffer is sometimes desireable.

DMA is actually its own separate problem

## DMA and contention

Legacy drivers are allowed to directly access DMA without virtualization. I could lock SV86 to prevent this, but it raises the risk of deadlock.

I don't think that is necessary, since SV86 is still allowed to exit T1 and enter T2, where port IO can be similated.

Accessing a port in this context can be thought of as an exit, but it will not be conveyed directly to the wrapper function.

Okay, but only one thread is ever allowed to access SV86 and holds it until a service is done.

The issue is that we will be in T1 within an exception context, and while it is posible to go into T2, we must avoid reentrance of EnterV86.

Holding a lock such as for the DMA controller is not possible in T1.

EnterV86 is explicitly non-reentant because it does use global state to store return information. Whether INT is redundant because it already calls a non-reentrant function.

Technically, reentrance is more complicated than that. INTxH can be reentrant until it calls EnterV86.

> Come up with a fail case if possible

This isn't really that hard. I should change the SV86 trap/emulate code so that it uses the IOPB to blacklist the DMA controller and pretend to invoke an interrupt using the call mechanism I wrote earlier through INT 0FEh.

## Implementing the floppy/ATA drivers

This applies to both but the floppy controller is left in a very poor state by the BIOS and needs to be reconfigured.

> The solution is to reset the drive, either with DOS or the BIOS.

I will need to acquire a real computer for proper driver development. DMA programming will be complicated since it requires syncrhonization, although I will probably lock the entire thing to prevent a race.

The ideal would be:
- i486DX
- 8M+ or memory
- ATA disk
- PnP BIOS support
- ISA and maybe PCI slots

However, the i486 is considered vintage and could be expensive, unless I ask someone I know.

# 7 August 2026

## Is A20 a problem?

EXEPACK made use of address wraparound, which creates a rather severe problem, since it was widely used.

The wraparound behavior requires page table manipulation on the entire HMA space.

EXEPACK gave us the infamous "Packed file is corrupt" message. It took some time for Microsoft to find out what it was. Different possibilities were considered, like bugs in the compression algorithm.

It was fixed though, and probably the only major issue with A20.

Most software is unaffected, and if compressed with a really old EXEPACK, it can always be decompressed and done again with an updated version.

So no A20 gate support will be added. Interfaces in XMS that use it will simulate it being on or off accurately but it won't do anything.

## Load kernel in HMA?

Higher half kernel serves little purpose in a single address space OS.

The only limitation is that I hav 65520 bytes to use for the kernel, and a lot of it is already in use. In fact, a quite severe amount is already planned.

Threads will be hardcoded since MM will not be ready to allocate their space. I don't think 256 of them is necessary, 80 should be more than enough.

I am confident this can be done, even with full DPMI support. But I have to be more careful with space.

Currently I have the following structures:
- Init page tables: 8K (reclaimable, not usable for code though)
- IDT: 2K
  - I can shrink it and use exceptions to handle higher calls.
    It can be done, and maybe I should change the syscall vector.
- GDT: 72 bytes
- LDT: 1K
- V86 handler array: 8 * 256 = 2K
- Thread_t array: around 8-10K

The initialization stack doesn't have to be part of the kernel memory image, and even then, the cost is low.

The thread array does not have to be that large either. The true size is 120 bytes or so.

There will be 15 threads used for IRQ routing. I am looking for about 72 threads.

So 8.6K.

The total: 20,480 bytes are used. The largest is the thread array.

Compressing the IDT is possible but it won't save much.

Is there a reason why I am doing "DOS multithreading"? DOS programs were essentially never written that way, although threading libraries did exist, which will not use OS/90 services anyway.

DOS essentially gives the program the impression that it owns the entire computer. Adding threads makes everything considerably more complicated. DOS programs also never expect to communicate with other ones too.

It makes little difference, though. The Thread_t structure is still quite large.

The initial page tables are an issue though. They are very large. 8K is the accurate size because now only one is needed (currently). More are obviously needed for extra memory, and each user thread will get its own.

OS/90 will have C library functions that will add considerably to the size, and I also need to export symbols to drivers.

Freestanding string functions can technically be statically linked since not all of them will be used, and the cost is quite minimal. For most programs, hardly more than 200 bytes since they will rarely be used. printf will be used though, and it is about 6K in size.

## Threads and resource ownership

The DOS context in my case will be 32-bytes of swapalways information, a large LASTDRIVE structure, and some book-keeping information about the UMA and other things.

I think threads will be based on forking. Some things like instance information are thread-local even if switched lazily (when INT 20h/21h is called).

Things like real mode callbacks and other information like that would simply be replicated. Other resources such as LDT entries may be shared or copied, but sharing would require maintaining counts. Copies are a better idea.

I suppose OS/90 could support a fork system call.

## Files and stdio

Front end hooks will obviously be used, but DOS does communicate through the console at time to give certain error messages (e.g. abort/retry/fail). It will not call INT 21H to do this.

I suppose just virtualize the CON driver. Special file handles are feasible but not necessary for localizing the program output.

Redirecting to a file or maybe a pipe would require more robust hooking, or using invalid handles that only PM recognizes.

DOS returns an invalid handle error code, so I could use 0x8000 and above as handles reserved for fully 32-bit handle-addressed objects, particluarly pipes. DOS can never access more than 256.

A solution to the unavoidable low-hooks is to simply hook things that are already invisible to DOS. Drive letters that are above LASTDRIVE, handles that always invalid, and so on.

DOS actually does support more than 256 files but the JFT isn't designed for it. Regardless, handles above 255 are always available for hooking so long as the whole stack operating on it is purely 32-bit. This can be the case for pipes.

However, this prevents directing proper DOS files into the pipes. So no.

INT 10H functions used for text output need to be hooked mainly for performance since the BDA will be functional.

## Bootloader and kernel redesign

The current bootloader will change quite a bit. It will just load the kernel image directly. IDK if there are problems with pointing IO to the HMA. XMS warns against this, but it is probably because A20 could cause it to catastrophically wrap around. A20 will remain enabled though, so it should be fine.

XMS allocation will instead be done by the memory manager. No more 15M limitations either, gaining the advantages of E820 on newer systems and eliminating the need to do manual detection.

The initial page tables may cause a size issue.

45,040 bytes are left.

While the HMA does only reserves 65520 bytes in real mode, it technically adds up to 65536 bytes in XMS. There should be 16 bytes after it that are accessible. I should check the specification though.

The kernel image does not need to be 4K-granular anymore, so it isn't a major problem. Code should be separate from data for memory protection to work.

I have about 40K of memory left for additional, text, data, and bss. I should selectively size optimize less important functions.

> Far pointers to data located in the HMA cannot be passed to DOS. DOS normalizes any pointer which is passed into it. This will cause data addresses in the HMA to be invalidated.

Why does XMS 3.0 say this? It might be a mistake. There is no sign that DOS normalizes pointers passed to it. I also wrote a test that confirmed exactly this. I disabled the A20 gate, wrote hello world to the HMA, and it worked just fine.

I don't know about MS-DOS though. I should re-write the test program.

> I actually have an MS-DOS copy installed somewhere.

It is actually possible that the program I wrote before corrupted memory and that is the reason why it worked. I need to deliberately ensure that the A20 gate is enabled, and I guess I have to hope DOS doesn't enable it on its own.

## XMS is WRONG

It is wrong. DOS doesn't care about the A20 state and never did. XMS exists specifically to manage this state.

For some reason the first two characters get corrupted. Not sure why. I should fix it just to be sure.

BTW the error checking is wrong and possibly corrupted memory because DOS was loaded high. The checking worked differently (maybe a bug or other abberation?) on real MS-DOS.

I cannot get this test program to work correctly. For some reason the first two bytes get corrupted and I think it is my code that is responsible. I want to give up, but if I can't fix this I also can't fix the bootloader.

Some is deeply wrong with it. It is loading a 0xFF character for some reason.

I have no clue. Maybe it is an error with the assembler. I explicitly loaded the first character and it still did this.

Okay, it is fixed now, but for some reason I had to reorder the temp XMS variable. Very strange, possibly an assembler issue? Maybe I should update.

I have 3.01 and the newest version is 3.02.

# 8 August 2026

I build NASM 3.02. Hopefully it has no problem.

It was a bug in my code. I overwrote the string with the far call segment because it was only 16-bit.

## Switching to the HMA Kernel

Not too much changes, but a few of the structures are more intuitive to define, since they are just variables now.

V86 for example still requires switching to a real mode stack (usually just the caller's if process is already in real mode).

DMA buffers cannot exist in the HMA anyway because although it is accessible it isn't large enough. Each buffer can be 64K.

Only the FDC uses DMA in the ISA architecture, the sound blaster, and maybe ECP-enabled LPT ports.

## DMA buffers

DMA buffers must be contiguous and possibly within the 24-bit addressible range.

To ensure a high chance that one is available, computers with more than 14M of extended memory need a different method of allocation. Higher memory should always be prefered so that the drivers or maybe VDS clients (when I add that) can allocate it with a high degree of certainty.

## The floppy drive

OSDev says there are three modes, AT, PS/2, and model 30 (technically a PS/2 as well).

I have to use AT mode then. The Compaq Deskpro 386 and some other 386 and maybe even 486 computers perhaps had not achieved PS/2 compatibility yet.

> The PS/2 was introduced in 1987 though. Regardless, the Deskpro 386 predates it and was a 386 machine. It was only AT-compatible.

The Deskpro used the NEC mu PD765 which was also produced by Intel as the 8272A. The PS/2 and model 30 used something newer.

The newest FDC can emulate the previous versions. If there are no issues with higher density media, then everything should be done with AT mode.

> Maybe make each standard driver large C files in one folder "STDDRV"

I will probably keep drivers in their own folder. Anything currently in SRC is part of the base system and a necessary dependency.

Drivers will be entirely optional, although obviously prefered or required for certain software, at least that is the idea.

They will mostly be implemented in single files, if done right, and their calling method will be universal through the block device interface.

I won't be developing IO drivers unless I have a real computer.

## Interrupt routing

> Changing the mode requires sync with the scheduler for correct switching

> I could perhaps separate save and restore components for reduced memory usage at a small cost.

An IRQ can be serviced in the following ways:
- Low-level handler (T0i context)
- Thread dispatch (T2 context)
- Sent to DOS program/thread, physical
- Same as before but virtualized

Unclaimed interrupt vectors can be used by ring-3 programs through threaded dispatch, although it is a bit more complicated. OS/90 will provide its own routing handlers for this.

The actual handler may look like this:
```
void ThreadISR(int* trigger_flag, int *irq_level)
{
    TID tid = INVALID_THREAD;

    rep:

    if (!(*trigger_flag))
        ThYield();

    if ((tid = IsrHandledBySecondThread()) == VALID_THREAD)
    {
        SimulateDosIRQ(tid, *irq_level);
    }

    ThYield();

    goto rep;
}
```

> The trigger flag probably has to be atomic. The IRQ that caused it must also be masked so that it isn't recieved again.

Can an exception be caused while context switching?
Not really. Memory will be paged in by the normal flow of execution. However, I will need a way to detect this in the page fault handler.

## Memory handles and allocation

How exactly are memory handles supposed to be implemented? All memory must have a thread owner or it is kernel-owned (maybe it can be driver-owned?).

It is will use the exchanging trick I mentioned earlier. However, maintaining a linked list in combination with swapping entries is complicated and makes the benefits not really worthwhile.

I should also be able to discard pages at arbitrary locations, maybe with the exceptions of real mode memory although I can support it as a special case (since that address space is multiplexed).

I think the original idea was to base allocation on address spaces alone, like malloc and realloc (though without moving them in space). Using handles means the handle must describe the entire structure of the allocation, which isn't what I want for performance reasons.

> I could use a "hash table" to maintain the allocations, but also the ability to free them iteratively at low cost. The swap method would require repeated references, although several can be freed at once without problems (there is a way). The only issue is artificial limitations.
> The earlier chain method had no such problem, although I could use that and also a free list (same idea with malloc).
> Freeing is also easier if the list is static and objects are unmoving, since I can obtain the physical address of any virtual address and unmap it.

The process of allocation can still rely on splitting, merging, and other things, if it has the linking to do it, but keeping them contiguous never matters. So they can be completely disjoint in space yet be linked to each other, just like before, but with proper sizes attached. The free list in this case is actually useful.

Where did I get the idea that they map directly to virtual addresses? They do, just not immediately, unless the address is stored, which is more work but still doable.

A single contiguous region could have a record format with:
- 12-bit size, next, prev

I can limit the number of allocations, I went over this before, it is no problem. It has nothing to do with the size.

So it can instead be:
- 12-bit size
- 10-bit next
- 10-bit prev

This still imposes a theoretical limitation of 1024 total segments of extended memory within the ISA 24-bit range. Failing allocations even if there is enough RAM is unacceptable.

I can instead use a less optimally aligned structure but one that will work fine regardless.

```
size: 12;
next: 12;
prev: 12;
vaddr:20;
```

I would normally want to separate the virtual address since it isn't needed during allocation while all of them are needed for freeing.

> Why would it have a virtual address? To free its mapping. But does this structure actually maintain the true locations of memory? It should. The pointers are irrelevant. Getting their physical address, if needed, can be done using the mapped virtual address, although the chain does not need to be mapped, and in that case, there could be issues.

Yes, how would I generate the page table entries? Storing its physical address is expensive, but so is calculating it in real time.

# 9 August 2026

I mentioned earlier that the scheduler can use separate save and restore routines to avoid having to write 9 context switch routines and using valuable space in the kernel. It takes more space than it appears.

This also makes it easier to use self-modifying code. I can use this to improve performance on the 486 which penalizes certain addressing modes.

I will have 3 savers and 3 restorers.

Anyway, the 486 penalizes instructions that use relative addressing.

So `mov eax,[ebx+4]` is slower than `mov eax,[offset]` assuming the offset points to the same thing as `ebx+4`.

ChatGPT says this only applies to SIB modes. So this is probably not worth it.

It takes 141 clocks to fully complete the INT/IRET cycle on the 386. There isn't anything that can be done about this. However, not every interrupt will cause a context switch. Some will only update the timestamp.

Regardless, I am confident that context switching will be very optimized.

## Memory manager

Finding the physical addresses of a page is probably more important than the virtual address, which is not always valid. The page table give the physical address, and I would need to look it up.

It is not easy to calculate, though, unless I add more pointers for the last and previous in contiguous space rather than allocation chains. This was the advantage of the earlier method.

The earlier idea was of course to use a FAT-style approach where blocks do map to physical locations in O(1). Freeing also becomes simple.

The free list can be helpful in this case so that chains can be reused without linear time scanning.

Header frames should be marked so that memory handles can be checked for validity.

The basic functions should be implemented for the 24-bit range with 16-bit index fields and something else for the rest. Using 32-bit entries for the extended alloc table means the PCID is limited to 14 bits, which means 16384 threads maximum. Not a serious limitation, and the OS won't even support so many in practice.

I have 3931 threads active on my Mac with the browser and VSCode open. I think 12-bit is fine too, and I may need tag bits anyway.

Can a 32-bit chain entry be sufficient?

OS/90 will support however much memory the system itself can. The PCI memory hole presents a problem but mostly for newer devices, since many don't implement 64-bit BARs and are forced to exist in the lower address space. VRAM and other information are often memory mapped.

This is a feature of the PCI bus and the devices attached to it, nothing else really. There is also no official standard on what state the PCI bus will be left in, but it could be assumed that they will generally use physical address 0xC0000000 as the base of resource allocations.

The BIOS already assigns resources, but there are many bugs out there, so OS/90 will have to allocate and reassign all of them, but I have to be careful about legacy devices that are connected to the PCI bus.

IO port aliasing can be compensated for by turning on a special bit in the PCI to ISA bridge device. If I can find a reference to confirm what I am reading, this should be enabled or use of resources will be highly inefficient.

The ISA bridge is not required though. Computers are free to not implement it, or rather do it transparently to the OS.

It looks like there is no standardized interface, but there were a few chipset-specific ones: Intel, AMD, and a few others with few conventions.

Disabling aliasing is an intel-specific feature. It should be enabled. PCI does also have a method of reporting non-configurable resources, such as VGA and IDE (though most IDE controllers are reconfigurable).

Specifically, what I read is about the ICH family, which was updated in 2007. More relevant information can be found about specific chipsets.

Aliasing is very problematic and can in theory cause conficts with the PCI configuration registers, and if CFG mechanism 2 is used, substantial port space is taken up by the PCI root complex.

A southbridge chip implements the ISA bridge. The PIIX is one commonly used one.

The bridge can be programmed to route fixed ISA interrupts.

12-bit decode is needed for the PCI control registers. I highly doubt that the PCI bus will allow it to alias though. Maybe the standard says something.

This makes PnP complicated now, because there are IO ports which do not have a risk of aliasing.

Aside from this, which is architectural since PCI handles configuration cycles as a totally different thing, there is technically no way to be sure that anything above 1023 won't have aliasing problems. OS/90 shouldn't allocate any ports above that.

EXCEPT PCI because it handles IO first.

> Possibly. This is called subtractive decode on the side of the ISA bridge.

As long as PCI BARs don't directly overlap legacy ranges, the ISA bridge won't claim the transaction. VGA and IDE ranges get special treatment under the PCI spec and the rules are a bit complicated, so it is best to be careful with it.

PnP ISA allows for 16-bit decode but 10-bit decode devices make this infeasible. 10-bit ranges can be reserved solely for ISA devices and anything higher can safely go to any bus architecture that handles 16-bit decode. IDK about the MCA bus but PCI always uses 16-bit ports.

MCA did allow conflicts to happen but it could be configured to avoid them entirely from what I gather. There is actually a PCI-to-MCA bridge, as well as a really complex PCI-to-VLB.

VLB is just an extension to ISA (it uses most of the same pins) and is completely tied to the 486 bus. It does not have configuration data.

There is also EISA which was successful on the server market, but it is a very complex bus and not many emulators implement it.

I should leave future OS/90 "enthusiasts" to develop support for these buses since I doubt that I will have hardware to test them on. PCI was the most common 32-bit bus and is accurately emulated.

## Bootloader

The bootloader is capable of performing most initialization functions because it has direct access to the kernel image with no XMS moves. It can load the GDT or initial page tables directly, for instance, perhaps without having to initialize them either.

It could also embed the kernel image and use compression to reduce the file size if I use EXEPACK. The kernel won't be more than 50K or so, which is acceptable. However, COM files cannot easily be compressed and NASM does not natively support the MZ format.

FASM will not work on newer versions of macOS. It does assemble as a 64-bit x86 program IIRC.

NASM has a package available for MZ files.

There is also UASM which supports MZ as an output format, but it is MASM style. It is not well maintained though, but JWasm is yet another alternative. Because both are written in C they can run directly on macOS. Both support direct MZ output.

It is not a problem to add one assembler to the toolchain. Source code also indicates that it supports incbin by default.

JWasm supports the DJGPP COFF format but it may not be adequately tested, and I do not want to port NASM code to it. I will only use JWASM for the bootloader.

## 8-bit ISA

Did this have a problem with address decode? They only had 20 bits of addressing space.

I doubt it. The chipset could be intelligent about it, just as with move than 15M of extended memory and possible collisions with the 24-bit addressing space.

The chipset wouldn't sent it to 8-bit slots. Also, PnP cards are probably universally 24-bit since they are explicitly based on the "AT bus" which is 16-bit.

# 10 August 2026

The bootloader will have to be significantly modified, almost rewritten.

Technically initializing the page tables is best kept in the bootloader. Anything initialization related that can be put there should be, since it will only be done once and the bootloader memory is discarded.

Remapping the PIC can also be moved.

## Decode of the ISA PnP registers

Technically these don't have to be in the motherboard. Each card can implement them and respond to commands that move it, but only respond to configuration updates by comparing the selected CSN with its own. This requires serial isolation.

OS/90 cannot redo serial isolation because a legacy driver could have already depended on the resources of a PnP ISA card that it also identifies by a BIOS-assigned CSN.

CSNs also exist for mainboard devices but they do not go through serial isolation.

The motherboard devices are essentially part of their own bus, but they do technically share CSNs. I could combine them as an PnP ISA bus, but resources need to be reserved for MB devices by the PnP manager. So I guess devices will be added later to the "ISA" bus.

ISA exists at some level in nearly every x86 computer, even those with UEFI only, where it is implemented with LPC and bridged with PCI.

Anyway, PnP ISA cards do not actually need system software to support PnP at all, since they all implement the mechanism to read/write configuration data. The only issue is that we would have to find where the write data port is, which is usually known by the BIOS, or reassign it and be sure there are no conflicts (there is a way of checking for any).

IDK why they developed PnP ISA at all. PCI already existed and could not have been too expensive to adopt that for plug-and-play systems. The ISA bus for old hardware, so why would manufacturers make ISA cards when they can make PCI cards? Cost reduction?

## PnP ISA without PnP BIOS

The issue is that this requires the user to manually configure resources and give it to drivers.

> I could have a configuration utility that performs detection and creates resource information based on the buses available, such as "legacy" PnP codes. The PnP manager and bus drivers can just be responsible for providing the necessary plug-ins to whatever manages the on-disk configuration data.

So configuration could be some binary format that has records resembling:
```
Device:
  Bus: PCI
  Integer ID code: 8086:265C
  Resource 1:
    16-bit memory, 32-bit decode:
      0xC0001000
```

This is an theoretical Intel USB 2.0 controller. PCI devices are defined to use resources by BAR index, but local index depending on memory/port may be better for interoperability with ISA. Or, resources can be looked up by their size, alignment, bitness, and other things. The USB controller uses 16-bit operations only, for instance.

Bitness of memory is something that cannot always be known. PnP ISA gives this information and the operation size doesn't matter than much since drivers usually know the correct size.

Anyway, it is common that devices are removed or inserted. Instead, the user can report such changes when they happen.

The hardware configuration can be a dependency of booting OS/90 if PnP is installed.

This will also handle PnP cards if they are installed into a really old computer with no PnP BIOS support, although updates do exist.

I suppose PnP could work even on a Deskpro, but the process requires manual serial isolation, and that is assuming a DOS driver hasn't already done so, which would need to be detected.

The idea is that there would be a configuration utility executed in DOS or in OS/90 to begin initial detection and generate a file containing the information on every installed device.

Installing new devices should be done by running the configuration utility in pure DOS and reporting forced hardware if any. Then it can look for new ones.

There can be plugins or it can support the buses automatically.

Drivers will look up device opjects with their PNP codes or vendor/product IDs, and the devices will be differentiated as well (they need to get different resources even if the same, but one driver would handle them).

Hopefully, there is no need to ever reconfigure them. However, geographical addressing isn't consistent and for ISA it is completely random because of how isolation works, so the devices still have to be detected at startup but only to obtain their addresses and match to a device record, and of course to load the configuration.

Driver installation will remain fully manual and can be done during or after startup because OS/90 will have dynamic driver loading.

The config utility will be 32-bit and require CWSDPMI in real mode. It will be graphical.

It will show the user:
- UMA configuration
- IO port allocation
- Memory-mapped IO regions
- IRQs that are unused (based on mask register)
  - And possibly the driver/TSR/BIOS rom using it

This avoids wasting time with memory allocation, dynamic lists, and other things that would slow boot time if done repeatedly. Bus scans may be necessary for PCI but that should basically be it.

> Three lines can display the 2K blocks that make up the UMA with 3 64 character segments.

DOSBox-x is suitable for implementing this, but I will test it on 86Box too.

## The project

I will need a "UI" library but a rather simple one with only keyboard input support. It will look like the BIOS.

Features can include:
- Text input fields
- Checkboxes
- Radio buttons
- Popup windows (which can have more of these controls)
- Tab to switch tabs, arrow to move.

Performance optimization won't really matter that much since very few updates will occur, though I could use VGA page flipping to make it fully smooth.

> 4,000 bytes are not that many even on the ISA bus.

# 11 August 2026

## Is a UI necessary?

It can be a totally text-based program.

## ESCD support may be necessary

The ESCD is based on "static allocation" which means the system never changes resource assignment unless the configuration is changed. The issue with setting up the configuration and then updating the resources on boot is that legacy drivers may have performed bus enumeration and already claimed resources, so trying to change them means losing legacy driver compatibility or system failure.

So it is actually better to report to the BIOS which devices need statically allocated resources so that every PnP DOS and OS/90 driver is informed.

It does not report mainboard devices from what I understand, only devices on any bus that must use specific resources unless updated.

The BIOS also uses dynamic configuration so that ISA and PCI cards have generally safe resource assignments, though sometimes there are bugs that cause conflicts.

It is probably impossible to reconfigure anything without a reboot, but that was the goal since yesterday.

If new devices are added, they may need to go into the ESCD if the user choses to deliberately assign them, or if it is to work around a BIOS bug. If a user wants their PCI COM port to use a specific IO address and the BIOS doesn't provide it (or perhaps the numbering is not what they desire) then the ESCD would certainly have to be used so that the BIOS is forced to use certain resources.

DOS drivers make it so that I cannot perform much configuration automatically.

ChapGPT claims that PCI resource assignments (done with virtual slots that are not CSNs) do not map directly to BARs, which isn't bad but kind of defeats the purpose for PCI devices.

It follows the PnP/EISA format. EISA also specified PnP codes which are used by ISA but not PCI.

There are many other PnP specifications, like COM, LPT, and SCSI with use EISA information. The EISA standard alone specifies these, although I think the ISA PnP format is a subset of it.

## How necessary?

Not totally. If I want PnP drivers in real mode to function, then it is necessary. Otherwise... what?

OS/90 isn't supposed to reassign resources unless a conflict is found, which can be resolved with configuration.

And the only way to do this would be with ESCD. At least in a way that is compatible with real mode.

I don't know if the ESCD records for PCI devices actually effect the BARs. This would be desireable because I do not want the BIOS

# 12 August 2026

The point of ESCD or the idea of storing configurations is that I can settle conflicts or add devices that are not PnP. Conflicts in particular require reconfiguration, which means it is important to know what resources are allocated. The BIOS should store the correct cfg so that DOS drivers can be used and not have errors. The OS will also further use the ESCD to report devices to drivers.

However, it may not directly impact configurations on the bus, such as PCI bars. I should test this on real hardware.

I think I misread ChatGPT. While there is no direct mapping between BARs, the BIOS knows based on size and other information what BAR it is referring to, and it does consider it for allocation. Otherwise, virtual slots for PCI devices would be rather useless.

It isn't strictly required to use the ESCD. It has limited space stored in NVRAM and I can alternatively isolate devices and their resources by their PNP IDs.

Using the ESCD to fix potential issues with the BIOS isn't really the best idea, but it could allow the BIOS to avoid having to reallocate resources, leading to a faster boot.

I will have to trust the BIOS for the most part.

The point of the ESCD is to ensure that the BIOS allocates these resources without conflict between them and a purely non-PnP device, which would have to be manually configured.

> Driver events should have a completion routine, such as for resetting back to DOS using a warm boot.


# 13 Aug 2026

## Full VM Reviewed

It is not required to accurately emulate the PIT... except half-second precision timing?

It won't happen because of the lost driver compatibility and much higher system resource requirements, and not being able to have "multitasking DOS" as a system feature.

## Where to continue

I need:
- Freestanding C library that compiles and is functional
- Bootloader updated significantly (some can be salvaged)
- Linker script updated

The first one is the hard part. It does not compile, and the makefile may have issues. I have not built the C library in this manner either.

The bootloader will be an EXE assembled with jwasm that can optionally be compressed using EXEPACK. It will do a lot more than it does currently, and will need to load things like the LDT, IDT, and other structures to save space in the kernel.

I have maybe 40K of space available, and page alignment will cause a few KB to be "lost". BSS is also part of the image, although its use will be reduced.

I do not actually need paging to be turned on at all when entering, because the kernel is already at a fixed address that is valid without it. V86 mode is also accessible even without paging, and is still intuitive enough to use. I cannot use extended memory move though, but I won't have to.

During init I can always switch to real mode with less difficulty, although it does require resetting the IDT with valid fields and refreshing segment registers. Interrupt reflection code can also be embedded into the kernel image.

The benefits of HMA loading FAR outweigh the costs, substantially. And the page tables can be set up at a more opportune time.

So to re-enumerate some of the required fields:
- V86 chains: 8 * 256    = 2048
- IDT: Compressed 65 * 8 = 520
- LDT: 128 * 8           = 1024
- Thread_t[]: runtime allocated

The thread array can be allocated using XMS.

It is dangerous to call XMS in V86 mode. I should physically switch to real mode and carry out the operation. I could also just perform allocation of up to 4 contiguous regions in the bootloader and not do any of that (better).

I can statically allocate the thread array though, since I now have much more room. 8,640 bytes is not that much.

The issue is with the C library components. The freestanding C library is quite massive. printf is about 5K for integers only.

It is 5504 bytes exactly. The string functions use heavy alignment though, and I have yet to see their full size.

The solution can be to use static linking or a driver that just acts as a DLL in later stages and exports additional symbols. I will use static linking for now.

> JWasm having ASSUME may help with writing the interrupt reflector, but it may be harder to switch bits.

# 14 Aug 2026

It appears that JWasm is able to access the HMA using SEGMENT AT.

> There are FPGA implementations of the 386 out there that even use the original microcode. I could use simulation-based benchmarks, although per-clock accuracy will obviously not be real time.

## Differences in disk interfaces

Obviously it is good to always verify if IDE is supported at all, and use proper detetion methods.

ESDI became mostly obsolete by 1990 because of the widespread use of ATA, but the Deskpro did actually use ESDI instead of ATA. The technical reference has some programming details.

I should also not assume that every computer has 640K of RAM starting at address zero. Even pentium boards allow setting base memory to 512K or sometimes less. It is, however, pointless and suboptimal, since OS/90 already uses all available memory, including the base.

The EBDA can still be very large though, and it is critical to never overwrite it. The base memory size subtracts it, so the size of conventional memory is better to think as base memory + EBDA.

I will obtain the remaining DOS memory with the last MCB, which will be reserved to the active program.

There should be at least 128K of conventional memory available or OS/90 will be very hard to use. I suggest users to leave at least 400K.

DOS doesn't have a message for driver termination.

OS/90 can do further reclaimation of memory used by DOS, or reuse of its physical value. For example, the CDS array.

## Back and front hooks

The code that switches instance state can run as one of the final stages of the handler chain. It should not have anything after it.

Currently, the model is based on filtration, because it allows changing parameters so that they are correct for real mode. This can be used to implement addressing extensions.

I better idea is to mark a hook as a back hook or maybe give them priority.

The thing about the instance switching is that it must happen unconditionally. Very few interfaces work like this, but I could always run into that scenario for other INT calls except 21h. INT 20H is deprecated but still works and exits a program, so it needs state switching.

I can call it a "barrier hook" because they will prevent handlers from going any further down the chain unless they are of that type, and they will stack in REVERSE order, meaning the last one added is the first to be called.

> Use alignment bits to store this information.

## Can INTxH handler call themselves

This introduces a problem with reentrancy, since it allows the same thread to re-enter the code, but with the added problem of real mode possibly being called.

However, this has never been a major problem and there is no error that I can think of with a V86 handler itself calling INTxH. A graphical representation of INT calls and the other things they call is essentially a tree.

An exception could be a DOS driver being invoked by INT 21H and then calling INT 21H itself, but I don't think its even allowed to do that.

# 15 Aug 2026

The MCB is not a true linked list because it technically uses sizes to get the next one. This means it is not very intuitive to reclaim CM from DOS, such as by uninstalling DOS drivers, because I would have to register holes in the memory to DOS somehow.

Transparent UMA will be a feature of OS/90, however. There will be no limulation and also no access to the HMA.

I wonder if it causes issues with programs like MEM.EXE. I suppose they shouldn't make assumptions about how large the conventional memory is. The EBDA should never be overwritten and will be carefully avoiding with MCBs.

However, the TUMA may not benefit from using MCBs at all, since DOS could in theory malfunction with higher addresses.

If MEM.EXE can return correct results, I will go with that. Currently though, I don't have any proof of concept, but I guess I could manipulate the chains to include VGA memory and try to run MEM.EXE on a VM. This would have to be the real thing and not dosbox, since the MEM command isn't very accurate.

Actually, it seems to be quite accurate. Looks like the FreeDOS implementation.

Total memory will technically be incorrectly reported, though I could add classifications like "VGA" or "OPTROM" for clarity.

## UMB API

There is a function AH=58h which allows adding UMBs to the DOS memory.

However, it does require DOS to be loaded in a UMB.

I can provide actual UMBs even if there is no limulation. This was not an uncommon configuration. If it can be transparent, that is better.

The LoL/invars contains a field for this, which DOS can access. FreeDOS uses a function for linkage that checks this field and does nothing if filled with FFFF.

So I should be able to provide UMB space later on and allow DOS programs to allocate it with the normal memory pool. I would like to test this though.

It absolutely does work. MEM.EXE reports 703K of free space with EMM386 enabled.

I used DOS=UMB,LOW for this. OS/90 users will not be able to use DOS=UMB since there will be no UMB provider until OS/90 is booted up.

The kernel will perform UMB scanning for option ROMs manually and it must construct a UMB-style chain to permit allocation.

> OS/90 will require at the very least 1M of RAM, but it would be barely functional. Even the oldest 386 machine has at least 2M. Many 286 machines came with 2M and were expandable up to 8 in some cases.

OS/90 will be able to allocate physical conventional memory and distribute it to any program that needs it, however. So 1M will still be useable. The kernel is fixed at 64K in size, and I doubt the C library will be much larger.

MCB allocation will be completely left to DOS since I don't have the confidence that I can get it right, and it also may use state variables that I am not aware of.

> Remember to add critical sections to the memory manager, so that functionality require memory allocation to be exact (for example, getting DOS memory and mapping it) and atomic.

## Critsec in MM

I can serialize MM operations in different ways. There can be a queue as well, where programs can actually wait for memory.

Since I don't have UCM anymore, it makes sense to allow programs some time before reporting an error officially.

I think reliability is more important than determinism. However, there are cases in which threads can stall for a very long time. So as a result, I can try to handle both situations and have serialization, such as by having

## Overlays?

The GNU linker (not sure about old versions) supports overlapping memory and overlays, but it does require additional processing on the binary.

It doesn't help much though.

# 16 Aug 2026

## The GDT

The real mode IRQ refection code is meant to run at a specific offset. However, the rest have fixed definitions, so the less optimal method of storing them may not be needed.

However, every GDT entry can be defined statically and be valid to the processor. IRQ reflection service still needs a fixed offset. I doubt it will be more than 512 bytes.

The reflector could also be written in JWASM since it supports ASSUME which would make the code cleaner. The ORG statement is also segment-relative.

All the code there is 16-bit because we need to enter 16-bit PM before switching to and from 32-bit mode.

JWasm would be very optimal for this purpose. I can place this section of code directly after the init data.

I should remove some of the label aligns, since they had very little impact on performance back then and actually make cache locality worse. Usually it is prefered for loops since it makes more optimal usage.

## Why not V86 mode?

Usually an IRQ sent to real mode should leave interrupts fully disabled. If not, then I would prefer predictable real mode behavior.

The IRQ is always an atomic context and can occur even while servicing SV86. BIOS code will run in SV86, but interrupt handlers can run in physical real mode.

It is safer to switch to actual real mode.

The code will be rewritten in JWasm.

## Interrupt masking in reflector

I suppose the BIOS may actually need interrupts to work in another interrupt handler in some cases. For example, it may need a timeout in an IO-related interrupt so it then also needs the timer.

So my current tactic of masking all lines may not actually be correct. The above example is yet another good reason to use true real mode.

Rewriting in WASM isn't really necessary though. The code uses a local segment expect for the part where it sets the stack pointer. It also uses a lot of 32-bit size/address prefixes which are hard to encode in MASM without hacks.


That is, unless I start converting NASM to JWasm. I am not entirely against this, but I am not so sure about the quality of DJGPP COFF support.

The difference is only in the rel32 relocation handling which make them critically incompatible, although I suppose conversion is possible.

The difference is very subtle and probably will not cause major problems. It just doesn't enable by default on UNIX builds, but it can be enabled with CFLAGS.

It would be nice to use only one assembler, and most of the assembly I have written so far isn't really that useful, except for SV86 which actually does work.

The C library functions should be easily convertible.

Optimized builds of the assemblers result in the following sizes:
- NASM:  589,824 + 16,386  = 606,208
- JWasm: 311,296 + 114,688 = 425,984

They have all unnecessary features removed with support for all essential output targets.

JWasm is a smaller assembler, at least on arm64 and clang.

## Static linking and C library

It wasn't designed for static linking, but the 64K limit on the kernel means that I cannot integrate many common functions and export them too.

In fact, export tables will take up a lot of the kernel, unless I use a call table method (which can use the self-optimization I explained earlier).

The call table would require a fixed offset. that never moves, which is a challenge since I already have a section of memory that is fixed.

What I could do is adjust the bootloader to allow the "fixed" data to be in any location but report its address.

I don't really want to though. I can also reserve ~1K at the end of the HMA for the call table.

The self-optimizing feature is interesting. It probably isn't that important, since kernel calls are rarely ever speed critical compared to what they perform. memory management, IO, managing VMs, none of this is very fast and if it is, we rarely do it.

The export table can also be mapped into a memory location since it CAN be stored by the bootloader and copied when needed.

The kernel can call each of its procedures with no issue, but only drivers ever need to use the call table. So I don't need it until boot. Even if I do include it in the binary, it will cost little and won't affect any other software, regardless of how I choose to load it.

Drivers will use macros to call the functions and it will looks the same as kernel code.

> Patching can be used auto-optimize far calls. However, remember to check the opcode and make sure it is the form expected.

It adds startup delay, so I am not really that sure how it compares to ordinary symbol resolution. When I do use symbol exports, there will be a binary search.

## Call table

The kernel could be based on functional groups and function codes with all their numbers being fixed. However, Win386 started using constants for these function codes.

Thiw would be an alternative to having a call table at all, but it wouldn't be to save space in the kernel, but to make calling the kernel easier. Possibly.

Using the INT instruction doesn't really work though.

> IDT, is the compression sound? No it is NOT.

The last vector that is physical should be 77h, so 78h vectors in total.

I fixed it now.

Anyway, using INT for calling isn't really viable because it cannot be accessed easily from C. I will use a regular table.

## Calling INT on behalf of other program

It is possible to wait for a thread to go back to kernel mode and then tell it to do something by directly changing its context.

However, there are slight differences, like the current thread that is actually running, which will cause it to not be accurately simulated. If I run INTxH it could trigger different emulation depending on how things are configured. I may have to use a live patch or jump to a special location (not hard given recent changes).

This will be useful for the monitor program.

If OS/90 calls DOS itself using INTxH, does this account for user-level hooks? Because currently, SV86 cannot even use paged memory.

Okay, but real mode memory will never be swapped. Running with preemption temporarily disabled isn't a major problem.

The issue is when the program's code is running in SV86.

There is also the possibility that something like INT 10H is hooked and so I need to call that hook.

To be more specific, protected mode code can be executed from the IVT handler which is process-local. This could lead to actual abberations in behavior under real DOS and OS/90 if not handled correctly. So I can add support to subcontext switching between kernel and user (not a big deal).

# August 17, 2026

While the initial INT instruction may always use the user-assigned handler, it does not theoretically work at further nested levels.

This is actually a major problem and can cause programs to malfunction and maybe even crash. Vmm32 solved this by making "sv86" a form of nested execution. Now I can see why, but I want to do it another way.

Basically, I need INTxH but it needs to account for the local IVT of the process. However, I cannot enter user mode code within SV86 because of the integrity risk and also because it could exit to protected mode.

Technically, that isn't a problem, since attempts to call an INT are caught and returned. Then I can go through it again.

So... no problem?

Not really, but IO ports will be fully accessible even within user-supplied code, which could cause problems, unless SV86 emulates IO, which isn't actually a bad idea and eliminates 8K from the kernel.

It also makes disk IO significantly faster because rep ins takes less time in ring-0 PM.

This was what I planned to do years ago. This does make port IO slower, but it will only be used for IO during startup, and in this case it is faster, at least for fixed disk PIO.

I would still have to perform IO port emulation within T1, which may require a different set of handlers.

Writes are significantly slower though, since most implementations won't use it. The speed of REP OUTS is too high for writes because they are slower than reads.

There isn't really a point in using 16-bit disk drivers unless it isn't supported by OS/90.

Nothing is allowed to fail or "crash the program" in SV86 or it will take down the entire system. It is still possible for one program to have an infinite loop and stall the entire OS. This is about as bad as OS/2 which allowed DOS programs to mask interrupts.

> I may have said something about this before. Yes, I did say it. Exiting SV86 can be done for IO port emulation.

So the only problem left for SV86 in user code is that is can deadlock the system. It isn't really a concern, since all parts of DOS are already accessible. Programs can still corrupt the DOS state with invalid pointers. DJGPP programs are the least affected.

I remember saying something about the DMA controller. Access to it surely has to be emulated, or any driver that tries to use it will cause a system failure. A virtual DMA driver can be loaded for this purpose or drivers cannot be allowed to access DMA.

Calling INT 13H is also dangerous because performing a read could actually corrupt the memory of a random process.

So I will need to develop a virtual DMA device. It will be a dependency of PnP.

It looks like my SV86 code already handles user-assigned handlers. However, it needs to be extended to emulate port IO.

I could perform the decode inside the monitor code.

## prehook and posthook separate handlers

Filters are required to run first.

## There is an issue with DPMI

If a far call to enter protected mode is used for an IRQ or anything else, how is SimulateINTxH supposed to work?

It would have to modify the context of the thread, which is easy enough, but it has to actually restart iself too.

I cannot just make the protected mode entry a form of EXIT, right?

Not really. There is stack emulation involved.

Only for SV86. For the rest though, the stack isn't emulated at all. This could be a problem and there are workarounds in that case, but I think INTxH is fine. By that I mean it needs to handle a special "exit to protected mode" call, update the context, and stop recursion, which is tail recursive anyway and won't do anything after finishing.

Calling INTxH within INTxH is not technically a problem, except in the case where it defers to an other threads and waits for them to complete, and those ones also simulate INT, leading to a deadlock.

> Isn't this always a problem? INTxH calls itself recursively and the lock is held until it finishes. Only if SV86 is called.

It isn't even a nesting issue, but that I cannot run a thread and wait for it to finish, or defer to it expecting the result of INTxH if it is in user mode.

It is a very specific example that would require deliberate programming choices. I can just prevent creating threads until SV86 is unlocked.

This could happen implicitly, like if the function being implemented is itself multithreading-related.

Seems unlikely.

So DPMI compatibility should be fine.

## The GDT

All the fields can be statically generated without any of the tricks used for the IDT because of the fixed offsets. I will reserve 4K-16 at the end of the HMA for the reflection routine, with most of it being stack space.

The reflector will be copied to address 10F000, so that will be the base of the segment.

It looks like I already made the necessary changes.

## Sending interrupts to real mode reviewed

There is still the possibility that memory corruption occurs. The IRQ sent by the ATA controller is generally used for this. In fact, any INT 13H command is inherently dangerous without some control over DMA.

It goes further than ISA DMA, because PCI DMA doesn't always support virtual addresses. INT 13H is the biggest problem but if the BIOS schedules DMA-based operations in an IRQ (it generally doesn't do this but it could for NVMe support).

However, a sound card driver could also cause a problem, though they were usually accessed directly.

Regardless, anything that tries to access physical addresses is dangerous, but it is more of a threat if physical real mode does it because I have no control over anything.

> This is yet another reason to avoid 16-bit drivers. However, system memory access is inherent to the ISA bus and it is possible that SCSI controllers did it. Again, the IRQ can be used to perform reads and writes, in which data or memory corruption can occur, and we would have no way of stopping this, since the driver runs in a totally different context!

Yes, it cannot be done at all. It might work, but it isn't reliable and I just came up with cases in which it would explicitly fail. INT 13H in user mode should be allowed so that we can format disquettes.

So I should use interrupt routing as I have currently designed it and not use real mode reflection. That means send to a dispatcher thread that emulates it.

Direct access by the ISA bus is not something I can handle though. I know for a fact SCSI controllers often did this. FDISK will access it with INT 13H.

I can "solve" this problem by reserving conventional memory (or at least part of it) to a "system VM" and use translation and deferral to handle requests, but anything not using a public API is potentially problematic.

However, if DOS itself is doing the disk access, the risk is not that great because it uses private buffers.

However, a 16-bit driver that uses PCI DMA will probably not use physical addresses either. What buffers would OAKCDROM use? It wouldn't be visible to INT 13H (hopefully). El Torito allows simulating floppy and hard disks, which is even more of an issue. The BIOS certainly knows nothing of virtual addresses.

The simple solution is obviously to trap INT 13H and simulate it for basic system integrity reasons, and assume that .SYS drivers implement the block device correctly.

INT 13H will use double buffering and a reserved section of the first VM's real mode addressible memory. There is no need for more than 64K.

# 18 Aug 2026

There is little to be done about the rest though. I am not going to copy 400K of data repeatedly for context switching, so this is what must be done.

The ISA DMA controller will be emulated even in IRQ handlers, so it cannot be the cause of issues. Double buffers will be used since the conventional memory does not need to be physically contiguous.

The remaining possible sources of memory corruption are:
- INT 13H implements SCSI access and it operates on system memory and not PIO
- INT 13H uses PCI DMA for a block device, which won't use virtual addresses
- Any kind of DMA requiring real addresses occurs
    - Can be caused by sound cards controlled by a VM

In the third case I would prefer to emulate the device rather than give it to a VM. In the first two, these are likely to be caused by FDISK or any kind of call to INT 13H.

I can develop a FAT formatting tool that uses OS/90 services if it is really necessary. It isn't that difficult.

> OS/90 may actually use cooperative multitasking for the user interface. This can be done in ATM with setjmp for platforms without support.

## SV86

So does fork and join literally not work?

Does SV86 have to be locked to the thread? The context itself is atomic.

I think the issue is with instancing. SV86 can remain fully atomic while not requiring thread locking. However, instance data cannot be switched using hooks anymore because EnterV86 cannot be invoked.

As long as the DOS data segment is loaded with valid information, we can call SV86 whenever we want with any context.

The swap-indos section of the SDA is irrelevant because we never multitask while in SV86.

EnterV86 can always be called implcitly by another thread while another is currently in ring-0 after exiting it.

> Can I allow remote procedure calls using INTxH? If so, I may want to consider a truly bimodal context, with a context reserved for kernel and user, so they can cooperatively switch. Entrance to the kernel is more complicated though, and needs to support entry as a INT. If the kernel thread is busy, this cannot be done, and so we have to wait.

Cooperation means not all of the context needs to be preserved if the kernel can signal continuation points, because of the calling convention. We cannot compell a thread that is in the kernel to switch to ring-3 because it isn't finished yet.

> Can I implement this while retaining trap frames?

Yes I can, by assuming the thread is not in the kernel, and moving the user's context into the kernel.

SV86 cannot be interrupted, though. Not even by a threaded IRQ handler which is necessary for handling 16-bit interrupts from actual devices. So I think SV86 needs to be modified to work as a form of privileged nested execution.

Only one thread should even be in it at a time, but it can still be preempted.

SV86 as it currently exists is totally incompatible with the updated and safer method of sending interrupts. I need the ability to toggle contexts to use the preemptible SV86.

Consider an INT is caught and system is entered. Then it simulates the INT and returns.

This doesn't really work when the kernel itself has to call INTxH to implement a service. So we do need kernel mode restore points that are recognized on system entry.

I can maintain an explicit stack for this sort of thing, with entries for enter or exit 32-bit/16-bit ring-3 handler, elevated V86, or reflected IRQs. Stack emulation is required for some of these.

It is very rare that software modifies the return pointer, but it is required in INT calls that occur within the same mode.

The idea is that I always know how to handle returns and only have to simulate INT and RETF/IRET, and then go back. The entire process can be centralized.

This doesn't fix fork and join, although it is a better method. It just requires the scheduler to be active (still possible).

I don't have to use fork and join explicitly though, and I can add timeouts if necessary. In fact, there shouldn't even be a fork and join feature in the kernel at all.

That doesn't solve the problem. If one thread claims elevated V86, then it is impossible to depend on another finishing, no matter how I try to do it. It is disasterous and threads cannot do anything at all if spawned by one that services DOS.

I suppose I need to swap out the entire SDA then. Well, it depends on if DOS is entered or not, based on a global context. If so, then we swap the whole thing. Otherwise, only 32 bytes or so of information.

There are still critical sections, though, but it is more manageable with the BIOS, because I expect the BIOS to complete a service with no hooks whatsoever.

Instance data will still be extremely large.

Why did I say it is 6K? Even with stack regions, it is "only" 1923 bytes long. The size is fixed and known. It is enough to allocate within a page, along with possibly other information. A full CDS array is 2,288 bytes.

Which is more than one page, unless I restrict it to LASTDRIVE=Y. Even then, most people don't use that many, so allocating it is usually pointless.

> Unless I restrict lastdrive even further, which isn't that bad but I would prefer not to.

I don't think there is a way to avoid the CDS entirely. DOS doesn't know anything about drives that are above LASTDRIVE. It simply doesn't know they exist, so front-end hooks are effective for implementing them. Only A,B,C are generally stored in the CDS array.

So I think that we should completely avoid having such a large CDS and expect LASTDRIVE to be within a reasonable limit and ensure that I have enough space for the CDS.

At most, there will be 6 drives using legacy DOS. There isn't really a need to register other drives using the CDS array, since they can have fully 32-bit driver stacks (TODO).

Not necessarily. I will investigate further.

## Small CDS array and fully virtual drives

Fully virtualized drives would rely on front-end hooks exclusively. The DOS kernel doesn't acknowledge drives after boot if they have no CDS entries.

OS/90 can have a reasonable maximum CDS length and virtualize the rest entirely.

> How does INTxH actually get called though? How can I get its results after simulating it for the current VM/thread?

Changing the instance data in the swap-indos region is about 2.4 K clocks, which isn't that expensive. I would estimate no further than 2600 maximum if we account for wait states and no caching.

## Simulate INTxH for current thread and get results

> The explicit stack can contain the restarting information

# 19 August 2026

## Simulating INTxH for current thread

Simulating it and getting the result doesn't currently work regardless of which thread it is done for. The stack method works for simulating them and then returning to the program, but not if the kernel itself does it.

The only change needed is the ability to restart a kernel context based on the internal stack.

It will only be done when the VM's handler is called, not when the kernel's handlers are used.

## The CDS Array

A reasonable configuration may require 352 bytes of CDS space, or about 88 DWORD copies.

By setting a limit to LASTDRIVE I can build a page-based structure of the thread context.

## Results of INT

We will simply exit the system and leave a record on the stack for a restore point. I don't want to worry about registers, so instead, I will make it clobber everything except ESP and EIP, with the rest being restored from the stack if needed.

The initial value pushed to the handler stack can be a directive to restore a ring-0 state or to simply exit back to the user and continue as usual.

PM ring-0 hooks do not need the stack at all but may end up using it implicitly.

## Critical sections

DOS raises critical sections when it enters non-reentrant code such as the BIOS, or when it modifies data that isn't in the SDA. Critical sections also have to be inserted by the kernel at various point, although it is possible that DOS also hooks the BIOS to do it. Not really sure.

It is only really used as a signalling mechanism, but in OS/90 it is required for safe synchronization. We cannot change out the SDA during a critical section. Other threads can run, but they cannot enter DOS because their context cannot be copied.

I am still concerned about the deadlock possibility, because a theoretical fork-and-join could actually fail.

There isn't really a way around it. Full instancing works better for my purposes and possibly makes multitasking smoother, and the memory requirement is still manageable. However, it doesn't immediately solve the problem.

I just have to design OS/90 to never take such a risk. I will very rarely ever actually do such a thing.

It makes async IO impossible though.

Not necessarily, but DOS never supported it natively, so OS/90 should always have 32-bit drivers before attempting that.

32-bit drivers are on the roadmap, and may even be in the first official release. Even on old computers I will recommend it since it will massively improve performance.

## Critsecs continued

The BIOS may be hooked by MS-DOS to provide critical sections, or I may have to do it manually. I am not really sure. However, the BIOS completes services with generally zero further INT calls. I would fully disable 32-bit hooks while in the BIOS.

The tricks that DOSMGR and VMM32 did may have to be reconsidered. For example, it did some interesting things with the CON driver. I will probably hook the entire thing though.

The XMS driver can also be hooked instead of replacing the far call in case any existing code tries to access it (very important actually).

DOS actually does something strange with the console where it can output a two-byte sequence based on internal state, but I am not sure what circumstance triggers it.

Control-printscreen is converted to ^P in DOS.

Anyway, DOS may not actually use critical sections when running CON, but I am not entirely sure. I do not need it to. There is also an additional vector that I have to deal with.

The BIOS INT 10H routine shouldn't be called for character output because hooking is faster and it will try to change the physical cursor.

## Keyboard driver and scan code sets

Scan code set 1 isn't that bad, IDK why I thought this. It also has been extended with the newer keys too and every keyboard will support it, even really old ones plugs into newer computers (although the controller is able to translate).

Most codes are 1 byte and there are some extended ones which are 2-byte and start with E0. Break codes are usually `make_code | 0x80`, if the OSDev reference is correct.

Seems like the simplest scan code set, and it is always supported.

Source: https://users.utcluj.ro/~baruch/sie/labor/PS2/Scan_Codes_Set_1.htm

This format confirms that what I see is generally true for almost all keys except some extended special case ones.

Wait, actually, HelpPC documents scan code set 1 already, and yes, there are keys that behave differently if certain modifiers are used. There are very few that do though. Pause/break and arrow keys are most notable. The rest are unchanged.

Other than that, the key codes are fairly predictable, and break codes are less expensive to transmit over the ISA bus.

The BIOS always uses scan code set 1, so it is most natural to use it here too. It only reports make codes.

The key combinations are specified as either control or alt'ed.

A better reference would be https://helppc.netcore2k.net/table/make-codes which is in a more pareseable format. There are differences between right and left shift too.

Extended E0 codes are also different with numlock on.

Numlock itself is a normal key that requires setting a flag, I assume. Although this could in theory be bypassed.

So scan code set 1 isn't really that simple, but it provides implicit BIOS scan codes so I guess I will use it.

I can have one table to generate the packet for most "normal" keystrokes using bitwise and depending on the state. If no modifiers are selected, then I can use it directly. The top bit method seems nearly universal.

Multi-byte sequences are technically multiple keystrokes that don't break.

The E0 AA based sequences are completely unusual.

> The decoder can be written in C, but the hardware interface is best written in assembly.

E0 AA is the shift break.

Scan code set 2 has many keys that are sent using multiple keystrokes, sometimes using breaks.

IDK if its really worth it to use scan code set 1 at all TBH. Set 2 is easier to decode even if it's multi-byte.

Set 2 does have modifier dependency though, so IDK if it is worthwhile to use it at all. Windows uses set 1.

I don't think it's that bad though. E0 AA may be shift break but it can be handled differently. If it wasn't make'd before, then we know it is special.

Not necessarily.

> It could be based on looking backward at previous entries. Shifted grey keys (numlock is negated by shift anyway) are formed by 2 keystrokes, so it isn't hard.

The pause key is the only one that uses E1 at all.

Numlocked ones all involve making a shift and then later breaking it. E0 is an extension prefix and isn't a key on its own.

I think I should have a keyboard buffer that is drained when a keystroke is fully detected. BTW some unusual sequences have normal single-byte keys in their sequence, although those are only the left/right shifted ones.

E0 is still univeral for all of them as a prefix, though. If E0 is encountered, we know there will be a follow-up and it doesn't have its ordinary meaning.

> Could I store the "queue" in a 32-bit value and use shift? Yes, this gives up all the necessary hindsight. For example, I can shift by 16 and check if it's 0xE02A and numlock is on before processing it. E0 is always at predictable locations so I can do this. Obviously flags must be maintained.

> Why did they do it like this? Why can't the software handle it? I have heard compatibility given as a reason.

> It can work, but also consdier there are normal codes that need to be handled too. I suppose they need to flush the buffer. No? It would automatically be emptied when the stroke is obtained. They are 1-byte, 2-byte, or 4-byte, except for the E1 prefixed one that is the exception.

With the shift method, I can use a few general rules and assumptions to handle all cases without much complication. The generated assembly will probably contain simple TEST instructions and branches.

I can check if the sequence is a E0 xx E0 xx and dispach based on the relevant state (think about this more. )

Multiple keystrokes could enter the same buffer though, right?

If it is handled wrong, then yes. But it shouldn't happen. E0 codes need to be caught early so we can decide what to do next.

Suppose I have numlock on and I want to MAKE Del. The code is E0 2A E0 53.

- 0x000000E0: Only E0 found, we have to get the next one, IRET
- 0x0000E02A: Numlock is on: need more information
- 0x00E02AE0: Most recent byte is E0, need more info
- 0xE02AE053: Full 32-bit sequence, we can match knowing it has numlock on
  - It cannot ever be confused for printsc because 53 isn't part of it.

E0AA and E02A codes are part of the break of PrintSc, E0 is genuinely an escape. E0 is processed first and we conclude more information is needed.

Shift modifiers require a different method, possibly. E0 AA is still an escape but it also could be part of the PrintSc break code.

> The modifiers decide what course of action should be taken. Once it is full, the code is unique and can be looked up in a table with a loop, perhaps with scasd.

# 20 August 2026

## The algorithm

> Does left and right negate? This is important!

It seems that the most recent shift is the active one.

- If `(x & 0xFF == 0xE0) || (x 0x00FF0000 == 0x00E00000 )`
    - we IRET and wait for another one
- If `x == 0xE02A`
    - This may be the start of PrtSc or numlock break sequence
    - Right now we don't know, only the next two can distinuish it
    - E02A can be start or end of a sequence depending on modifiers
    - IRET
- If `x & 0xFF00FF00 == 0xE000E000`
    - We have a 4-byte code
    - Use flag logic to determine correct handling

The first condition needs an update. And also, normal codes need to be handled properly.

Getting the next byte is an implicit action. However, there will be a scenario where three were obtained.

So I will have xxE0yyzz, which can easily be detected. So add that.

Why not just use the "last escape" method? This is not necessary. Why do I need two bytes to store the escape?

The one currently being examined can look back at the last one without overwriting.

In the case where the we don't have a match in the current algo, we would have to generate two keystrokes.

Handling PrtSc is simple enough but it requires explicit handling because it is not modifier sensitive. However, it can still be implemented with only one byte lookback.

> Testing this does not require an emulator. I can give the decoder a stream of key strokes and have it decode them. All of them must work!

> Can I do a "number left to obtain" approach with the shift method?

> There can be other approaches as well that use anticipation rather than lookback. For example, if we recieve E0, we anticipate another byte (always). If we have E0 2A and the numlock is on, we anticipate two. We still have to decode it though. So the shifting method works but it needs multiple comparisons.

E0 break codes for the numpad are not valid codes on their own, even if the second byte is a scancode for the keypad. The KP never actually sends them. So looking at the last escape is correct.

What? No, they are valid codes for the grey keys, but when modifiers are active, they are processed semi-normally as 2-byte sequences.

Maybe ther is another way. If numlock is on, E0 2A should be "ignored" and we should expect 2 more bytes.

E0 2A is some kind of legacy key code. It doesn't do anything on its own, but is officially part of the make or break code.

Yeah, but the top bit is 1 or 0 for make or break.

So just set a flag called "ingore next two" or ignore next single byte.

E0 2A doesn't mean anything. The top bit rule is still applicable.

So can the idea be to ignore the more complicated sequences? This can use less if statements.

I think both HelpPC and OSDev both have it confused to a degree. Left and right shift both affect the code. However the Microsoft specification says that if LSHIFT and RSHIFT are held down it will create this as the make code:

```
E0 AA E0 B6 E0 52
```

AA means shift release, but it starts with E0, so it doesn't mean what it normally does.

> It could be possible to just ignore E0. Multibyte characters aren't default anyway, so I will see.

Releasing shift isn't a good idea to actually do, if I really ignore E0 entirely. It takes away the ability to perform certain key combinations which likely exist in the BIOS.

The BIOS scancodes are not 100% directly mapped though. Only a "shift" interpretation exists, not both left and right.

The scan codes for any non-alphabetical keys (assuming HelpPC is accurate) are not reported accurately either.

So, there isn't actually a reason to do scan code set 1 at all, unless I am content with accepting fake keystrokes.

However, nobody really uses those key combinations. Control tab and alt tab still work, and shift-Fx also works.

Yeah, but shift arrow doesn't work then, unless I use software hacks to make it useable or something.

> Scan code set 2 has this, but it is more regular.

> The fake codes can be makes or breaks. Can I use the logic of its current state to ignore E0 ones?

The computer is unusable without shift arrow. No text editor would work.

> But for numlock break, the E0 AA code serves essentially no purpose
> It does, but I do not want to confuse it for a subset of PrtSc

Regardless, the complexity of modifiers is much greater than expected. Scan code set 2 isn't actually better.

> But E0 2A means nothing. It isn't a shift.
> Like I said before though, modifier dependence is more complicated, and some codes go up to 5 bytes. What I have cannot work.
> Can I... ignore them? They are meaningless and always prefixed with E0, even in the extra long ones.
> The only exception is PrtSc but it can still be handled.

# 21 August 2026

Make shifts and unshifts are escaped with E0 and therefore can be detected and completely ignored.

The codes are:
- E0 2A (First 2 of PrtSc)
- E0 B6 (Unique, not used)
- E0 AA (Unqiue)

Only E0 2A is irregular and may result in print screen.

## Decoding tables

The following are escaped codes which are normal form:
Del		     E0 53	        E0 D3
Down arrow	 E0 50	        E0 D0
End		     E0 4F	        E0 CF
Home		 E0 47	        E0 C7
Ins		     E0 52	        E0 D2
Left arrow	 E0 4B	        E0 CB
PgDn		 E0 51	        E0 D1
PgUp		 E0 49	        E0 C9
Right arrow	 E0 4D	        E0 CD
Up arrow	 E0 48	        E0 C8
Ctrl-PrtSc   E0 37 	        E0 B7
Enter	     E0 1C 	        E0 9C
Right Alt	 E0 38 	        E0 B8
Right Ctrl	 E0 1D 	        E0 9D
Shift-PrtSc	 E0 37 	        E0 B7
/			 E0 35 	        E0 B5
PrtSc		 E0 2A E0 37    E0 B7 E0 AA
Ctrl-Pause   E0 46 E0 C6	     (not typematic)

Ctrl-Pause is another one I didn't mention earlier, but it is easy. E0 46 is a unique prefix and so is E0 C6, so one can be ignored and the other decoded. The actual code is basically a make followed by an immediate break.

I can generate a lookup table than needs at most 128 bytes with the top bit encoding masked.

The lowest scancode in the E0 set is 1C and the highest is 53.

The decoding records need to have some information:
- BIOS INT 16H scancode and ascii with shifted and alted modifiers.
- Some kind of virtual key, probably scan code set 1 based

Not quite. Virtual keys should be grouped for efficient use in switch/case statements and lookup tables. That means alphabetical characters have one block, F-keys have another, grey keys etc. Anything relying on the physical layout isn't possible though.

The actual keystroke packet will be a 32-bit value containing the virtual key and the BIOS information.

- Virtual key
- BIOS-decoded ASCII representation
- BIOS-reported scan code
- Left/right shift, numlock, capslock, and alt state at moment of entry

The records are used to construct the packet rather than being a packet themselves, and they need information for modifiers to handle alt combinations.

> Technically this isn't entirely necessary. The DOS VM manager can simulate INT 16H entirely. However, the information can be useful for implementing text input without having to match the keys to characters or call a function.

```
struct kbdec {
    byte_t bios_code[3];
    byte_t os90_vk;
};
```

> The scancodes are probably spaced out in some interesting way that can minimize the space used for tables. I do really need the array. A worst case table would be 640 bytes, which isn't that bad and is also the fastest way.

> Key codes start at 2 and end at 0x54, so the table is 415 bytes.
> Remember some keys are extended and require a different function to correctly obtain. The BIOS is supposed to ignore them when using AH=0. I may need flags of some kind, but the IRQ handler does not need to do anything about it.

> My idea is to use a context switch event for input. For the mouse, it may actually be very slow.

The highest resolution supported is 8 packets per milimeter. There are 10 in a centimeter, so I will have 80 packets sent, which requires sending 240 bytes through the bus and that many interrupts.

This can be avoided by disabling packet streaming which causes it to store the packet in a buffer instead. This requires more IO but reduces the interrupts which are probably slower.

Regardless, the TUI does not need that much resolution.

> OS/90 can support bus mouses and anything that came with a custom driver, or perhaps MOUSE.COM. It is far from ideal though. Interfaces were still mostly standard and used either COM or InPort.
> I would simply require a 32-bit driver for the mouse.

## RMCB

Real mode callbacks need to switch to a stack when they are invoked. DJGPP gives 32K to them.

DPMI programs can request the client to manually allocate this memory, so that it can be dynamically resized.

## Keyboard

The ISR has to be written in assembly. DPMI handlers return with RETF while actual ones will be at stage two and can schedule a context switch to a UI thread (and continue running the interrupted thread)

## Virtual address space page ownership

While physical memory can be deallocated on the basis of its owning thread being terminated, virtual address spaces are different. I would prefer to have an address space that allows anything to be owned by arbitrary owners and support reliably page discarding (which works with the chain-style memory allocation).

Only 5 bits are actually available. I do not want to disable the PAT since it can be used to improve gaming performance.

Ownership is not critical to the page table itself and can be stored separately without that much cost. I will need 16-bit values, so I need to find a way to add some other relevant information. Maybe demand paging information, like the exact sector, or something relating to swapping (relative index of swapped data).

This allows for optimal use of the page table entries themselves, since there will be gap pages. Only one of them will be inserted because they do not need to contain information.

For swapping, there is a 20-bit field for something like an offset into the swap file.

## Mouse

It is feasible to have two drivers share the 8042 somehow. That is how MOUSE.COM actually worked. Sending data to the aux device requires waiting for the keyboard input buffer to be emptied so that a command can be sent.

Once the mouse is configured there is usually no need to further reconfigure it.

Then I NEED to disable streaming, because it generates 4 times the number of necessary interrupts and is massively slower.

OS/90 should have scrollwheel support. It is very useful. Scrollwheels became common with Windows 98 which supported it natively, and support was also added to OSR2. It involves taking one more byte for the Z delta.

A computer that doesn't have a PS/2 mouse interface doesn't technically need any PS/2 mouse support in the driver. I could have a PS/2 driver as a separate file.

Sending commands to the keyboard controller is usually always safe inside an ISR since it won't send one while processing.

## 8042

The controller sends acknowledgement bytes when a command is received, but not when it finishes processing.

A timeout is absolutely required, but waiting for an IRQ when trying to communicate with the aux device is more feasible.

The command set for the aux interface is not available on every model, especially when there isn't a connector for it.

So how do I know if there is an aux? I think the most reliable way is to check first if there is a EBDA, since that was introduced with the PS/2 and later compatibles. No need to play with the hardware.

I don't think so. My emulated MS-DOS system has full 640K and DOS doesn't ever used the EBDA (it is not reported). The board itself might have an aux sicne it is pentium.

Actually, I them MEM just says 640K on MS-DOS even if there isn't technically that much. The EBDA is definetly reserved and not overwriting it is critical.

A problem with modern systems will be that they will make heavy use of the EBDA. ACPI and SMBIOS report themselves through the EBDA.

I think MS-DOS simply hardcodes conventional memory to 640K. FreeDOS MEM.EXE is more likely to report it, since QEMU does exactly the same thing as PC-EM.

I cannot know until I write a program that looks for it.

There is an equipment flag for pointing device installed but it is probably unreliable and useless.

For some reason the BDA field has the value D58. There is a function for obtaining its address though.

Technically, the BDA could be anywhere, since it also has a size.
> Did I do it correctly?

No, it is 5500h, which means the address is actually 0x55000.

307,200K? That seems impossible.

No I read it wrong.

# 23 August 2026

I will use the function call for it instead, the EBDA segment does not seem to be reliable. I suppose it could be anywhere since it reports its own size, but it usually isn't in the middle of CM. It may be in ram mapped to a higher region (very unlikely, potentially dangerous) or at the end of CM.

The point is that if the EBDA exists, I can be sure that the auxillary interface is supported. The PS/2 existed since 1987 which gave manufacturers plenty of time to be fully compliant.

> I don't think unrecognized commands are well-defined.

I found a good technical manual which has electrical specifications and register definitions.

> The UART interface changed between AT/386 computers and the PS/2 386 computers, IIRC. THe main difference is higher baud rates and maybe block transfers. UART uses IRQs to signal transfers to the host, so it can be used for the mouse. OS/90 will need to support the serial mouse interface. Bus mouse is unlikely.

Using an interrupt or disabling (at the controller level) is irrelevant since I will have to use a timeout anyway. That means attempt to contact the aux device (if PS/2 compatible). If it cannot be contacted, there is no mouse on the interface.

I also need to enable packet streaming. Threaded interrupt handling cannot possibly tolerate so many interrupts that will switch to an IO handling thread and then back to the thread that was interrupted. This is slow and there will be hundreds of interrupts with normal use. However, the good thing is that the system can be under heavy load (99% CPU usage) and still be responsive.

One thread should manage the GUI and all event loops (remember it will be immediate mode based) with cooperative multitasking.

The programs running natively on OS/90 will time share using separate threads but only one thread will manage the UI. This is standard for most libraries. They will register an event loop that I suppose could run "every frame" or whenever there is any kind of change posted. There is a way to do vertical sync on VGA but it requires polling at theoretical 15 ms intervals.

## Priority/percentage to time slice

OS/90 will use 1 ms for time slice granularity. A time slice is a numerator over the total number of issued time slices, which gives the percentage. No more than 1000 ms of time slices will ever be issued.

If we have 2 threads and one has 1 ms and the other has 3 ms, the first thread gets 1/4 and the other gets 3/4, both being interleaved.

Vmm32 already uses priority as the main basis of assigning time slices, so this is fine. I should store actual pointers to the structures, or indices.

# August 24, 2026

## Meaning of priority

The idea is that priority gives the percentage, and the percentage can be used to scale the currently issued time slices. For example, to get an additional 10% of the CPU (if that is what priority dictates) we multply currently issued time slices by 1.1 (assuming this number is <= 1000 and we don't have to tolerate less) and obtain 10% of this new number of total issued timeslices to get the number to issue.

OS/90 shouldn't run more than 1000 threads because otherwise it will have to grant implicit sub-milisecond slices, which is excessive starvation. Only 10 bits will be needed for the TID as a result.

I will also have the ability to explicitly yield to a thread, which will still respect time slices, except for 1 ms being mandatory even if the thread is idle.

If every thread has yielded, the system can go idle.

This is basically a direct clone of Vmm32.

## Execution quotas vs time slices

Time slices can be interrupted by yields to the next thread in the list or explicit switches. They must still complete their execution quota, which is the amount of the CPU that they get _every second_.

Is this actually necessary? Yielding generally has the meaning of completely relinquishing the entire time slice as if it was used, but it wasn't, and giving it to another thread. This is a natural way to handle it. We maintain a local counter, and that is it, right?

Switching to another thread explicitly can also be considered a complete yield, since the thread has decided that another thread is more important.

# 25 August 2026

My unwarranted glaze of OS/2 about a month back was quite unusual. OS/2 used all 4 privilege levels of the 386 even though the paged MMU would simple merge 1 and 2 with 0 and 3 (I think). It had 16-bit IO drivers, particularly, an "infamous" 16-bit USB driver which wasn't updated until ArcaOS, so basically never. It is effectively layered model slop to such an extent that they even tried to use all 4 rings just to layer it as much as possible. It also declined in code quality around the mid 90's and they released like 10 service packs, way more than Windows ever did. So there is a reason OS/2 is mostly dead now.

## Simulating and exiting vs simulating and continuing

Continuation is required if I want the results of running an INT on the current thread. On other threads, I would have to wait for it to handle it. I also cannot send an INT if the thread is in kernel mode, but it can be scheduled for later.

> Host register saves can be done on the service stack (new name).

All interrupts can be with IF=0 or IF unchanged, and their difference is based on the mode. Exceptions are essentially software interrupts but handled differently by DPMI.

The modes are:
- IO-elevated V86
- Normal V86
- 16-bit PM
- 32-bit PM

DPMI may require that the return pointer work as expected. This means I have to trap the RETF.

> Some interrupts are specified differently by DPMI and require special simulation. They are the ^C handler and critical error. They go to real mode first unless that was hooked to allow ^C in interactive programs.

Always handling continuation is not worth it for simulating INT as it comes from the program.

Elevated IO access can be a thread-local flag and could in theory be allowed to protected mode as well.

It should be, actually. A PM handler needs full port access. So elevation needs to be part of the service stack.

`SimulateInt` is a wrapper that calls the correct one for the mode that must be entered, and communicates this information to the service stack.

## Thread context as an array, reviewed

This is a bad idea now, because the CDS, BDA, and other information need to be instanced. The BDA has to be switched out by the scheduler itself.

There are ways to set memory watch points in software without the debug register limitations. This would be done by the memory manager on the pages that are effected, and it can restart the instruction if the ranges do not overlap with the trapped area, and otherwise, we can either decode and simulate the entire instruction.

For the BDA it is much simpler to copy all instance data.

Point is, having each thread be a small structure with a fixed count of them is a bad idea.

IO elevation should be a flag that can be set/saved/restored so that 32-bit software can use it. I could use IOPL though.

There is probably a reason I did not use IOPL.

## Is this a good idea

Requiring a VDD for every possible device isn't always convenient for the user. The most common devices will reserve certain ranges and deny entirely if they are inaccessible.

However, some software may use certain devices that there are no drivers for, so I could allow programs to access ports if they are not simulated, allowing for minimal configurations.

> This is really dangerous though. A program that tries to access the disk can cause data loss, which I think is not acceptable. However, this almost never happens.

# 26 August 2026

IDK where I got the idea that DPMI interrupts end with RETF.

They end with IRET because it isn't even a privileged instruction. In ring-3 with NT=0 (that may impact the x87 by the way) and IOPL=0 (normal for OS/90) it pops (E)IP:CS and (E)FLAGS from the stack.

All ISRs in DPMI end with IRET and it is not a special opcode.

> Use a call gate?

No, IRET does not use call gates. An invalid but special descriptor can be used in PM (perhaps different for 16 and 32 bits) and be pushed on the stack to signal an error. Segmentation comes before paging.

## How to implement the service stack

There will be procedures for:
- Simulate software interrupt in V86
- Simulate software interrupt in protected mode (16-bit or 32-bit)
- Simulate hardware interrupt V86 or PM

The basis is separate entrance and exit between ring-0 and the user submodes, based on pushing and popping from a stack.

Each record describes:
- Mode that a subsequent IRET will return to
- If it is the kernel, continuation info

I won't save registers except those that have to be (ESP, EIP).

Simulating an INT for another thread is a separate challenge, and is still necessary.

```
typedef struct {
    byte_t  type;
    byte_t  use_cont;
    union {
      struct {}krnl;
      struct {}v86;
      struct {}pm16;
      struct {}pm32;
    }ret;
} STKEnt_t;
```

Exceptions and IRQs follow the same rules except IRQs disable the VIF.

## pusha performance

pusha avoids AGI on the 80486 and isn't slow on the pentium either. On the 386, I believe it about the same, but memory access required 3 clocks and was possibly interleaved with the CPU pipeline.

Using it to save registers isn't that bad of an idea, but it does require saving the stack pointer to a memory location.

It was also only 5 clocks on the pentium, making it by far the fastest way to save multiple registers. However, the pentium could also possibly push 2 at a time.

PUSH is 2 clocks on the 386 although probably its address gen + access time will stretch it to 3 or 4.

Yes, the Pentium COULD push multiple at the same time.

MOV r/m,r32 is listed as 2 clocks, so it is equivalent to a push but without the cost of an immediate value that happens on the 486.

The pentium also has a 64-bit FSB and 32-byte cache lines, so push/pop were very fast.

The point is that I can use the stack to save registers, and it is fast on all generations of 90's hardware, and even today.

However, there is the saved context and there is also the trap frame.

Also, additional cost on the 486 pipeline is only really a problem if SIB is used. Otherwise, the most likely possibility is

# 27 August 2026

## Enumerator naming

I think I should eliminate enumerators being capitalized, because that is normally reserved for macros. Instead, I can use Ada case.

VMM32 uses Ada case even though MASM is generally case-insensitive. It isn't actually that annoying to write with.

The convention now is:
```
Type_t
MACRO
ENUM
FunctionName
var_name
xStruct_member
```

Enumerations in OS/90 so far tend to have a prefix as a namespace.

Sometimes it does not actually matter if the definition is a macro or enumeration.

I am not sure I like the _t notation for types. I mainly use it for syntax highlighting, but it looks better when the type is lower case, but that makes name collision more likely.

I could actually do Ada case for constants (enum or define) and capitalize type names. Constants will be frequently used for many interfaces, especially the MM. It is much easier to read.

Alternative:
```c
MEMHND PhysAlloc(THREAD_ID thread, SIZE size);
```

I really don't like pressing the shift key. It is possibly the lack of a good keyboard that has discouraged me from coding, and the shift key is worse when coding than writing regular text.

I don't have to care about how anyone else does it. I wrote printf in a mostly C/UNIX style, with snake cased function name.

I rally just don't like pressing shift, so whatever eliminates that is good. The snake cased style (including with the struct keyword) is very DOS-like. For example `union REGS` and most of extra libraries. Most DOS code is written in this style even before DJGPP and other UNIX-like compilers became commonplace.

If it reduces strain on my wrist, it is the right thing to do.

But I think different things should actually look different. So here are some new rules that reduce holding shift.

```
Enum_Case
function_case
struct aggregate_type
variable_case
```

I should also use more than one finger on the shift key, even if it it slows me down.

Snake case is also easier to read. Code is more frequently read than written, so readability is important. Snake case looks like a sentance while PascalCase only provides faster typing speed, which isn't too important IMO.

My best code so far was written with snake case, so that is what I will use.

Unsigned is a very long keyword to type. I will use a macro shortcut for it. There is no point in using defines.

## Memory hooks for BDA

The BDA starts at 0x400 and it is directly above the IVT. I can use memory hooks to perform instancing (not null checks though). but I need to be sure that it does not come with performance penalties.

DOS normally loads at address 0x600.

That is basically the standard address. Usually the data segment starts there OR it is different in the case of DOS using the small 64k+64k model.

FreeDOS and most newer MS-DOS versions likely use different segments.

FreeDOS does still have the concept of IO.SYS and it loads it in a different segment even though it is the same file. The address is 0x200.

Fixed data for IO.SYS drivers is not outside fo the zero page.

Fixed data for the rest is still in the zero page.

Anyway, it is possible that slowdown can occur.

## Instancing with paging idea

This idea would effectively require FreeDOS as the main DOS kernel for OS/90, but I could in theory change some fields in the DOS data segment so that there is a page alignment guarantee. It would require a lot of modifications to the build process.

I have yet to build a working ia16-gcc compiler toolchain to do this on my macbook, unless I am willing to use docker.

I could actually make heavier use of docker specifically for that. VSCode allows using it as a project directory.

Getting ia16-gcc to work on macOS was a nightmare and I never got the library and linker definitions working, so it was just an assembly generator. However, I have gotten more familiar with building the GNU toolchain correctly, so I could try and repeat the process.

By the way, the extent to which I can use FreeDOS is debatable. As a dependency and a technical reference, it should be fine, but I must make sure I never use code or copy comments verbatim.

I do not want to make FreeDOS a dependency though, so this cannot be done.

Switching the BDA is extremely inconvenient, and capturing access to the zero page makes performance very slow.

# 28 August 2026

## Full instancing

It does not actually solve the theoretical problem. That is, we cannot spawn a thread and wait for it if that thread then attempts to access DOS because it will never happen.

Even with full instancing, this remains a problem, and it is one that actually doesn't have a solution. Fork and join should never be used anyway.

It is actually a totally dangerous thing to do. Implementing async IO is the main danger and in OS/90 it is impossible without 32-bit driver support.

Anything that is called by real mode while DOS is locked to complete a service cannot ever simulate an INT instruction and have it go the V86 mode or it WILL deadlock!

That is because once DOS accesses non-reentrant data that cannot be swapped, it simply has to complete. If another thread tries to acquire it, it will have to wait, and if the main thread depends on it, then it will fail.

It isn't a major problem and doesn't happen unless deliberately programmed. Fork and join should never be used in OS/90, but I cannot make such broad assumptions.

The advantages are orthogonality and interrupt handling is more logical.

SV86 was revised earlier so that it could be preemptible and therefore thread local. This isn't incompatible with IRQ handling, but only one can be safely allowed at a time since some actually check the DOS semaphore for reentrance.

This does make interrupts not threaded in the case of redirected ones. And if SV86 is already active, would I interrupt the one using it?

Partial instancing and locking of SV86 has its problems, mainly with invoking itself.

Could I not allow threads to be spawned by the current one if the thread is still in a critical section? As in, it would have to wait?

Full instancing is significantly slower than partial instancing. Each thread is meant to have an instance.

> It is already a bit slow with the CDS array. I wish it could be switched quicker, but it would require extensive modification.

I will be making no changes for now.

I really should think about this. Allowing only one thread in nested execution is fine.

Interrupts not being physically off may be a problem for BIOS and DOS driver code when reflecting. Disk transfers tend to happen in ISRs.

T1 does not currently allow access to paged memory and is very restricted. Also, swapping cannot work if the BIOS itself is being used to swap and it accesses non-present pages!

Threads handling interrupts can recieve a different priority level for this purpose then. IRQ priority should be VERY high, enough to complete a PIO disk transfer before context switching.

> I don't know if PIO transfers can even be broken up safely.

ATA sends interrupts for each sector or each block (usually 4K or 8K), which can be transfered quite fast because it is in the HD cache. The floppy controller sends one per sector only (I think) and uses ISA DMA, which is virtualized and fully asyncrhonous, so the actual ISR is very simple. Point is, both should be handled in about 1 ms.

# 28 August 2026

Basically, no interrupt will actually take that long. IF=0 the whole time through, so it has to keep things fast to avoid latency.

Disks will always be asynchronous either by DMA or the internal disk cache.

## Conclusion

Simulated interrupts that go to real mode can still leave the real interrupts on. However, it is critical to emulate the DMA as early as possible.

At least one buffer is needed for the FDC. The size of it isn't larger than 18K even with worst case formatting that isn't even standard.

## Instancing, again

Limiting OS/90 to FreeDOS isn't what I originally wanted, but it would improve system performance significantly. Copying 480 DWORDs is not cheap.

## One thread in "SV86" reviewed

If I want interrupt reflection, I can perform this by interrupting the nested execution of the thread currently in it, or send the interrupt to the correct VM, usually the system one, and I can avoid instancing. Then I can avoid having to instance large amounts of data.

The goal was to exceed what VMM32 could do, or accomplish it with lower resources.

Yes, but I lose the ability to simulate the INT instruction for arbitrary threads.

Do I? Not necessarily. Any thread can enter V86 mode. In the current design, critical sections will assert total control over DOS, which is essentially a lock. For the BIOS, I will have to do what I have already done before.


The problem is still the same. If I allow NX86 for only one thread, simulating an INT for an arbitrary thread is different. I may have to wait for the lock to be released.

The improvement over SV86 is that it works correctly with DMA, can use pageable memory, and does not block the system completely.

The longest operations in DOS will block access to it anyway, whether it is INT 13H calls for IO or whatever else. The exception is character IO which does also need the critical section. DOS asserts one every time it tries to access an installable .SYS driver.

However, character IO will be mostly trapped anyway. INT 10H cannot ever go to the BIOS because it will try to change VGA registers that are not emulated.

INT 21H functions for stdio will also avoid calling the driver since it is much slower than doing it in 32-bit PM (requires one more mode switch).

It is also still possible so simulate INT for an arbitrary thread or VM.

There are still ways it could fail, though.

## About fork and join

It seems to be literally impossible.

At least with instancing I can use the critical section hooks and swap out the DOS data segment with the full instancing method. Otherwise, it is basically impossible to handle fork and join.

So no changes should be made.

Critical section means that instance swapping CANNOT happen. It does not prevent preemption. It is often used before calling the BIOS, so it should immediately lock all nested execution that goes to real mode.

> Can I use both though?

I won't bother changing it. The current approach works fine.

## Swap-always and time/date

Obviously it is safe to use swap always, but there are fields that should be consistent, like date and time.

The timer interrupt needs to update a BDA field (not instanced) and also the RTC.

## Threaded IRQ and EOI

The EOI will have to be sent when the ISR completes, as usual. As I have said before there is the possibility that servicing takes too long, and in that case, errors can happen.

I will not automatically send EOI because then devices will think the interrupt is done, when it isn't.

## RTC interrupt

The RTC generates interrupts at a rate of 1024 hz.

It is not enabled by the BIOS though, and most operating systems don't use it. This is correct because IRQ#0 has the highest priority while RTC is IRQ#8.

## Reconsidering SV86

Am I avoiding this because I do not want to spend time thinking about a solution?

DOS has full control over the critical section status. If it "starts a thread" and waits for it, or has the kernel do it, then the risk of deadlock is unavoidable no matter what. If it was possible, I would make the type of instancing an implementation detail (it essentially already is).

Point is, improper use of critical sections is still a danger. When the critical section is up, there is no entering DOS until it is left.

So my reasons for full instancing are a bit contrived. The DOS kernel spends most of its time doing IO and calling the BIOS, so full instancing gives very little benefits to multitasking smoothness and arguably it makes it even worse due to waiting latency that happens either way and copying 1920 or so bytes (+ or - the clock or break/printer echo stuff).

Interrupts are completely asynchronous events can can change the control flow of any thread it is routed to. The only issue is that if the thread is in kernel mode, it cannot possibly recieve an IRQ. One can perhaps be scheduled for execution before system exit, but that is something else I need to consider. Only an IRQ, not a software interrupt. Otherwise I would need to wait for the thread to be in ring-3.

Scheduling is necessary so that it can at least actually get done and finish with a physical EOI.

Scheduling a software interrupt will have to be done FIRST before the kernel does anything else. The aim is different for both. Software interrupts need the kernel to simulate, while hardware interrupts need the kernel to set aside time for them.

> I may need to handle scheduling multiple interrupts though. Only 15 interrupt levels exist.

Does any of this actually work? I know the PIC can be configured to send EOIs to a specific vector, which would be optimal here, but turning interrupts back on and not sending the EOI is very dangerous. The device will actually think it was handled, which can have any assigned meaning. The UART interface may assume it can send another one for example.

So I can either enable specific EOI or expect that feature to be broken on real life hardware and not use it.

It does exist, and apparently Linux uses specific EOI instead of the general method. It is critical to do this.

ChatGPT claims that fully nested mode is normal. I am not sure what this is, or if I enabled it correctly. It handles correct priority for cascaded interrupt levels, so yes, it should be enabled.

## Can OS/90 really not fork and join?

There are ways to accomplish the same thing. Async IO defers work to another thread and continues the other one, so it would never be the cause of issues.

IDK if fork and join would even work at the user level. The implication of this is so bad that pthreads would not work, and I believe there are cases in USERSPACE where deadlock would occur.

Obviously if the driver stack is 32-bit, this is never an issue, which is a good thing, but it isn't always the case or even an option for some users, and won't be until all drivers are made to be 32-bit.

IDK what I was saying, in userspace this is insignificant, which is good enough anyway. But for the kernel, I do not want to actually bad fork and join.

The exact scenario that would fail is that INT 21h goes to DOS directly, then it calls an INT that is trapped and spawns a thread and waits for it to finish, and that thread calls INT 21h.

It doesn't ever complete. If DOS were not in a critical section, swapping could be done. If DOS is in a critical section, there is nothing that can fix this.

There is a way, and it would involve sending INT 21h or whatever other nested execution v86 INT to the thread that we want to block until the completion of the other.

The idea is:
- INT 21h reflected to nv86
- It calls my hooked interrupt
- I spawn a thread
- That thread calls INT 21h
- It sends it back to main thread?

It is kind of pointless though. There is no reason to make another thread and wait for it to finish within one single system call. If we have to block the main thread, then there is no point.

The other thread also does not have to actually be a DOS host at all, and shouldn't be if it's only to perform a service. It can simulate INT for the main thread, but it can only be scheduled, not immediately performed. It will not even have a DOS instance at all.

The deadlock is an immediately noticable software bug that can be avoided and does not limit functionality.

Function calls used to implement pthreads will be all 32-bit, so they cannot possibly cause a deadlock.

## Simulating INT

The scheduled simulated INT can be set while the thread is in kernel mode, but it can actually service it if it wants to.

For prevention of deadlocks, this could actually work.

> I only need to worry about locking INT 20h/INT 21h. There may not be a real need to lock other vectors. And I guess it is possible to lock vectors, but the risk of deadlock is too great.

# 29 August 2026

## IRQ 13

I have mentioned earlier that this interrupt is actually a valid system entry because it is a trap, even if given as an IRQ.

It should be disabled and reusable on systems with an internal FPU, because IRQs are a scarce resource. The PnP BIOS may report it as used but this can obviously be overriden.

DPMI 1.0 defines the coprocessor interface but nearly all 0.9 hosts support it anyway.

The 386 is the only compatible processor that actually uses the IRQ. The 487 is actually a full CPU, so there isn't any CPU except the 386 that has a separate coprocessor. That should be safe logic fr software to use, even if it can't use DPMI 1.0 functions.

It is supposedly widely supported by 0.9 clients, so OS/90 will have it. I believe Microsoft Windows implements it.

Windows 95 implements all of 0.9, the 1.0 coprocessor calls, and the true DPMI translation. OS/90 will likely have to provide translation to implement basic services in the C library more easily and allow drivers to operate with extended addressing and not risk memory corruption.

Sadly, DPMI programs tend to use very slow buffering, unless I find some hack to get around it, or perhaps modify the runtime.

## Nested execution discussion

I do not want to actually store 1920 bytes at all. Not doing so means more for the CDS array or whatever else.

What was I saying earlier? The idea of locking vectors.

Deadlocks are not as likely as they appear, unless the INT call goes in circles, which could technically happen.

INT 20h/21h could be locked for example and another INT call could invoke it

> I am NOT doing full DOS VMs, because it makes hardware sharing and legacy drivers way more complicated, and requires at least 256K of memory for each VM.

I will avoid this, because I cannot prove there are no deadlocks.

It isn't the worst idea. If the vector is locked, it needs to finish performing a service for a thread.

The only problem is circular invocation which could always happen, but is unlikely. There is also entering an INT level and then calling itself. DOS never does this with INT 21h but other services could use this for "composition" of functionality.

## IRET

There are times when IRET is perfectly legal to use. PM vectors return with IRET and the CS:EIP on the stack is exactly where it was interrupted.

THere are differences with exceptions because some of them are traps while others are faults, so their restarting location varies.

CS:EIP would be set to something that would cause a #GP if it is to signal a completed interrupt or exception.

# 30 August 2026

## Preallocation

I could add a system for allocating fixed data at startup, and if it fails, initialization also fails. DOS works like this.

So I would allocate page tables/directory, thread structures, and other information.

It does not add up to much, but avoids having static limits at compile time.

Sometimes virtual address space does actually have to be configured. Otherwise, in the worst case, I have to allocate 3x the physical space to account for gap pages.

Not really though, that would be a good use of preallocation. However, the MM will fundamentally need the ability to allocate memory for initialization.

## Review of DOS VMs

It is still possible to multithread a full DOS VM. For instance, a "system VM" can handle interrupts sent to legacy drivers.

However, this would be essentially non-functional without heavy amounts of translation at the driver level, because there are DMA transfers and buffers that need to work, and there is also the BIOS which cannot be entered by any VM except the system.

It could be possible to use aliasing to map buffers into upper memory for translation, but this is totally manual. DMA can be done through PCI as well, and that is even more dangerous.

PCI DMA does not have a controller and is only exposed to devices. So drivers that use UDMA will not work when calling INT 13H (which is presumably hooked), absolute disk reads (a DOS function), or other things.

This is already a problem. Multiple DOS address spaces makes it significantly worse. I cannot even do something clever like swapping out segments or whatever.

The UMA is also not useable unless backed by real RAM.

UDMA is still functional, but formatting and other things will probably not work. DOS uses its own private disk buffers that are always mapped.

BTW I cannot do anything clever like swapping out program to XM automatically unless it is done per thread with very slow copying.

Well, nobody should need to use a UDMA disk enhancer on OS/90, because I will write a driver for it. However, it is still mostly functional. It depends on how the driver manages buffers. If it preallocates in XM it will work fine.

The reason isolated DOS VMs cannot work, even if multithreading is allowed, is that legacy drivers cannot work without manual intervention of some kind.

OS/2 and Windows NT did this because they were fundamentally different operating systems that did not rely on DOS drivers at all.

If I want driver compatibility with little to no user intervention, then it cannot happen.

## C library files

Can I pass separate sections to an old GCC version? If so, IDK why I should separate everything into files. It makes compile times much worse due to fragmentation and repeated IO.

The issue is that some of them are assembled instead.

The advantage is being able to see at a glance what has been implemented. I think I will make no changes.

# 4 September 2026

The full VM idea may not be as unachievable as previously expected if drivers are shared or copied between VMs, and DOS can still be used as the native userspace of OS/90.

# 6 September 2026

I like to think of ideas for its own sake but sometimes I have to evaluate if it actually takes me anywhere.

However...

If I want the ability to safely call the BIOS, I could in theory run its code inside 16-bit protected mode and simply patch anything that manipulates segments. The only dangers consist of PM entry points that check the mode and try to load real PM segments, and unrecognized DMA interfaces that cause addressing issues.

The only way to truly be safe is to physically swap conventional memory, which is totally infeasible.

> Actually even that doesn't work

Regardless, DOS drivers are really only meant to exist for legacy support. I could have some concept of supervised access to PCI or other devices so that these drivers are totally safe, but it would require having actual drivers for them.

If I go the OS/2 route, which is not that bad and BTW I can still multithread DOS and make that part of userspace using the same ideas I have already described.

Legacy support then becomes a middle ground. If someone wants their old packet driver to work (lots of them out there), then there has to be some level of pass-through or emulation. Kind of like SB16 emulation in the mid 90's.

That, or arbitration. But it all requires the plug and play concept of a single device that owns system resources, and that device is then potentially controlled by a thread of execution.

By arbitration I mean only one at a time.

INT 13H is not particularly dangerous because it does not typically access user memory except when formatting or defragmenting. Defrag is something that should probably be done in DOS anyway, though, and these tools are actually not that hard to write.

It worked for OS/2 because it was its own operating system.

Full VMs won't happen, unless I want to let go of any legacy driver support.

# 16 September 2026 (IMPORTANT)

I stopped working on this ever since I wrote some dumb journal entry separate from this project about how hopeless it all is, and told myself the next day to shut up and persist.

So now I am here again and I don't know what comes next.

If I am being perfectly honest, I don't plan to go very far with the OS at all. It isn't my "brain child" or anything like that. I felt that way 3 years ago, but feelings change.

OS/90 is mostly following standards that have existed for decades. The C language, the SysV ABI, DOS, and everything else.

While my work with the shell is part of striking back at the annoyances of computing, it doesn't look that way for the rest of the operating system.

There are things I genuinely dislike about modern computing, including with the supposedly perfect UNIX.

This is important, regardless of what I end up deciding.

I am only going to make one operating system, and if it provides me an excuse to stop working on it and bring creating ideas to it, I should consider it a dead end and waste of time.

Obviously I will have virtualization and DOS binary compatibility. It will enhance DOS with multitasking within the same VM unless the user wants to make more than one.

I also can use the advanced scheduler design to implement userspace drivers and possibly a somewhat efficient microkernel, and on very old platforms.

Microkernels aren't perfect though. They generally introduce some concept of system integrity which does not have to be totally strict but it does limit throughput.

AmigaOS however was a genuine microkernel but it had much more relaxed memory protection. Processes could access each others' memory.

In OS/90, there are many things that if implemented as a ring-3 server would actually be quite efficient. The IOBP can be used to give them direct access to the disk, PCI configurations, and MMIO regions (risky).

The keyboard can be purely ring-3 for example. Interrupt handlers are already planned to go to ring-3 with a task switch.

This gets to one important issue, is the server a process or a library with extended access? I would prefer it to be a DLL with ownership over a memory range. Then multiple threads can be in it at once, making it reentrant, but it needs to sometimes call out to the kernel to perform something with higher privilege. It can only do this if its memory is marked as special.

Servers have more privilege than other ring-3 programs and libraries so they should be isolated from userspace and from each other. They should not be able to corrupt memory, even though I plan to use a shared address space.

Processes could also use segmentation. Their address spaces (including heap) can then grow. Read only access can be provided through FS or GS to other processes and their linear memory, but never write. This can allow for fast communication.

However, I need calling between them to actually work.

Because I don't have RDFSBASE I can use a safe ring-3 read-only alias. Modification isn't necessary.

> I only need to isolate servers. They can use a more controlled way of cross-calling.

Only the private data of the server needs to be isolated.

# 17 September 2026

## Microkernel design

The reason for this is that it is possible and can be done with minimal loss of efficiency, or changes to the existing concepts.

These features will continue to exist:
- Receiving interrupts in ring-3 (user and server)
- Access to IO ports with emulation
- Exception hooking

I should not base privilege on address spaces though to avoid tricking the server into thinking another server is calling it.

Some features of DPMI can and probably will be implemented as a ring-3 server.

> The FS or GS segments can be used to privileged resources. If the server has it, it has access to some private resource like page table entries. It is still critical to ensure it doesn't leak out, but it shouldn't, since it is ring-3. Thus the memory manager can be implemented in ring-3. Implementing servers as libraries makes it difficult to prevent.

Obviously the MM crashing would be the end of the system, but it can be debugged with userspace software.

That is another important point. Servers should be able to use the entire C library.

This actually makes the OS smaller and more flexible. Obviously this has integrity implications that the programmer must be aware of. Buffers allocated by malloc should be understood as belonging to the user.

> Server entry requires state to be changed. Using FS or GS has security implications because it is no longer thread-local.

Even if not leaked to userspace, it could still be accessed

> Remember that segmentation cannot apply to DOS programs in the same way, snce it can create them arbitrarily. It requires some additional security so that the program is given safe access.

## Servers as libraries

The MM is often not a server in microkernels, or it is partially implemented in supervisor.

However, initialization of the kernel only requires allocation, not freeing.

MM is the only server that should ever access page tables or directly receive page faults or #GP.

## Protecting page tables

Flat model segments may be creating by programs, and they should be implicitly "trimmed" to avoid touching reserved data.

With this, I can access the page tables in ring-3.

However, there are problems with this. TLB flushes require elevation, which kind of makes it pointless if the goal is to deliberately improve performance.

There is an accessed bit (not dirty). It can actually be set to 1 by default, and then pages that haven't hit the TLB can be updated at no cost.

> Does the TLB actually work like that? Yes, even if it uses sets. The accessed bit

The kernel will do no more than report free memory ranges detected at boot time and provide an interface to flush the TLB.

Allocating memory should therefore not require mode switches. Freeing likely will.

# 18 September 2026

## The OS

I will create a new repository for the project, since this one is obviously filled with outdated info but is a good reference for DOS internals and ensuring that OS/90 is actually capable of emulating DOS.

## Dcoumentation

I will take a different approach to dcoumentation.

Device drivers will be co-developed with documents detailing how they work. Writing _IS_ understanding. Using an LLM or OSDev to obtain documentation doesn't help me learn, and if anything, hurts my productivity. That does not mean I will not second hand sources since they are sometimes written by people that have tried it themselves.

I will contribute to the OS development community with documentation and is tied to working implementations, which is very valuable.


