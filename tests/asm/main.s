; The main object of a two-object program: `puts` and `strlen` are imports, defined in lib.s, linked
; either as a second object or as a member of an archive.
;
; Expected: output "linked\n", exit status 6 (strlen of "linked").

        .global _start
_start: LD   SP, #__stack_top
        LD   X, #msg
        CALL puts
        LD   X, #msg
        CALL strlen
        TRAP                    ; exit(strlen(msg))
        .byte 0

spurious:
        RETI

        .rodata
msg:    .asciz "linked"

        .section .vectors, rodata
        .word spurious, _start, spurious
