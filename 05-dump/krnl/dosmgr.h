/* Updated 3 Aug 2026 */

#ifndef _Dosmgr_h
#define _Dosmgr_h

#ifndef __TYPE_H_INCLUDED
#include "type.h"
#endif

#define Max_Rm_Callbacks 90U

struct fptrw {
    unsigned short off;
    unsigned short seg;
};

/* The memory control block structure. */

struct mcb {
    unsigned char type;
    unsigned short psp_seg;

    /* Number of paragraphs */
    unsigned short size;
    unsigned char _resv[3];

    /* Display name, usually the base name of the program. */
    unsigned char name[8];
}__attribute__((__packed__));

/*  Current directory structure. Temporary instances exist in the SDA
    and an array exists in the LASTDRIVE area. It is 88 bytes.

    The CDS is instanced so that each DOS program can be in a different
    directory for each drive.

    Read BLOCKDEV.md for more information on how it works. */
struct cds {
    /*  Paths in DOS are 64 bytes but for UNC support and because it needs to
        store the drive letter (despite being associated with a drive)
        the name is null-terminated and 67 bytes total */
    unsigned char cds_name[67];

    #define Cds_Attr_IFS (0x8070U)
    unsigned short cds_attr;

    /*  Pointer to drive parameter table. The OS/90 VFS converts drives
        to IFS or remote drives but uses the information if available. */
    struct fptrw cds_DPB_fptr;
}__attribute__((__packed__));

/*  The list of lists is part of the DOS data segment. RBIL is the most
    reliable reference because it has changed in newer DOS versions.
    Starts at -12 from the official offset. */
typedef struct lol {
    unsigned short sharing_retry_count;
    unsigned short sharing_retry_delay;
    unsigned       current_disk_buffer;
    unsigned short unread_con_input_offset;
    unsigned short first_mcb_seg;
    struct fptrw   first_dbp_fptr;
    struct fptrw   first_sft_fptr;
    struct fptrw   clock_dev_hdr_fptr;
    struct fptrw   con_dev_hdr_fptr;
    unsigned short max_bytes_per_sector;
    unsigned       _buffer_thing;
    struct fptrw   cds_array_fptr;
    unsigned short fcb_dontcare[3];
    unsigned char  num_block_devices;
    unsigned char  lastdrive_count;
    unsigned char  null_dev_hdr[18];
    unsigned char  joined_drives_count;
    unsigned       idk;
    struct fptrw   setver_prog_lst;
    unsigned short doshigh_unused[2];
    unsigned short buffers_count;
    unsigned short lookahead_buffers_count;
    unsigned char  boot_drive; /* 1=A */
    unsigned char  flag;
    unsigned short extmem_dont_use;

}__attribute__((__packed__));

/* This is not the official starting location */
typedef struct {};

/*  Drive parameter block. This is stored by the DOS kernel for any drive that
    is accessed through its FAT driver. Do we actually need it though? */
typedef struct {
}DPB;

struct psp {
    // A sequence which leads to the termination of a program.
    // INT 20H is not to be used by any DPMI program while in protected mode.
    unsigned short int20h[2];

    // Segment of the first byte available to a program. Mostly useful for EXE
    // programs since the PSP is allocated separately.
    unsigned short progmem_top_seg;

    unsigned char reserved;

        // Seems to be deprecated. Supposedly a far call to DOS.
    unsigned char call5[5];

    /*
        These are mostly deprecated. FLAG: Are you sure?
        Probably used to save the previous vectors.
    */
    struct fptrw terminate; /* These are supposed to be deprecated */
    struct fptrw ctrl_c;
    struct fptrw critical;

    /* Internal. Program should not access. */
    unsigned short _parent_psp;

    /*  The default job file table. The size corresponds directly with the
        maximum number of open handles. The number of openable files is
        decided by the FILES=xxx directive in CONFIG.SYS.
        This default table is not used because 20 is far too small.

        OS/90 uses one JFT for the whole system. All processes can share all
        handles. */
    unsigned char jft[20]; /* Default, 0,1,2,3,4 */

    /*
        Segment of the environment block. Because programs are free to
        change whatever they want in the environment, it is totally impossible
        to make it global. A new one is created for each program. The shell
        is supposed to instantiate the environment variables, though it should
        NOT be the standard autoexec.bat file. Default name is OS90AUTO.BAT.
    */
    unsigned short env_seg;

    /*
        This is used by DOS internally because it switches stacks when
        calling INT 21H functions. It will automatically do this,
        which is fine.
    */
    unsigned _saved_stack;

