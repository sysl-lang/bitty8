; __b8_math_small: the symbol every unit b8cc compiles with -mmath=small (and a binary64 double) imports,
; defined only in a C library built for the small math tier (b8cc --make-sysroot -mmath=small), so
; linking such a unit with a library of the exact tier is refused, naming it as undefined
; (docs/libc.md § The small math tier).

        .global __b8_math_small

__b8_math_small .equ 1
