; Hello: one line in one `write` (TRAP 3, its block in .rodata) and one a byte at a time, each byte a
; `write` whose block is built on the stack, from a NUL-terminated string.
;
; Expected: output "hello, world\nand hello a byte at a time\n", exit status 0.

        .global _start
_start: LD   SP, #__stack_top

        LD   X, #wblock
        TRAP
        .byte 3

        LD   X, #line
.put:   LD   B, [X]             ; sets Z at the NUL
        JZ   .done
        CALL putc
        INC  X
        JR   .put

.done:  LD   X, #zero           ; exit(0)
        TRAP
        .byte 0

; putc(B): writes the byte B to fd 1; keeps X.
putc:   PUSH X
        LD   A, #0
        PUSH D                  ; the byte, at [SP+0]
        MOV  X, SP
        LD   D, #1
        PUSH D                  ; n
        PUSH X                  ; buffer
        PUSH D                  ; fd
        MOV  X, SP
        TRAP
        .byte 3
        ADD  SP, #8
        POP  X
        RET

spurious:
        RETI

        .rodata
msg:    .ascii "hello, world\n"
msg_end:
line:   .asciz "and hello a byte at a time\n"
wblock: .word 1, msg, msg_end - msg
zero:   .word 0

        .section .vectors, rodata
        .word spurious, spurious, _start, spurious
