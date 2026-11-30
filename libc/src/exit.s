; void exit(int status): ends the program with status through TRAP service 0, which does not
; return (docs/abi.md § System calls, docs/libc.md § I/O). The block is exit's own argument.

        .global exit
exit:     MOV  X, SP
          ADD  X, #2         ; X = &status
          TRAP
          .byte 0            ; does not return
