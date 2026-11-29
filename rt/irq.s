; __irq: the default IRQ handler crt0's vector names, pulled when the program defines no `__irq`.
; An interrupt nothing was written to serve stops the machine: interrupts off, then HLT for ever.

        .global __irq

__irq:  DI
.stop:  HLT
        JR   .stop