    /*
        Size of the JFT in bytes, or how many handles. It is 256 in OS/90
        regardless of the SFT size.
    */
    unsigned short jft_size;

    /*  SEG:OFF pointer to the JFT. This will not be within the actual PSP.
        OS/90 resizes it and sets the same value for every program.
        This is necessary to prevent any kind of catastrophic situation
        where the same file is opened.

    */

    struct fptrw jft_ptr;

    /*  If COMMAND.COM runs a program, this would point to the shell.
        The first program usually sets this to 0xFFFF. */
    struct fptrw prev_psp;

    /*  DOS version in BCD format. OS/90 has no need for SETVER.
        since it is done automatically. */
    unsigned short dosver;

    unsigned char reserved[14];

    /*  Sequence:
            INT 21H
            RET         */
    unsigned char int21h_retf[3];
    unsigned char more_reserved[9];

    /*  OS/90 does not use file control blocks. They should generally
        work but there is no guarantee. Ever since the multitasking DOS
        craze of the mid 80's, FCBs were essentially no more. */
    unsigned char    fcb1[16];
    unsigned char    fcb2[20];

    /* Length of command tail excluding the carriage return */
    unsigned char command_len;

    /* Command tail. Terminated by carriage return (\r or 0Dh) */
    unsigned char command[127];
};

/*  Note: The Disk Transfer Area is always at offset 80h of the PSP by default.
    It can be moved, including to the extended memory. (what???)
    Also note: OS/90 does not support file control blocks!

    DTA in DOS terminology just means the implicit seg:off that certain FS
    commands operate on. The address is part of the swap-always SDA.
    It is used by the network redirector API as a parameter.
    NOT THIS STRUCTURE, IT IS JUST ONE POSSIBLE DTA. */
struct search_dta {
    unsigned char internal[11];
    unsigned char attr;
    unsigned short time;
    unsigned short date;
    unsigned size;
    unsigned char fname_asciiz[13];
};

/* Every vector used by DOS besides INT 2[01]H */

/*  Called when a ^C is encountered at some point in execution.
    Normally only IO functions can be ^C'ed and programs can refuse to handle
    it. AH=33h can turn off break checking and this is localized to the process
    in the instanced DOS data (also part of the SDA)

    In PM this is ignored unless it is modified, and it is required to
    return! (DPMI 12.1.1)

    This is why some buggy 32-bit programs would refuse to exit on ^C.
    Not a problem on OS/90 though. */
#define CTRL_C_VECTOR 0x23

/*  INT 1Ch is used by DOS. It is called periodically when the timer ticks.
    TODO: Will OS/90 support this? Some TSR programs require it.
    However, it isn't too important. */
#define TICK_VECTOR 0x1C

    /*  Exit vector is different because the real mode version can be called
        even if a protected mode handler is active. This allows exiting to the
        shell when a DPMI program exits.
    */
#define EXIT_VECTOR 0x22

/*  Critical error. The handler for this is ordinarily implemented by the
    command shell, where it displays the infamous fail prompt.
    If the program runs standalone, the call will go unhandled and cause the
    VM to forcefully terminate.

    There is no getting out of it in practice. Cache flushing may occur
    to avoid data loss, perhaps, but this may not even be desired
    (causing even further corruption rather than changes discarded) */
#define CRIT_ERR_VECTOR 0x24


/*  Only the first one is required at all.
    Unused fields must be set to 0xFFFFFFFF.
*/
struct DPMI_freemem {
    unsigned largest_free;
    unsigned max_unlocked_pgalloc;
    unsigned addrspace_pages;
    unsigned freepages;
    unsigned addrspace_free;
    unsigned pagefile_pages;
    unsigned char reserved_FF[12];
};

/* Note that ^C does not require return in real mode.
     What?

    Yes. ^C is sometimes used to exit the program.
    It does have to return in PM though. I think?
*/

