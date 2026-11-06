/*******************************************************************************
    Copyright (C) 2026 Joey Qytyku

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice,
    this list of conditions and the following disclaimer.

    2. Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

    3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
    CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
    SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
    INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
    CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
    ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
    POSSIBILITY OF SUCH DAMAGE.
*******************************************************************************/

#ifndef _Sched
#define _Sched

/*  Task state segment. Only esp0, ss0, and the iopb offset matter.

    OS/90 doesn't maintain an IOPB for each task because it is 8192 bytes
    so it is configured to deny all and instructions are fully emulated in
    software. */
struct tss {
    unsigned task_link;
    unsigned esp0;
    unsigned ss0;
    unsigned esp1;
    unsigned ss1;
    unsigned esp2;
    unsigned ss2;
    unsigned cr3;
    unsigned eip;
    unsigned eflags;
    unsigned eax
    unsigned ecx;
    unsigned edx;
    unsigned ebx;
    unsigned esp;
    unsigned esi;
    unsigned edi;
    unsigned es;
    unsigned cs;
    unsigned ss;
    unsigned ds;
    unsigned fs;
    unsigned gs;
    unsigned ldt_seg;
    unsigned short reserved;
    unsigned short iopb_offset;
};

/*  The FPU has a data and code segment, along with pointers for each.
    In protected mode it has a different format than real mode. It depends
    where the instruction is invoked, which for the scheduler is always PM.

    Most programs do not use the FPU so not each thread gets a context for it.
    The FPU is not safe to use in kernel mode. */
struct fpu_ctx {
    dwrd_t ctl_wrd;
    dwrd_t sts_wrd;
    dwrd_t tag_wrd;
    dwrd_t fpu_ip;
    word_t opcode;
    word_t fpu_cs;  /* code segment selector */
    dwrd_t data_off;
    dwrd_t data_seg;
    byte_t registers[80];
};

/*  It must ALWAYS be 80 bytes long, or 20 32-bit entries.

    Invariants:
    - if in ring-0, eflags.vm == 0
    - if in ring-3 and eflags.vm == 0 then all pm segs must be valid.
    - whether a task is running or not, this structure is always the image of
      all gprs and sregs.
    - ring-3/v86m, the real mode segment registers are undefined because they
        do not exist! The CPU handles pushing them when exiting V86 mode, which
        it does not do in PM.
    - In whatever mode, CS:[E]IP and SS:[E]SP must always point to valid memory
        or the client code is erroneous.
    - In non-v86 PM, SS must point to a writeable segment, CS must be executable.
    - The structure has no defined invalid state.

    If the invariant is broken, there is certainly a kernel or driver bug.
    Any of these conditions being broken will surely cause a system-wide crash.

    Valid segments are required because trying to enter the process will cause
    an exception. This is not because a task may recieve an exception.
    Referencing the GDT is fine if it is ring-3.

    CS:EIP and SS:ESP for the same reason require validity because a program
    cannot enter an invalid state legally without causing an exception anyway
    (these registers cannot be loaded with garbage) and once again the task
    switching code cannot even enter the thread because IRQ handlers cannot
    cause exceptions. */
typedef struct {
    #define I86_C 0x0001U
    #define I86_PF 0x0004U
    #define I86_AF 0x0010U
    #define I86_ZF 0x0040U
    #define I86_SF 0x0080U
    #define I86_TF 0x0100U
    #define I86_IF 0x0200U
    #define I86_DF 0x0400U
    #define I86_OF 0x0800U
    #define I86_IOPL 0x3000U
    #define I86_NT 0x4000U
    #define I86_VM 0x00020000U
    #define I86_AC 0x00040000U

    unsigned eax;
    unsigned ebx;
    unsigned ecx;
    unsigned edx;
    unsigned esi;
    unsigned edi;
    unsigned ebp;

    /*  Pushed by the kernel on system entry unconditionally. They are NOT
        valid after leaving V86 mode. */
    unsigned pm_es;
    unsigned pm_ds;
    unsigned pm_fs;
    unsigned pm_gs;

    /*  The IRET frame. Always pushed after exiting from ring 3. Otherwise,
        ESP and SS and invalid and should NOT be accessed. */
    unsigned eip;
    unsigned cs;
    unsigned eflags;
    unsigned esp;
    unsigned ss;

    /* Pushed by the CPU if exiting from V86 mode. */
    unsigned v86_es;
    unsigned v86_ds;
    unsigned v86_fs;
    unsigned v86_gs;
}Regs_t;

/*  While the structure is defined as 80 bytes, not all of them at the end are
    valid depending on where we exited from. */
enum { __regs_is_80_bytes_long = 1/(sizeof(Regs_t) == 80) };

/* Why not try this field naming? Less characters and still searchable.
    FLAG: Threads should contain the full instance and the CDS array.
    I should limit LASTDRIVE at boot time so that one 4K structure can manage
    the context. The DPMI context is shared by threads. */
typedef struct {
    Regs_t tRegs;
    void* tKrnl_stack;
    void* tVm;
    struct fpu_ctx* tFpu_context;
}Thread_t;

/* Not to be modified outside of the scheduler, READ ONLY */
extern Thread_t* g_current_thread;

#endif /*_SCHED*/
