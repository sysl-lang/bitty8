; The conversions between float, double and the 32- and 64-bit integers. Each preserves Y and SP and
; clobbers A, B, X, F and its operand's slot. Where the result is a double or a 64-bit integer it
; replaces an eight-byte slot on the stack, [SP+2..9] on entry, whose low four bytes hold the operand
; when that is a float or a 32-bit integer; where it is a float or a 32-bit integer it is answered in
; X:D, and the caller drops the operand (four bytes, or eight for a double or a 64-bit integer).
;
;   __extendsfdf2                        float -> double, in place (exact)
;   __truncdfsf2                         double -> float, X:D (rounded)
;   __floatsisf, __floatunsisf           long, unsigned long -> float, X:D
;   __floatdisf, __floatundisf           long long, unsigned long long -> float, X:D
;   __floatsidf, __floatunsidf           long, unsigned long -> double, in place (exact)
;   __floatdidf, __floatundidf           long long, unsigned long long -> double, in place
;   __fixsfsi, __fixunssfsi              float -> long, unsigned long, X:D
;   __fixdfsi, __fixunsdfsi              double -> long, unsigned long, X:D
;   __fixsfdi, __fixunssfdi              float -> long long, unsigned long long, in place
;   __fixdfdi, __fixunsdfdi              double -> long long, unsigned long long, in place
;
; A conversion to a floating type rounds to nearest, ties to even, and a NaN becomes the canonical
; one. A conversion to an integer truncates toward zero; one out of the type's range saturates
; (fpcore.s's __fp_fix), and a NaN gives 0.

        .global __extendsfdf2, __truncdfsf2
        .global __floatsisf, __floatunsisf, __floatdisf, __floatundisf
        .global __floatsidf, __floatunsidf, __floatdidf, __floatundidf
        .global __fixsfsi, __fixunssfsi, __fixdfsi, __fixunsdfsi
        .global __fixsfdi, __fixunssfdi, __fixdfdi, __fixunsdfdi

M       .equ 4
FLAG    .equ 14          ; 1 for a signed integer, 0 for an unsigned one
FRAME   .equ 16
ARGS    .equ 20          ; the operand, from Y: the frame, the saved Y, the return

__extendsfdf2:
          PUSH Y
          ADD  SP, #-FRAME
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS
          CALL __fp_unpack_s
          CALL __fp_pack_d
          JMP  out8

__truncdfsf2:
          PUSH Y
          ADD  SP, #-FRAME
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS
          CALL __fp_unpack_d
          CALL __fp_pack_s
          JMP  out4

__floatsisf:
          LD   A, #1
          JMP  si_sf
__floatunsisf:
          CLR  A
si_sf:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          CALL load4
          CALL __fp_pack_s
          JMP  out4

__floatdisf:
          LD   A, #1
          JMP  di_sf
__floatundisf:
          CLR  A
di_sf:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          CALL load8
          CALL __fp_pack_s
          JMP  out4

__floatsidf:
          LD   A, #1
          JMP  si_df
__floatunsidf:
          CLR  A
si_df:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          CALL load4
          CALL __fp_pack_d
          JMP  out8

__floatdidf:
          LD   A, #1
          JMP  di_df
__floatundidf:
          CLR  A
di_df:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          CALL load8
          CALL __fp_pack_d
          JMP  out8

__fixsfsi:
          LD   A, #1
          JMP  sf_si
__fixunssfsi:
          CLR  A
sf_si:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS
          CALL __fp_unpack_s
          LD   A, #31
          CALL fix
          JMP  out4

__fixdfsi:
          LD   A, #1
          JMP  df_si
__fixunsdfsi:
          CLR  A
df_si:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS
          CALL __fp_unpack_d
          LD   A, #31
          CALL fix
          JMP  out4

__fixsfdi:
          LD   A, #1
          JMP  sf_di
__fixunssfdi:
          CLR  A
sf_di:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS
          CALL __fp_unpack_s
          LD   A, #63
          CALL fix
          JMP  out8

__fixdfdi:
          LD   A, #1
          JMP  df_di
__fixunsdfdi:
          CLR  A
df_di:    PUSH Y
          ADD  SP, #-FRAME
          ST   [SP+FLAG], A
          MOV  X, SP
          MOV  D, X
          MOV  Y, D
          ADD  X, #ARGS
          CALL __fp_unpack_d
          LD   A, #63
          CALL fix
          JMP  out8

; The answers: M's low four bytes in X:D, or M over the eight-byte slot; then the frame is given back.
out4:     LD   D, [Y+M+0]
          LD   X, [Y+M+2]
          ADD  SP, #FRAME
          POP  Y
          RET
out8:     LD   D, [Y+M+0]
          ST   [Y+ARGS+0], D
          LD   D, [Y+M+2]
          ST   [Y+ARGS+2], D
          LD   D, [Y+M+4]
          ST   [Y+ARGS+4], D
          LD   D, [Y+M+6]
          ST   [Y+ARGS+6], D
          ADD  SP, #FRAME
          POP  Y
          RET

; A 32-bit integer operand loaded into M, extended to 64 bits by its sign when FLAG says it is
; signed, and made the slot's value.
load4:    LD   D, [Y+ARGS+0]
          ST   [Y+M+0], D
          LD   D, [Y+ARGS+2]
          ST   [Y+M+2], D
          LD   A, [Y+FLAG]
          CMP  A, #0
          JZ   .zero
          LD   A, [Y+M+3]
          JNN  .zero
          LD   A, #0xFF
          JMP  .fill
.zero:    CLR  A
.fill:    ST   [Y+M+4], A
          ST   [Y+M+5], A
          ST   [Y+M+6], A
          ST   [Y+M+7], A
          LD   A, [Y+FLAG]
          JMP  __fp_from_int

; A 64-bit integer operand loaded into M and made the slot's value.
load8:    LD   D, [Y+ARGS+0]
          ST   [Y+M+0], D
          LD   D, [Y+ARGS+2]
          ST   [Y+M+2], D
          LD   D, [Y+ARGS+4]
          ST   [Y+M+4], D
          LD   D, [Y+ARGS+6]
          ST   [Y+M+6], D
          LD   A, [Y+FLAG]
          JMP  __fp_from_int

; __fp_fix to A + 1 bits, signed by FLAG.
fix:      LD   B, [Y+FLAG]
          JMP  __fp_fix
