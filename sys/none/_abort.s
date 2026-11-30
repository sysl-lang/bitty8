; void _abort(void) with no system to report to (b8cc --make-sysroot --host none): interrupts off,
; then HLT for ever, at its own address, so a debugger tells it from _exit by PC (docs/abi.md § The
; none host).

        .global _abort
_abort: DI
.stop:  HLT
        JR   .stop
