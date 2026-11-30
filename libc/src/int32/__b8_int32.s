; __b8_abi_int32: the symbol every unit b8cc compiles with -mint32 imports, defined only in a C library
; built for a 32-bit int (b8cc --make-sysroot -mint32), so linking such a unit with a library built for
; a 16-bit int is refused, naming it as undefined (docs/abi.md § The 32-bit int).

        .global __b8_abi_int32

__b8_abi_int32 .equ 1
