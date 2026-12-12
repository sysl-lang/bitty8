; __yalibc_scan_wide_hook: the address of __yalibc_scan_wide, which stores what a %lc, %ls or %l[ of the
; scanf family, or a c, s or [ of the wscanf family, converts between the narrow and the wide, for
; __yalibc_scan to call through. The import is weak, so it pulls nothing: the word is its address in a
; program that links a wscanf function (each refers to it) or one of whose units imports it (b8cc
; imports it for a unit that may reach a scanf family %lc, %ls or %l[), and 0 in any other, where such
; a conversion is a matching failure (docs/libc.md § Formatted input).

        .rodata
        .global __yalibc_scan_wide_hook
        .weak __yalibc_scan_wide

__yalibc_scan_wide_hook:
        .word __yalibc_scan_wide
