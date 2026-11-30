; void _exit(int status) with no system to return to (b8cc --make-sysroot --host none): interrupts
; off, then HLT for ever, as the runtime's default __trap stops. The status stays where the caller
; pushed it, at [SP+2], for a debugger to read (docs/abi.md § The none host).

        .global _exit
_exit:  DI
.stop:  HLT
        JR   .stop
