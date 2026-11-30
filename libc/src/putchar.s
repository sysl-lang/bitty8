; int putchar(int c): prints the low byte of c through TRAP service 1 (docs/abi.md § System calls)
; and returns it as an unsigned char, (unsigned char)c (C99 §7.19.7.3, docs/libc.md § I/O).

        .global putchar
putchar:  LD   D, [SP+2]     ; int putchar(int c)
          TRAP
          .byte 1            ; prints B; registers preserved
          CLR  A             ; D = (unsigned char)c
          RET
