# INT 30h

`INT 30h` is the system call interface of OS/90.

The function code goes in AH.

Most of these calls are for internal use.

## Virtual 8086 Mode Helper Calls

### Trap XMS call (01)

Invoking this causes the 32-bit XMS implementation to be invoked. It is the same as detecting XMS using INT 2Fh and using the far pointer.

The kernel patches it into XMS driver's entry point.

### Simulate far call

> I can use another indirection to make the size smaller.

Because far call is not a trapped instruction, protected mode software that tries to hook it needs it to call the correct handler.

`vm_id` indicates ownership. It corresponds to the explicitly shared state between all threads of a single DOS process. A program that has multiple threads will always access the same pool of real mode callbacks.

## OS/90 Native Interface

### Memory services

Anything provided by DPMI is not implemented here. DPMI memory handles are 32-bit and are the same as the `MEMHND` type in the memory manager. DPMI functions that take sizes in bytes will be rounded correctly to pages if needed.

> OS/90 does not implement most of DPMI 1.0 and does not allow programs to modify page bits or recieve page faults

```
Allocate memory and obtain handle.

IN:
	AX  = 0x8000
	EBX = Number of 4K pages
OUT:
	EAX = memory handle, 0xFFFFFFFF if error
```



```
Reserve linear region

```

- Map handle to linear region
