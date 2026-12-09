; Table lookup (bitty8.md §9): A ← table[B] over a table of squares, looked up twice.
;
; Expected: exit status 0xA951, table[13] = 169 in the high byte and table[9] = 81 in the low.

        .global _start
_start: LD   SP, #__stack_top
        LD   B, #13
        CALL lookup
        ST   [saved], A
        LD   B, #9
        CALL lookup
        LD   B, A
        LD   A, [saved]         ; D = table[13] : table[9]
        PUSH D                  ; exit(D), the status pushed as its block
        MOV  X, SP
        TRAP
        .byte 0

; A ← table[B]
lookup: LD   X, #table
        LD   A, #0              ; D = zero-extended B
        ADD  X, D
        LD   A, [X]
        RET

spurious:
        RETI

        .rodata
table:  .byte 0, 1, 4, 9, 16, 25, 36, 49, 64, 81, 100, 121, 144, 169, 196, 225

        .bss
saved:  .space 1

        .section .vectors, rodata
        .word spurious, spurious, _start, spurious
