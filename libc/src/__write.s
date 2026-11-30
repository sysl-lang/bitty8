; void __write(const char *buf, size_t n): writes n bytes at buf to fd 1 through TRAP service 3,
; write (docs/abi.md § System calls). The printf family's one way out.

        .global __write
__write:  LD   D, [SP+4]
          PUSH D             ; n; buf is now at [SP+4]
          LD   D, [SP+4]
          PUSH D             ; buf
          LD   D, #1
          PUSH D             ; fd = 1
          MOV  X, SP
          TRAP
          .byte 3            ; D = the count
          ADD  SP, #6
          RET
