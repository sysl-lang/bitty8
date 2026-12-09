; Jump-table dispatch (bitty8.md §9): commands 0, 3 and 2 in turn; each handler prints its letter and
; returns 100 + its number in D.
;
; Expected: output "adc", exit status 102 (the last handler run was number 2).

        .global _start
_start: LD   SP, #__stack_top
        LD   B, #0
        CALL dispatch
        LD   B, #3
        CALL dispatch
        LD   B, #2
        CALL dispatch
        PUSH D                  ; exit(D), the status pushed as its block
        MOV  X, SP
        TRAP
        .byte 0

; B = command 0–255; the handler's RET returns to dispatch's caller.
dispatch:
        LD   A, #0
        SHL  B                  ; D = B × 2, carry into A
        ROL  A
        LD   X, #handlers
        ADD  X, D
        LD   X, [X+0]
        JMP  X

h0:     LD   B, #'a'
        CALL putc
        LD   D, #100
        RET

h1:     LD   B, #'b'
        CALL putc
        LD   D, #101
        RET

h2:     LD   B, #'c'
        CALL putc
        LD   D, #102
        RET

h3:     LD   B, #'d'
        CALL putc
        LD   D, #103
        RET

; putc(B): writes the byte B to fd 1, its block (fd, buffer, length) built on the stack.
putc:   LD   A, #0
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
        RET

spurious:
        RETI

        .rodata
handlers:
        .word h0, h1, h2, h3

        .section .vectors, rodata
        .word spurious, spurious, _start, spurious
