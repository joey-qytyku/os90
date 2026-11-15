
.Model Tiny
.stack 16
.code
start:
    push cs      ; Point the data segment to the code segment, since
    pop  ds      ; we're putting the data after the code to save space.

    mov  dx, offset message ; Load pointer to the string for the call.
    mov  ah, 9              ; 9 is the print argument for int 21h.
    int  21h                ; The DOS interrupt.

    mov  ah, 4Ch            ; 4C is the exit argument for int 21h
    int  21h

; Put our string here
message db      'Windows prg!',0Dh,0Ah,'$'

; A little explanation may be required:
;
; 0Dh is the 'Carriage return' ASCII code.
; 0Ah is the 'Line feed' ASCII code.
; '$' is the string-terminator in DOS (like 0 is in Windows and other C based
; OSes)
end start