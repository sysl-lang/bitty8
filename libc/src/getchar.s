; int getchar(void): the next input byte, or -1 at the end of input (or on a failed read), through
; TRAP service 2, read, of one byte from fd 0 (docs/abi.md § System calls, docs/libc.md § I/O).

        .global getchar
getchar:  LD   D, #0
          PUSH D             ; the byte lands in [SP+0]; [SP+1] stays 0
          LD   D, #1
          PUSH D             ; n = 1
          MOV  X, SP
          ADD  X, #2
          PUSH X             ; buf
          LD   D, #0
          PUSH D             ; fd = 0
          MOV  X, SP
          TRAP
          .byte 2            ; D = 1 for a byte, 0 at the end, negative on a failure
          ADD  SP, #6
          CMP  B, #1
          JNZ  .none
          CMP  A, #0
          JNZ  .none
          POP  D             ; the byte, zero-extended
          RET
.none:    POP  D
          LD   D, #-1
          RET
