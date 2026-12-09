; Linked-list walk (bitty8.md §9): a four-node list laid out out of order in .data, each node a value
; word and a `next` word at offset 2, the last `next` null. Counts the nodes and sums their values,
; each with the walk's `LD X, [X+2]` / `JNZ` loop.
;
; Expected: exit status 0x0464, 4 nodes in the high byte and 10+20+30+40 = 100 in the low.

        .global _start
_start: LD   SP, #__stack_top
        LD   X, #first
        CALL length
        ST   [count], B
        LD   X, #first
        CALL total
        LD   A, [count]         ; D = count : total
        PUSH D                  ; exit(D), the status pushed as its block
        MOV  X, SP
        TRAP
        .byte 0

; B ← the number of nodes from X (not null)
length: LD   B, #0
.walk:  INC  B
        LD   X, [X+2]           ; sets Z when the pointer is null
        JNZ  .walk
        RET

; B ← the low byte of the sum of the values from X (not null)
total:  LD   B, #0
.walk:  ADD  B, [X+0]
        LD   X, [X+2]
        JNZ  .walk
        RET

spurious:
        RETI

        .data
n2:     .word 30, n3
first:  .word 10, n1
n3:     .word 40, 0
n1:     .word 20, n2

        .bss
count:  .space 1

        .section .vectors, rodata
        .word spurious, spurious, _start, spurious
