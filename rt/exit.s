; exit: the default `exit` crt0 calls with main's result, pulled when no C library before this archive
; supplies one (runtime.md § Start-up). It has nothing to flush, so it ends the program at once: its
; argument word is service 0's block (abi.md § System calls).

        .global exit

exit:   MOV  X, SP
        ADD  X, #2
        TRAP
        .byte 0
