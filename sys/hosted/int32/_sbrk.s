; void *_sbrk(short incr) for a C library built for a 32-bit int (b8cc -mint32): sys/hosted/_sbrk.s,
; with ENOMEM stored in the four bytes of that library's __b8_errno (docs/abi.md § The 32-bit int).
; It moves the break -- the end of the heap -- by incr bytes and answers where it was, or (void *)-1,
; moving nothing. No TRAP: the heap is memory. The break starts at the linker's __heap_start, the end
; of .bss.
;
; Growing, the new break may neither pass 0xFFFF nor come within `margin` bytes of SP at the call
; (the stack's room below the frame that asked); shrinking, it may not fall below __heap_start. The
; heap is taken to lie below the stack, as the default map places them.

        .global _sbrk

margin  .equ 256
enomem  .equ 12

_sbrk:  LD   X, [brk]
        PUSH X                  ; [SP+0..1] = the old break; incr is at [SP+4..5]
        LD   D, [SP+4]
        CMP  A, #0
        JN   .down
        ADD  B, [SP+0]          ; D = old + incr
        ADC  A, [SP+1]
        JC   .refuse            ; past 0xFFFF
        MOV  X, SP
        ADD  X, #2 - margin     ; the lowest the stack may reach: SP at the call, less the margin
        PUSH X                  ; [SP+0..1] = that limit
        PUSH D                  ; [SP+0..1] = the new break, the limit at [SP+2..3]
        LD   D, [SP+2]
        CMP  B, [SP+0]
        SBC  A, [SP+1]          ; flags of limit - new
        POP  D
        POP  X
        JC   .refuse            ; limit < new, so new > limit
        JR   .take
.down:  ADD  B, [SP+0]          ; D = old + incr, incr negative
        ADC  A, [SP+1]
        JNC  .refuse            ; below 0
        PUSH D
        CMP  B, [heap_base]
        SBC  A, [heap_base+1]   ; flags of new - __heap_start
        POP  D
        JC   .refuse            ; new < __heap_start
.take:  ST   [brk], D
        POP  D                  ; the old break
        RET
.refuse:
        POP  D
        LD   D, #enomem
        ST   [__b8_errno], D
        LD   D, #0
        ST   [__b8_errno+2], D
        LD   D, #-1
        RET

        .data
brk:    .word __heap_start

        .rodata
heap_base:
        .word __heap_start
