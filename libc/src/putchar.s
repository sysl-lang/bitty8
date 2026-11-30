; int putchar(int c): writes the low byte of c to fd 1 through TRAP service 3, write (docs/abi.md
; § System calls), and returns it as an unsigned char, (unsigned char)c (C99 §7.19.7.3,
; docs/libc.md § I/O). The byte written is c's own low byte, where the caller pushed it.

        .global putchar
putchar:  LD   D, #1
          PUSH D             ; n = 1; c is now at [SP+4]
          MOV  X, SP
          ADD  X, #4
          PUSH X             ; buf = &c, its low byte
          PUSH D             ; fd = 1
          MOV  X, SP
          TRAP
          .byte 3            ; D = 1
          ADD  SP, #6
          LD   D, [SP+2]
          CLR  A             ; D = (unsigned char)c
          RET
