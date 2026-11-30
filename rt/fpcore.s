; The soft-float core every float and double helper is built on: an operand unpacked into a slot of
; the helper's frame, worked on there, and rounded once into the format of the result.
;
; A slot is 16 bytes, addressed through Y (each routine here takes Y pointing at the slot):
;   S  +0      the sign, 0x00 or 0x80
;   C  +1      the class: 0 zero, 1 finite and nonzero, 2 infinite, 3 NaN
;   E  +2..3   the exponent, a signed word
;   M  +4..11  the significand, 64 bits little-endian
;   T  +12     scratch
; A finite value is M * 2^(E-63), normalized so that M's bit 63 is set: 1.f * 2^E. A float's 24
; significant bits and a double's 53 lie at the top of M, so the bits under them are room for the
; guard, round and sticky bits of an operation; a value made inexact keeps a 1 in M's bit 0 (it is
; "jammed"), which is all the rounding needs to know about what was lost.
;
; Every routine clobbers A, B, X and F and preserves Y; none changes the I flag.

        .global __fp_unpack_s, __fp_unpack_d, __fp_norm, __fp_shl1, __fp_shr1, __fp_shr, __fp_shrj
        .global __fp_pack_s, __fp_pack_d, __fp_from_int, __fp_fix, __fp_mzero

S       .equ 0
C       .equ 1
E       .equ 2
M       .equ 4
T       .equ 12

; -- unpacking ----------------------------------------------------------------------------------

; The float at X unpacked into the slot. M is the 32-bit pattern shifted left 40: bytes 0..2 of the
; pattern become M's bytes 5..7, so M's bit 63 holds the exponent's low bit until it is replaced by
; the implicit bit (normal) or cleared (zero, subnormal, infinity, NaN).
__fp_unpack_s:
          LD   A, [X+3]
          AND  A, #0x80
          ST   [Y+S], A
          CLR  A
          ST   [Y+M+0], A
          ST   [Y+M+1], A
          ST   [Y+M+2], A
          ST   [Y+M+3], A
          ST   [Y+M+4], A
          LD   A, [X+0]
          ST   [Y+M+5], A
          LD   A, [X+1]
          ST   [Y+M+6], A
          LD   A, [X+2]
          ST   [Y+M+7], A
          SHL  A             ; C = the exponent's low bit
          LD   A, [X+3]
          ROL  A             ; A = the biased exponent (the sign shifted out)
          LD   B, A
          CLR  A             ; D = the biased exponent
          CMP  B, #0xFF
          JZ   .special
          CMP  B, #0
          JZ   .small
          ADD  B, #lo(-127)  ; E = e - 127
          ADC  A, #hi(-127)
          ST   [Y+E], D
          LD   A, [Y+M+7]
          OR   A, #0x80
          ST   [Y+M+7], A
          LD   A, #1
          ST   [Y+C], A
          RET
.small:   LD   D, #-126      ; a subnormal is 0.f * 2^-126
          ST   [Y+E], D
          JMP  __fp_unpack_small
.special: JMP  __fp_unpack_special

; The double at X unpacked into the slot. M is the 64-bit pattern shifted left 11 (a byte, then
; three bits), so M's bit 63 holds the exponent's low bit until it is replaced as for a float.
__fp_unpack_d:
          LD   A, [X+7]
          AND  A, #0x80
          ST   [Y+S], A
          CLR  A
          ST   [Y+M+0], A
          LD   A, [X+0]
          ST   [Y+M+1], A
          LD   A, [X+1]
          ST   [Y+M+2], A
          LD   A, [X+2]
          ST   [Y+M+3], A
          LD   A, [X+3]
          ST   [Y+M+4], A
          LD   A, [X+4]
          ST   [Y+M+5], A
          LD   A, [X+5]
          ST   [Y+M+6], A
          LD   A, [X+6]
          ST   [Y+M+7], A
          LD   B, [X+6]      ; D = the top 15 bits of the pattern under the sign
          LD   A, [X+7]
          AND  A, #0x7F
          SHR  A             ; the biased exponent: those bits >> 4
          ROR  B
          SHR  A
          ROR  B
          SHR  A
          ROR  B
          SHR  A
          ROR  B
          ST   [Y+E], D
          CALL __fp_shl1     ; M <<= 3
          CALL __fp_shl1
          CALL __fp_shl1
          LD   D, [Y+E]
          CMP  B, #0xFF
          JNZ  .finite
          CMP  A, #0x07
          JNZ  .finite
          JMP  __fp_unpack_special
