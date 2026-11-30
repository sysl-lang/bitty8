; void _abort(void): ends the program abnormally through TRAP service 1, abort, which takes no block
; and does not return (docs/abi.md § Stubs).

        .global _abort
_abort: TRAP
        .byte 1
