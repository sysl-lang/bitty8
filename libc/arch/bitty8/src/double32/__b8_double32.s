; __b8_abi_double32: the symbol every unit b8cc compiles with -mdouble=32 imports, defined only in a C
; library built for a binary32 double (b8cc --make-sysroot -mdouble=32), so linking such a unit with a
; library built for a binary64 one is refused, naming it as undefined (docs/abi.md § The 32-bit double).

        .global __b8_abi_double32

__b8_abi_double32 .equ 1
