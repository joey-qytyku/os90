/* Copyright 2026 */

        global DetectCPU

        section .text
;-------------------------------------------------------------------------------
; Must run only during startup. Updates the variable `cpu` with a value
; suitable for the DPMI CPU code revealed by INT 2FH/AX=1687H.
;
DetectCPU:
        ; CPUID may be called and it clobbers EBX
        push    ebx

        ; OS/90 will not run without a 386
        xor     eax,eax
        mov     al,3

        ; Attempt to clear the 486 AC flag
        pushfd                          ; Save flags
        mov     ecx,[esp]               ; Leave the original
        xor     dword [esp],4_0000h     ; Invert the AC flag
        popfd                           ; Update flags
        pushfd                          ; Save again
        cmp     ecx,[esp]               ; Was there a change?
        lea     esp,[esp+4]             ; Clean stack, no flags writeback
        jne     _done                   ; If change made, CPU is 386
        inc     dword [cpu]             ; Otherwise, increment CPU level by 1

_486:
        ; We do not want to enable AC in case this code runs in ring-3 for any
        ; reason.
        and     ecx~(4_000h)
        push    ecx
        popfd

        ; Does it have the CPUID instruction?
        ; Every Pentium has it, but not all 486 CPUs have CPUID.
        ; The idea is that if it is there, identify the CPU exactly
        ; whether Pentium or newer 486.

        ; If the ID bit is immutable then CPUID does not exist
        pushfd                          ; Save flags
        mov     ecx                     ; Get original copy before changing
        xor     dword [esp],20_0000h    ; Invert ID bit
        popfd                           ; Update EFLAGS
        pushfd                          ; Load it again
        cmp     ecx,[esp]               ; Did it change?
        lea     esp,[esp+4]             ; Cleanup
        jne     _has_cpuid              ; It has CPUID

        ; If it has no CPUID then we are sure it is a 486 since all later
        ; models have it.
        jmp     _done

_has_cpuid:
        ; CPUID EAX=1
        xor     eax,eax
        inc     al
        cpuid
        shr     eax,20  ; Obtain extended family ID
        and     al,7h

        ; This is an authoritative CPU code.
        ; 5 is original pentium.
        ; 6 matches to the CPUs that used the i686 architecture.
        ; Some have higher numbers, which is acceptable for implementing
        ; DPMI CPU detection unless programs use it incorrectly.
        mov     [cpu],al

_done:
        pop     ebx
        ret

        section .data

cpu:    DB 3

        section .bss

has_cpuid resb 1