.finite:  LD   D, [Y+E]
          JZ   .small
          ADD  B, #lo(-1023) ; E = e - 1023
          ADC  A, #hi(-1023)
          ST   [Y+E], D
          LD   A, [Y+M+7]
          OR   A, #0x80
          ST   [Y+M+7], A
          LD   A, #1
          ST   [Y+C], A
          RET
.small:   LD   D, #-1022     ; a subnormal is 0.f * 2^-1022
          ST   [Y+E], D
          JMP  __fp_unpack_small

; A zero or a subnormal, its E already set: M's bit 63 cleared; zero when nothing is left, else
; normalized.
__fp_unpack_small:
          LD   A, [Y+M+7]
          AND  A, #0x7F
          ST   [Y+M+7], A
          CALL __fp_mzero
          JNZ  .sub
          ST   [Y+C], A      ; A = 0: the class zero
          RET
.sub:     LD   A, #1
          ST   [Y+C], A
          JMP  __fp_norm

; An infinity or a NaN: M's bit 63 cleared; an infinity when nothing is left.
__fp_unpack_special:
          LD   A, [Y+M+7]
          AND  A, #0x7F
          ST   [Y+M+7], A
          CALL __fp_mzero
          JZ   .inf
          LD   A, #3
          JMP  .set
.inf:     LD   A, #2
.set:     ST   [Y+C], A
          RET

; Z set when M is zero; A is the OR of its bytes.
__fp_mzero:
          LD   A, [Y+M+0]
          OR   A, [Y+M+1]
          OR   A, [Y+M+2]
          OR   A, [Y+M+3]
          OR   A, [Y+M+4]
          OR   A, [Y+M+5]
          OR   A, [Y+M+6]
          OR   A, [Y+M+7]
          RET

; -- shifts -------------------------------------------------------------------------------------

; M <<= 1; C = the bit shifted out.
__fp_shl1:
          LD   A, [Y+M+0]
          SHL  A
          ST   [Y+M+0], A
          LD   A, [Y+M+1]
          ROL  A
          ST   [Y+M+1], A
          LD   A, [Y+M+2]
          ROL  A
          ST   [Y+M+2], A
          LD   A, [Y+M+3]
          ROL  A
          ST   [Y+M+3], A
          LD   A, [Y+M+4]
          ROL  A
          ST   [Y+M+4], A
          LD   A, [Y+M+5]
          ROL  A
          ST   [Y+M+5], A
          LD   A, [Y+M+6]
          ROL  A
          ST   [Y+M+6], A
          LD   A, [Y+M+7]
          ROL  A
          ST   [Y+M+7], A
          RET

; M >>= 1; C = the bit shifted out.
__fp_shr1:
          LD   A, [Y+M+7]
          SHR  A
          ST   [Y+M+7], A
          LD   A, [Y+M+6]
          ROR  A
          ST   [Y+M+6], A
          LD   A, [Y+M+5]
          ROR  A
          ST   [Y+M+5], A
          LD   A, [Y+M+4]
          ROR  A
          ST   [Y+M+4], A
          LD   A, [Y+M+3]
          ROR  A
          ST   [Y+M+3], A
          LD   A, [Y+M+2]
          ROR  A
          ST   [Y+M+2], A
          LD   A, [Y+M+1]
          ROR  A
          ST   [Y+M+1], A
          LD   A, [Y+M+0]
          ROR  A
          ST   [Y+M+0], A
          RET