/*  What follows is the full structure used to represent a process in OS/90,
    which is a DOS program. Some things are instanced by DOS itself. The basis
    of that is the logic of "DOS can alway use an interal interface to access
    its data, making hooks ineffective."

    For that reason, this context won't contain many of the things DOS already
    does internally in its "undocumented" data segment. Examples include the
    CWD structure array, the current drive, currently executing program's PSP,
    and other things. Some of them are in the swappable data
    area and could in theory be changed out to allow safe reentrance.
    Some of these things are global, like clusters left in drives, the time
    of day, and other things. These are NEVER instanced because it could be
    dangerous.

    The swap-always portion of the SDA and the CDS array defined by LASTDRIVE
    are always instanced and fully thread-local for ring-3.

    DPMI 0.9 is basically a state transfer mechanism between real mode and
    protected mode. 1.0 added more complex semantics, such as giving an entire
    LDT and interrupt vectors to each process, but this is not widely adopted
    and takes away from the original intent of DPMI, which was to ensure
    programs entered and managed PM using a safely managed system-level
    interface.

    DPMI 0.9 requires a certain amount of cleanup from the client, such as
    releasing LDT entries and real mode callbacks, because it does not have
    the semantics that 1.0 has.

    Synopsis:
    ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
     Real mode local interrupt vectors
    ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    These are called first before trying to call the handler chain of the
    kernel and drivers.

    This data exists because the IVT is unsafe to directly modify in OS/90
    and local vectors must be invoked before system and DOS ones.

    ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
          PM Interrupt Handlers
    ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    Not including exceptions, because those already collide with IRQ vectors.
    These are for IRQs and software interrupts only. Contain a seg:off.

    DPMI requires that when the system is in PM, then PM handles it, and the
    same with RM too. Real mode callbacks were often used to send interrupts
    back to protected mode. This was for IRQs and INT calls.

    Exceptions always were handled in PM.

    ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
      How processes start/terminate
    ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

    OS/90 does not expect programs to clean up all resources upon termination.
    The following resources are deallocated:
    - All memory allocated by DPMI, XMS, or the operating system (i.e. CM, UMA)
    - Simulated IRQs routed to the VM
    - LDT descriptors allocated
    - File handles opened
        - OS/90 uses a global handle namespace and one JFT.

    */

struct process {
    unsigned proc_lock; /*needed?*/
    /*
        A full local interrupt vector table. This is looked up first
        before reflecting the INT to actual real mode.

        Real mode exceptions are never reflected through SV86 since it
        will never handle properly. If there is no handler set in RM,
        the exception will go uncaught and kill the program.
        286+ exception vectors are not to be relied on in real mode.

        DPMI requires that any IRQ that goes to the program uses the IVT
        or IDT according to the current mode, and goes through the reflection
        process as needed. Most programs will insert a callback routine
        in the IVT to ensure the same handling in both modes.

        Vectors such as exit, break, and critical error are all handled in
        real mode by default. The DPMI spec mandates that these vectors
    */
    struct fptrw ivt[256];

    /*
        The IDT applies to IRQs and INT calls (or related opcodes).
        Because the IBM PC overlaps the 286+ exceptions with BIOS
        interrupts, it is necessary to separate them.

        IRQ#0-7 overlap with exceptions that already get their own namespace,
        so they are practically reserved in the same way 8-15 are.

        DPMI requires all 256 vectors to be available.
    */

    unsigned short lidt_csegs[256];
    unsigned lidt_eips[256];

    /*
        DPMI requires 32 exception handlers to be supported for modification.
        This does NOT mean that all of them can be caught. OS/90 does not
        permit page faults from being caught since those are _too_ close to
        the memory manager.

        Full list of supported exceptions:
        - Divide by zero
        - Trap fault
            - unhandled and NOT reflected to RM
            - Unless set in PM, will fail!

        - General protection fault:
            - The OS chains to the client #GP handler if it cannot handle.

        - Stack segment fault
            - Similar to a #GP. Should work

        - Floating point exception
            This is used if INT 31H/AX=0E00H reports a 486 and above.
            All known 386 processors use the IRQ. Otherwise IRQ 13 is sent.

        - Align check
            - Enabled by AC in the flags.
            - Follows the usual rules.

        - SIMD stuff:
            - Not sure what you're going to do with these
            - Should technically work
            - The kernel must support SIMD. Not currently the case.

            - Page fault
            - DPMI 1.0 permits this, though it is not required.
            - OS/90 has its own way of handling page faults.
            - Not supported.

        DOS does not handle exceptions properly so the default behavior
        for these is really just to terminate the VM instead of reflecting
        to real mode, UNLESS a handler is already assigned in real mode.

        It technically has a divide by zero handler, that is not to be relied
        on at all.
        */

    unsigned short pm_exc_cs[0x20];
    unsigned pm_exc_eip[0x20];

    unsigned prog_flags;

    /*  The DPMI server must provide a real mode stack to use when simulating
        INT and far calls. This is the segment.
    */
    unsigned short rm_stack;
};

/*GetThreadSDA();*/

#endif
