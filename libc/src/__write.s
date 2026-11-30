; void __write(const char *buf, size_t n): writes n bytes at buf to the console through TRAP
; service 3, X = buffer and D = length (docs/abi.md § System calls). The printf family's one way out.

        .global __write
__write:  LD   X, [SP+2]     ; buf
          LD   D, [SP+4]     ; n
          TRAP
          .byte 3            ; writes; registers preserved
          RET