; M shifted right by D (unsigned; 64 or more leaves 0); A is nonzero exactly when a 1 was shifted
; out. T holds the bits lost meanwhile.
__fp_shr:
          MOV  X, D
          CLR  B
          ST   [Y+T], B
          CMP  A, #0
          JNZ  .all
          MOV  D, X
          CMP  B, #64
          JNC  .all
.bytes:   MOV  D, X          ; a byte at a time while 8 or more remain
          CMP  B, #8
          JC   .bits
          LD   A, [Y+T]
          OR   A, [Y+M+0]
          ST   [Y+T], A
          LD   A, [Y+M+1]
          ST   [Y+M+0], A
          LD   A, [Y+M+2]
          ST   [Y+M+1], A
          LD   A, [Y+M+3]
          ST   [Y+M+2], A
          LD   A, [Y+M+4]
          ST   [Y+M+3], A
          LD   A, [Y+M+5]
          ST   [Y+M+4], A
          LD   A, [Y+M+6]
          ST   [Y+M+5], A
          LD   A, [Y+M+7]
          ST   [Y+M+6], A
          CLR  A
          ST   [Y+M+7], A
          ADD  X, #-8
          JMP  .bytes
.bits:    CMP  B, #0         ; then a bit at a time
          JZ   .done
.bit:     CALL __fp_shr1
          JNC  .kept
          LD   A, #1
          OR   A, [Y+T]
          ST   [Y+T], A
.kept:    DEC  X
          JNZ  .bit
.done:    LD   A, [Y+T]
          RET
.all:     CALL __fp_mzero
          ST   [Y+T], A
          CLR  A
          ST   [Y+M+0], A
          ST   [Y+M+1], A
          ST   [Y+M+2], A
          ST   [Y+M+3], A
          ST   [Y+M+4], A
          ST   [Y+M+5], A
          ST   [Y+M+6], A
          ST   [Y+M+7], A
          JMP  .done

; M shifted right by D with what is lost jammed into bit 0.
__fp_shrj:
          CALL __fp_shr
          CMP  A, #0
          JZ   .exact
          LD   A, [Y+M+0]
          OR   A, #1
          ST   [Y+M+0], A
.exact:   RET

; A finite M normalized: shifted left until bit 63 is set, E counting down. M must not be zero.
__fp_norm:
.bytes:   LD   A, [Y+M+7]
          JNZ  .bits
          LD   A, [Y+M+6]
          ST   [Y+M+7], A
          LD   A, [Y+M+5]
          ST   [Y+M+6], A
          LD   A, [Y+M+4]
          ST   [Y+M+5], A
          LD   A, [Y+M+3]
          ST   [Y+M+4], A
          LD   A, [Y+M+2]
          ST   [Y+M+3], A
          LD   A, [Y+M+1]
          ST   [Y+M+2], A
          LD   A, [Y+M+0]
          ST   [Y+M+1], A
          CLR  A
          ST   [Y+M+0], A
          LD   D, [Y+E]
          ADD  B, #lo(-8)
          ADC  A, #hi(-8)
          ST   [Y+E], D
          JMP  .bytes
.bits:    LD   A, [Y+M+7]
          JN   .done
          CALL __fp_shl1
          LD   D, [Y+E]
          ADD  B, #0xFF
          ADC  A, #0xFF
          ST   [Y+E], D
          JMP  .bits
.done:    RET

; -- packing ------------------------------------------------------------------------------------

; The slot rounded to the nearest float, ties to even, and packed: the 32-bit pattern in M's bytes
; 0..3. A NaN is the canonical 0x7FC00000; past the largest finite value is an infinity; under the
; smallest normal the significand is shifted to the subnormal position first, so it is rounded once.
__fp_pack_s:
          LD   A, [Y+C]
          CMP  A, #1
          JZ   .finite
          CLR  B
          ST   [Y+M+0], B
          ST   [Y+M+1], B
          ST   [Y+M+2], B
          JC   .zero
          CMP  A, #2
          JZ   .inf
          LD   A, #0xC0      ; NaN
          ST   [Y+M+2], A
          LD   A, #0x7F
          ST   [Y+M+3], A
          RET
.zero:    LD   A, [Y+S]
          ST   [Y+M+3], A
          RET
