; The library half of the two-object program: `puts` writes a NUL-terminated string and a newline,
; and `strlen` measures one. `strlen` is in a section of its own, `.text.more`, which the default map
; places with `.text` by its kind.

        .global puts, strlen

; puts(X = string): writes it to fd 1, then a newline. The first write's block is built on the
; stack: fd, buffer, length.
puts:   CALL strlen             ; D = length; X is kept
        PUSH D
        PUSH X
        LD   D, #1
        PUSH D
        MOV  X, SP
        TRAP
        .byte 3
        ADD  SP, #6
        LD   X, #nlblock
        TRAP
        .byte 3
        RET

        .rodata
newline:
        .byte '\n'
nlblock:
        .word 1, newline, 1

        .section .text.more, text

; D ← strlen(X = string); X is kept.
strlen: PUSH X                  ; [SP+0..1] = the start
.scan:  LD   B, [X]
        JZ   .end
        INC  X
        JR   .scan
.end:   MOV  D, X               ; the NUL's address
        SUB  B, [SP+0]          ; minus the start, low byte
        SBC  A, [SP+1]
        POP  X
        RET
