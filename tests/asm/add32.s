; 32-bit add (bitty8.md §9): c = a + b with a carry out of every byte, the carry crossing the
; LD and ST between the two words. Writes c's four bytes and exits with its high word.
;
; 0x01FFFF80 + 0x02000090 = 0x04000010.
; Expected: output bytes 10 00 00 04, exit status 0x0400.

        .global _start
_start: LD   SP, #__stack_top

        LD   D, [a]
        ADD  B, [b]             ; low byte
        ADC  A, [b+1]
        ST   [c], D
        LD   D, [a+2]
        ADC  B, [b+2]
        ADC  A, [b+3]
        ST   [c+2], D

        LD   X, #wblock         ; write(1, c, 4)
        TRAP
        .byte 3

        LD   X, #c+2            ; exit(high word of c): the word itself is the block
        TRAP
        .byte 0

spurious:
        RETI

        .data
a:      .word 0xFF80, 0x01FF
b:      .word 0x0090, 0x0200

        .rodata
wblock: .word 1, c, 4           ; fd, buffer, length

        .bss
c:      .space 4

        .section .vectors, rodata
        .word spurious, spurious, _start, spurious
