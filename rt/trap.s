; __trap: the default TRAP handler crt0's vector names, pulled when the program defines no `__trap`.
; Hosted, the emulator serves TRAP itself and never comes here. On hardware with no system-call
; handler, a TRAP stops the machine: interrupts off, then HLT for ever.

        .global __trap

__trap: DI
.stop:  HLT
        JR   .stop