.inf:     LD   A, #0x80
          ST   [Y+M+2], A
          LD   A, [Y+S]
          OR   A, #0x7F
          ST   [Y+M+3], A
          RET
.finite:  LD   D, [Y+E]      ; D = the biased exponent, E + 127
          ADD  B, #127
          ADC  A, #0
          JN   .tiny
          CMP  A, #0
          JNZ  .inf_r
          CMP  B, #0xFF
          JZ   .inf_r
          CMP  B, #0
          JZ   .tiny
          ADD  B, #0xFF      ; the field under the implicit bit: e - 1
          ST   [Y+T], B
          JMP  .round
.inf_r:   LD   A, #2
          ST   [Y+C], A
          JMP  __fp_pack_s
.tiny:    NOT  A             ; shift right by 1 - e, the field 0
          NOT  B
          ADD  B, #2
          ADC  A, #0
          CALL __fp_shrj
          CLR  A
          ST   [Y+T], A
.round:   LD   A, [Y+M+4]    ; round bit: M bit 39; sticky: bits 38..0; even: bit 40
          AND  A, #0x80
          JZ   .move
          LD   A, [Y+M+4]
          AND  A, #0x7F
          OR   A, [Y+M+3]
          OR   A, [Y+M+2]
          OR   A, [Y+M+1]
          OR   A, [Y+M+0]
          ST   [Y+M+4], A    ; nonzero: above half way
          LD   A, [Y+M+5]
          AND  A, #1
          OR   A, [Y+M+4]
          JZ   .move         ; exactly half way to an even significand: down
          LD   A, #1         ; up
          JMP  .add
.move:    CLR  A
.add:     ADD  A, [Y+M+5]    ; the significand M >> 40, plus the rounding
          ST   [Y+M+0], A
          LD   A, [Y+M+6]
          ADC  A, #0
          ST   [Y+M+1], A
          LD   A, [Y+M+7]
          ADC  A, #0
          ST   [Y+M+2], A
          CLR  A
          ADC  A, #0
          ST   [Y+M+3], A
          LD   A, [Y+T]      ; + field << 23
          CLR  B
          SHR  A
          ROR  B
          ADD  B, [Y+M+2]
          ADC  A, [Y+M+3]
          OR   A, [Y+S]
          ST   [Y+M+2], D
          RET

; The slot rounded to the nearest double, ties to even, and packed: the 64-bit pattern in M. A NaN
; is the canonical 0x7FF8000000000000; overflow and underflow as for a float.
__fp_pack_d:
          LD   A, [Y+C]
          CMP  A, #1
          JZ   .finite
          CLR  B
          ST   [Y+M+0], B
          ST   [Y+M+1], B
          ST   [Y+M+2], B
          ST   [Y+M+3], B
          ST   [Y+M+4], B
          ST   [Y+M+5], B
          ST   [Y+M+6], B
          JC   .zero
          CMP  A, #2
          JZ   .inf
          LD   A, #0xF8      ; NaN
          ST   [Y+M+6], A
          LD   A, #0x7F
          ST   [Y+M+7], A
          RET
.zero:    LD   A, [Y+S]
          ST   [Y+M+7], A
          RET
.inf:     LD   A, #0xF0
          ST   [Y+M+6], A
          LD   A, [Y+S]
          OR   A, #0x7F
          ST   [Y+M+7], A
          RET
.finite:  LD   D, [Y+E]      ; D = the biased exponent, E + 1023
          ADD  B, #lo(1023)
          ADC  A, #hi(1023)
          JN   .tiny
          CMP  A, #0x07
          JC   .inrange
          JNZ  .inf_r
          CMP  B, #0xFF
          JZ   .inf_r
.inrange: MOV  X, D
          OR   B, A
          JZ   .tiny0
          MOV  D, X
          ADD  B, #0xFF      ; the field under the implicit bit: e - 1
          ADC  A, #0xFF
          ST   [Y+T], B
          ST   [Y+T+1], A
          JMP  .round
