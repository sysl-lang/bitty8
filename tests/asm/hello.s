; Hello: one line through `write` (TRAP 3, X = buffer, D = length) and one through `putchar`
; (TRAP 1, B = character), a NUL-terminated string a byte at a time.
;
; Expected: output "hello, world\nand hello by putchar\n", exit status 0.

        .global _start
_start: LD   SP, #__stack_top

        LD   X, #msg
        LD   D, #msg_end - msg
        TRAP
        .byte 3

        LD   X, #line
.put:   LD   B, [X]             ; sets Z at the NUL
        JZ   .done
        TRAP
        .byte 1
        INC  X
        JR   .put

.done:  LD   D, #0
        TRAP
        .byte 0

spurious:
        RETI

        .rodata
msg:    .ascii "hello, world\n"
msg_end:
line:   .asciz "and hello by putchar\n"

        .section .vectors, rodata
        .word spurious, _start, spurious
