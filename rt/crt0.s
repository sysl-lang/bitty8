; crt0: the start-up code of a C program (runtime.md § Start-up). A member of libb8rt.b8a that
; nothing refers to, so a link names it first as an object.
;
; RESET lands on `_start`, which sets SP from the map's `__stack_top`, zeroes `.bss`, copies `.data`
; from where it is stored to where it runs when the two differ, and calls `main`, then `exit` with
; main's D (C99 §5.1.2.2.3): the C library's, which flushes the streams, or this archive's default.
; The NMI, TRAP and IRQ vectors name `__nmi`, `__trap` and `__irq`; the library's default for each
; is pulled only when the program does not define it.

        .global _start

_start: LD   SP, #__stack_top

; .bss: one zero byte at a time from __bss_start up to __bss_end.
        LD   X, #__bss_start
.zero:  MOV  D, X
        CMP  B, #lo(__bss_end)
        JNZ  .zbyte
        CMP  A, #hi(__bss_end)
        JZ   .init
.zbyte: LD   A, #0
        ST   [X], A
        INC  X
        JR   .zero

; .data: __data_size bytes from __data_load to __data_start, unless they are the same place.
.init:  LD   X, #__data_load
        MOV  D, X
        CMP  B, #lo(__data_start)
        JNZ  .copy
        CMP  A, #hi(__data_start)
        JZ   .main
.copy:  LD   Y, #__data_start
        LD   D, #__data_size
        PUSH D                  ; [SP+0..1] = bytes left
.cbyte: LD   D, [SP+0]
        JZ   .cdone
        ADD  B, #-1             ; bytes left - 1
        ADC  A, #-1
        ST   [SP+0], D
        LD   A, [X]
        ST   [Y+0], A
        INC  X
        INC  Y
        JR   .cbyte
.cdone: ADD  SP, #2

.main:  CALL main
        PUSH D                  ; exit(D), which does not return
        CALL exit

        .section .vectors, rodata
        .word __nmi, __trap, _start, __irq