.inf_r:   LD   A, #2
          ST   [Y+C], A
          JMP  __fp_pack_d
.tiny0:   MOV  D, X
.tiny:    NOT  A             ; shift right by 1 - e, the field 0
          NOT  B
          ADD  B, #2
          ADC  A, #0
          CALL __fp_shrj
          CLR  A
          ST   [Y+T], A
          ST   [Y+T+1], A
.round:   LD   A, [Y+M+1]    ; round bit: M bit 10; sticky: bits 9..0; even: bit 11
          AND  A, #0x04
          JZ   .down
          LD   A, [Y+M+1]
          AND  A, #0x0B
          OR   A, [Y+M+0]
          JZ   .down
          LD   A, #1
          JMP  .shift
.down:    CLR  A
.shift:   ST   [Y+M+0], A    ; M >> 8 over bytes 1..7, the rounding increment parked in byte 0
          LD   A, [Y+M+1]
          LD   B, [Y+M+2]
          ST   [Y+M+1], B
          LD   B, [Y+M+3]
          ST   [Y+M+2], B
          LD   B, [Y+M+4]
          ST   [Y+M+3], B
          LD   B, [Y+M+5]
          ST   [Y+M+4], B
          LD   B, [Y+M+6]
          ST   [Y+M+5], B
          LD   B, [Y+M+7]
          ST   [Y+M+6], B
          CLR  B
          ST   [Y+M+7], B
          LD   B, [Y+M+0]    ; B = the increment, A = the old byte 1, whose top 5 bits stay
          ST   [Y+M+0], A
          CALL __fp_shr1     ; three more: M >> 11
          CALL __fp_shr1
          CALL __fp_shr1
          LD   A, [Y+M+0]    ; + the increment
          ADD  A, B
          ST   [Y+M+0], A
          LD   A, [Y+M+1]
          ADC  A, #0
          ST   [Y+M+1], A
          LD   A, [Y+M+2]
          ADC  A, #0
          ST   [Y+M+2], A
          LD   A, [Y+M+3]
          ADC  A, #0
          ST   [Y+M+3], A
          LD   A, [Y+M+4]
          ADC  A, #0
          ST   [Y+M+4], A
          LD   A, [Y+M+5]
          ADC  A, #0
          ST   [Y+M+5], A
          LD   A, [Y+M+6]
          ADC  A, #0
          ST   [Y+M+6], A
          LD   A, [Y+M+7]
          ADC  A, #0
          ST   [Y+M+7], A
          LD   D, [Y+T]      ; + field << 52, the field << 4 added to the top word
          SHL  B
          ROL  A
          SHL  B
          ROL  A
          SHL  B
          ROL  A
          SHL  B
          ROL  A
          ADD  B, [Y+M+6]
          ADC  A, [Y+M+7]
          OR   A, [Y+S]
          ST   [Y+M+6], D
          RET

; -- integers -----------------------------------------------------------------------------------

; M, a 64-bit integer, made the slot's value: negative when A is nonzero (signed) and M's bit 63 is
; set, in which case M is negated to its magnitude.
__fp_from_int:
          CLR  B
          ST   [Y+S], B
          CMP  A, #0
          JZ   .mag
          LD   A, [Y+M+7]
          JNN  .mag
          LD   A, #0x80
          ST   [Y+S], A
          CALL __fp_neg
.mag:     CALL __fp_mzero
          JNZ  .some
          ST   [Y+C], A
          RET
.some:    LD   A, #1
          ST   [Y+C], A
          LD   D, #63
          ST   [Y+E], D
          JMP  __fp_norm

; M negated.
__fp_neg:
          CLR  A
          SUB  A, [Y+M+0]
          ST   [Y+M+0], A
          CLR  A
          SBC  A, [Y+M+1]
          ST   [Y+M+1], A
          CLR  A
          SBC  A, [Y+M+2]
          ST   [Y+M+2], A
          CLR  A
          SBC  A, [Y+M+3]
          ST   [Y+M+3], A
          CLR  A
          SBC  A, [Y+M+4]
          ST   [Y+M+4], A
          CLR  A
          SBC  A, [Y+M+5]
          ST   [Y+M+5], A
          CLR  A
          SBC  A, [Y+M+6]
          ST   [Y+M+6], A
          CLR  A
          SBC  A, [Y+M+7]
          ST   [Y+M+7], A
          RET

