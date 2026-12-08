; void *_sbrk(int incr) with no system (b8cc --make-sysroot --host none): moves the break -- the end
; of the heap -- by incr bytes within a fixed region and answers where it was, or (void *)-1 with
; __b8_errno = ENOMEM, moving nothing (docs/abi.md § The none host). The break starts at the
; linker's __heap_start, the end of .bss; growing, it may pass neither `top`, the sysroot's
; heap_top, nor 0xFFFF; shrinking, it may not fall below __heap_start. The stack is the program's
; to keep above `top`. __b8_result stores the error number as wide as the library's errno is.

        .global _sbrk

top     .equ 0xF000

_sbrk:  LD   X, [brk]
        PUSH X                  ; [SP+0..1] = the old break; incr is at [SP+4..5]
        LD   D, [SP+4]
        CMP  A, #0
        JN   .down
        ADD  B, [SP+0]          ; D = old + incr
        ADC  A, [SP+1]
        JC   .refuse            ; past 0xFFFF
        PUSH D                  ; [SP+0..1] = the new break
        LD   D, [limit]
        CMP  B, [SP+0]
        SBC  A, [SP+1]          ; flags of top - new
        POP  D
        JC   .refuse            ; top < new, so new > top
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
        LD   D, #-12            ; -ENOMEM
        JMP  __b8_result

        .data
brk:    .word __heap_start

        .rodata
heap_base:
        .word __heap_start
limit:  .word top
