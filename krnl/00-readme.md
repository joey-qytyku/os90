# The OS/90 Kernel

## Memory manager

## OS/90 Kernel Mode Transition Sequencing

Most kernels have a basic trap frame method of saving the user's registers and only one active context is maintained. OS/90 is no different, but it has a few special requirements required for implementing an operating system like DOS in a virtualized subsystem, and also to implement interrupt handling within schedulable entities.

OS/90 can call userspace from the kernel, and userspace can in turn call the kernel. Userspace can claim interrupt vectors and if authorized, exceptions. This requires retained state because the context of the kernel is transient and destroyed upon exit to the client, as done by other operating systems.

Fundamentally, the OS uses a stack data structure for each thread to simulate the way it would work in the 8086, as if there were no rings or protection.

> We need to be able to simulate for the client from ring-3, right?
> I need to carefully think about the absolute minimum work the kernel must do. It certainly needs to be able to route SWI and HWI.

> I should support elevation of privilege to allow calling the BIOS in any ring-3 VM.

### Hardware Interrupts

> Why not switch to a different thread though? Well, because it is a microkernel. But keep in mind this does have downsides. The most major is the unpredictable latency, unless I work around it in the scheduler.

> FLAG: The problem with scheduling an interrupt to execute after a system entry is that it is totally unusable for hardware interrupts.

> Not necessarily. It requires perhaps one more ms granted to the thread. This should be possible even with counters, since it just adds one.

Because OS/90 uses a microkernel, all interrupts are generally handled in ring-3. Handlers can overlap because of non-specific EOI signals, and they can access virtual memory. To the programmer they behave like UNIX signals. IOPL is elevated to allow sending an EOI until an IRET instruction.

When a hardware interrupt occurs, the thread is compelled by the kernel to continue execution at a handler. The thread is switched to 32-bit protected mode. Because the IRET instruction is not privileged, this requires using a thunk.

> The scheduler calls specialized routines for modes and rings.

> The floating point exception vector is essentially a software interrupt, since it is triggered by an instruction. OS/90 requires a numeric coprocessor.

### The service stack

Each thread gets a sevice stack of unspecified length. It is filled with records of this format:
```
struct sste {
    unsigned short type:5;
    unsigned short io_elevate:1;
    unsigned short payload[2];
};
```

The stack entry type can be:
* SSTE_Kernel: On interrupt return, go to kernel continuation
    - Use case -- we want the kernel to call userspace, user returns
* SSTE_V86: On interrupt return, go to virtual 8086 mode
* SSTE_PM:
* SSTE_Irq:
* SSTE_VIrq:

### Examples

> Saving registers isn't required for the DPMI host, so we don't do it for any interrupts.

The user program is in V86 mode. It calls an INT that the kernel determines should be handled by a 32-bit handler (DPMI real mode callback).

The stack:
- SSTE_V86
- SSTE_Kernel

The flow of this operation will be:
- INT encountered in V86 mode of the thread, switch to kernel
    - Does the thread have a handler in the IVT?
        - It does
    - Is it a real mode callback
        - Yes
    - Kernel

> Even if interrupts are like UNIX signals, how do I know that they are safe to make system calls or access paged memory? There are cases in which there could be serious reentrancy problems.

> Not really. The ISR isn't reentrant, and the HW has its line masked.
