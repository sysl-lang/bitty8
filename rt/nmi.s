; __nmi: the default NMI handler crt0's vector names, pulled when the program defines no `__nmi`.
; An interrupt nothing was written to serve stops the machine: interrupts off, then HLT for ever.

        .global __nmi

__nmi:  DI
.stop:  HLT
        JR   .stop
