; int putchar(int c): prints the low byte of c through TRAP service 1 (docs/abi.md § System calls)
; and returns c (docs/libc.md § I/O).

        .global putchar
putchar:  LD   D, [SP+2]     ; int putchar(int c)
          TRAP
          .byte 1            ; prints B; registers preserved
          RET                ; returns c in D
