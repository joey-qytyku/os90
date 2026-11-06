/*
    Copyright (C) 2022-2026, Joey Qytyku

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice,
    this list of conditions and the following disclaimer.

    2. Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.

    3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
    AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
    IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
    ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
    LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
    CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
    SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
    INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
    CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
    ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
    THE POSSIBILITY OF SUCH DAMAGE.
*/

/* If you want to tune alignment, just rewrite this in assembly */
#error ""

#include <krnl/thread.h>
#include <krnl/task.h>
#include <krnl/sv86.h>
#include <krnl/seg.h>

#include <stddef.h>

/* Used to get their addresses. */
extern char EXC_0;
extern char ISR_1, ISR_REST, IRQ0;
extern char END_DATA;
extern char BSS_SIZE;

enum {
    GDT_NULL  = 0x00,
    GDT_CSEG  = 0x08,
    GDT_DSEG  = 0x10,
    GDT_TSS   = 0x18,
    GDT_LDT   = 0x20,

    /*  Used for IRQ reflection to real mode, because switching to 16-bit PM
        must be done first. */
    GDT_RM_CS = 0x28,
    GDT_RM_DS = 0x30,

    /*  */
    GDT_USRDS = 0x38,

    /*  The leaked MS true DPMI documents define this as a segment that the BDA
        can be with in both real mode and pmode. Was deprecated but still used.
        It must point to 0x400.
        This is strange because it would not even work in ring-3 due to RPL=0
        but for some reason it really is required. It has R3 r/w access. */
    GDT_WIN16 = 0x40,
    GDT_USRCS = 0x48,
    GDT_COUNT = 10
};

/*  Ought to be enough for anybody. Only one LDT exists for the system.
    THIS FIELD MUST BE COHERENT WITH BOOTLOADER. */
#define LDT_COUNT 128U

/* Not the real IDT structure. */
struct idt_init_ent {
    /* Ring-3 descriptors should exist in the LDT too, for OS/90 programs. */
    #define IDT_R0(SEG) (0x8F00U | ((SEG) << 16))
    #define IDT_R3(SEG) (0xEE00U | ((SEG) << 16))
    unsigned info;
    void*  off;
};

/*  Anything here will be in the .init section. The bootloader depends on
    some offsets. */
struct fixed_data {
    void* f_init_jmp_adr;
    unsigned short f_init_jmp_seg;
    unsigned short f_startup_imr;

    /*  Next two are used to describe regions of memory. The XMS manager is
        used to allocate them in the bootloader. OS/90 can allocate memory
        in 6 contiguous regions. The XMS manager can use E820 or one of the
        older methods to detect these ranges. Depending on how extended
        memory has been used, these ranges may be necessary. The largest
        possible blocks are always allocated until no more whole pages exist.*/
    unsigned f_region_base[6];
    unsigned f_region_size[6];
    struct segd f_gdt[GDT_COUNT];
    struct segd f_ldt[LDT_COUNT];
    struct idt_init_ent f_idt[0x78];
    struct tss f_tss;
}Fixed_t;

#define SC(BASE, LIMIT, A, XA) \
{ (LIMIT) & 0xFFFFU, (BASE) & 0xFFFFU, (BASE) >> 16, (A), (XA), (BASE) >> 24 }


#define access_cseg 0x9AU
#define access_dseg 0x92U
#define access_tss 0x89U
#define access_ldt 0x82U

#define limit_tss (sizeof()-1)
#define base_tss  (offsetof(Fixed_t, tss) + 0x100000)
#define base_ldt  (offsetof(Fixed_t, ldt) + 0x100000)
#define limit_ldt (sizeof(ldt)-1)

__attribute__((__section__(".init")))
struct fixed_data fixed_data = {
    (void*)EntryPoint, 0x0008, 0

    /* Region base and size arrays. Used by the bootloader. */
    {0}, {0},

    /*  OS/90 emulates all IO in T2, so IOPB base is set to invalid offset
        to deny all. */
    { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0xFFFFU },

    /* The GDT */
    {
        /* Base address    Limit           Access rights   ExtA
        ***********************************************************/
        SC(0,              0xFFFFFF,       access_cseg,    0xC0  );
        SC(0,              0xFFFFFF,       access_dseg,    0xC0  );
        SC(base_tss,       104,            access_tss,     0x00  );
        SC(base_tss,       LDT_COUNT*8-1   access_ldt,     0     );
        SC(0x400,          255,            access_ldt,     0     );
        SC(0xFFFF0,        0xFFFF,         access_cseg,    0     );
        SC(0xFFFF0,        0xFFFF,         access_dseg,    0     );
        /**********************************************************/
    },
    /* Local descriptor table, zeroed automatically */
    { {0} },

    {   /* FLAG: Remember, not all of them are defined.     */
        {IDT_R0, EXC_0},
        {IDT_R0, EXC_1},
        {IDT_R0, EXC_2},
        {IDT_R0, EXC_3},
        {IDT_R0, EXC_4},
        {IDT_R0, EXC_5},
        {IDT_R0, EXC_6},
        {IDT_R0, EXC_7},
        {IDT_R0, EXC_8},
        {IDT_R0, EXC_9},
        {IDT_R0, EXC_10},
        {IDT_R0, EXC_11},
        {IDT_R0, EXC_12},
        {IDT_R0, EXC_13},
        {IDT_R0, EXC_14},
        {IDT_R0, EXC_15},
        {IDT_R0, EXC_16},
        {IDT_R0, EXC_17},
        {IDT_R0, EXC_18},
        {IDT_R0, EXC_19}
    }
};

/*  Exceptions are ring-0 because only the CPU has the right to invoke them,
    except for overflow. This is also necessary because BIOS INT calls use
    the vectors and it needs to be caught. */

void kmain(void)
{
    /*  Enable page write protection in ring 0. Works on 486 and higher.
        Writes to read only pages in all rings are UB in OS/90. */
    __asm__ volatile (
        "mov %%cr0,%%eax;"
        "orl $(1<<16),%%eax;"
        "mov %%eax,%%cr0;"
        :::"memory", "eax"
    );

    /* Reset the TLB */
    __asm__ volatile (
        "mov %%cr3,%%eax; "
        "mov %%eax,%%cr3; "
        :::"memory","eax"
    );

    __asm__ volatile("jmp .":::"memory");
}

__attribute__(( __noreturn__, __naked__, __section__(".init") ))
void entry(void)
{
    __asm__ (
        "xchg %bx,%bx \n\t"
        "movl $(0x100000+65520), %esp \n\t"
        "jmp KernelMain"
    );
}
