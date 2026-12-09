; Block copy (bitty8.md §9): copies a 7-byte string into .bss, writes the copy out, and exits with
; the 8-bit sum of the copied bytes.
;
; Expected: output "Bitty8!", exit status 0x65 ('B'+'i'+'t'+'t'+'y'+'8'+'!' = 613 = 0x265).

        .global _start
_start: LD   SP, #__stack_top
        LD   X, #src
        LD   Y, #dst
        LD   B, #7
        CALL copy

        LD   X, #wblock         ; write(1, dst, 7)
        TRAP
        .byte 3

        LD   A, #0              ; A = sum, B = count
        LD   B, #7
        LD   X, #dst
.sum:   ADD  A, [X]
        INC  X
        DEC  B
        JNZ  .sum

        LD   B, A               ; exit(sum), the status pushed as its block
        LD   A, #0
        PUSH D
        MOV  X, SP
        TRAP
        .byte 0

; X = source, Y = destination, B = count (1–255)
copy:   LD   A, [X]
        ST   [Y+0], A
        INC  X
        INC  Y
        DEC  B
        JNZ  copy
        RET

; Neither handler is reached: the emulator serves TRAP itself and nothing raises IRQ.
spurious:
        RETI

        .rodata
src:    .ascii "Bitty8!"
wblock: .word 1, dst, 7         ; fd, buffer, length

        .bss
dst:    .space 7

        .section .vectors, rodata
        .word spurious, spurious, _start, spurious
