; C-style function (bitty8.md §9): `int add(int a, int b)`, arguments on the stack, result in D.
; Calls add(3, 4) and prints the digit of its result, then add(0x01F0, 0x0020), whose low bytes
; carry into the high byte, then add of the two results.
;
; Expected: output "7", exit status 0x0217 (7 + 0x0210).

        .global _start
_start: LD   SP, #__stack_top

        LD   D, #4
        PUSH D                  ; b
        LD   D, #3
        PUSH D                  ; a
        CALL add
        ADD  SP, #4             ; drop arguments; D = 7

        PUSH D                  ; b of the last call
        ADD  B, #'0'            ; write the digit '0' + 7 to fd 1, the block built on the stack
        LD   A, #0
        PUSH D                  ; the digit, at [SP+0]
        MOV  X, SP
        LD   D, #1
        PUSH D                  ; n
        PUSH X                  ; buffer
        PUSH D                  ; fd
        MOV  X, SP
        TRAP
        .byte 3
        ADD  SP, #8

        LD   D, #0x0020
        PUSH D
        LD   D, #0x01F0
        PUSH D
        CALL add
        ADD  SP, #4             ; D = 0x0210

        PUSH D                  ; a of the last call
        CALL add
        ADD  SP, #4             ; D = 0x0217

        PUSH D                  ; exit(D), the status pushed as its block
        MOV  X, SP
        TRAP
        .byte 0

; callee: [SP+0..1] = return address
add:    LD   D, [SP+2]          ; a
        ADD  B, [SP+4]          ; + b, low byte
        ADC  A, [SP+5]          ; high byte
        RET

spurious:
        RETI

        .section .vectors, rodata
        .word spurious, spurious, _start, spurious