; The slot truncated toward zero to an integer in M, of A + 1 bits (31 or 63), signed when B is
; nonzero. A value out of the type's range saturates: past the largest the largest, under the
; smallest the smallest (0 for an unsigned type, which every negative value but one above -1 is
; out of); a NaN is 0. A 32-bit answer is M's low four bytes.
__fp_fix:
          ST   [Y+T], A      ; T = the width - 1, T+1 = signed
          ST   [Y+T+1], B
          LD   A, [Y+C]
          CMP  A, #1
          JZ   .finite
          CMP  A, #2
          JZ   .sat
.zero:    CLR  A             ; a zero, a NaN, or under 1 in magnitude
          ST   [Y+M+0], A
          ST   [Y+M+1], A
          ST   [Y+M+2], A
          ST   [Y+M+3], A
          ST   [Y+M+4], A
          ST   [Y+M+5], A
          ST   [Y+M+6], A
          ST   [Y+M+7], A
          RET
.finite:  LD   D, [Y+E]
          JN   .zero
          CMP  A, #0
          JNZ  .sat
          LD   A, [Y+S]      ; a negative value of 1 or more in magnitude has no unsigned type
          AND  A, #0x80
          JZ   .pos
          LD   A, [Y+T+1]
          CMP  A, #0
          JZ   .sat
.pos:     CMP  B, [Y+T]
          JC   .fits         ; E < width - 1
          JNZ  .sat          ; E > width - 1
          LD   A, [Y+T+1]    ; E = width - 1: an unsigned value fits; a signed one is at least
          CMP  A, #0         ; 2^width in magnitude, so it saturates, and the most negative value
          JNZ  .sat          ; is exactly what it saturates to
.fits:    LD   A, #63        ; M >> (63 - E)
          SUB  A, B
          LD   B, A
          CLR  A
          CALL __fp_shr
          LD   A, [Y+S]
          CMP  A, #0
          JZ   .done
          CALL __fp_neg
.done:    RET
.sat:     LD   A, [Y+T+1]
          CMP  A, #0
          JNZ  .ssat
          LD   A, [Y+S]      ; unsigned: 0 under, all ones over
          CMP  A, #0
          JNZ  .zero
          LD   A, #0xFF
          ST   [Y+M+0], A
          ST   [Y+M+1], A
          ST   [Y+M+2], A
          ST   [Y+M+3], A
          LD   A, [Y+T]
          CMP  A, #31
          JZ   .hi0
          LD   A, #0xFF
          JMP  .hi
.hi0:     CLR  A
.hi:      ST   [Y+M+4], A
          ST   [Y+M+5], A
          ST   [Y+M+6], A
          ST   [Y+M+7], A
          RET
.ssat:    LD   A, [Y+S]      ; signed: the largest is 0x7F FF.., the smallest 0x80 00.. (sign-extended)
          CMP  A, #0
          JNZ  .smin
          LD   A, #0xFF
          LD   B, #0x7F
          JMP  .fill
.smin:    CLR  A
          LD   B, #0x80
.fill:    ST   [Y+M+0], A
          ST   [Y+M+1], A
          ST   [Y+M+2], A
          ST   [Y+M+4], A
          ST   [Y+M+5], A
          ST   [Y+M+6], A
          ST   [Y+M+3], A
          ST   [Y+M+7], B
          LD   A, [Y+T]
          CMP  A, #31
          JNZ  .done
          ST   [Y+M+3], B    ; 32 bits: the top byte is byte 3, and the high bytes copy its sign
          LD   A, #0xFF
          CMP  B, #0x80
          JZ   .neg32
          CLR  A
.neg32:   ST   [Y+M+4], A
          ST   [Y+M+5], A
          ST   [Y+M+6], A
          ST   [Y+M+7], A
          RET
