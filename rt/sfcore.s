; The narrow soft-float core every float helper is built on: a float unpacked into a slot of the
; helper's frame, worked on there, and rounded once back into a float. No double helper calls it, and
; it calls nothing of the double core (dfcore.s), so a program of floats links no binary64 code.
;
; A slot is 12 bytes, addressed through Y (each routine here takes Y pointing at the slot):
;   S  +0      the sign, 0x00 or 0x80
;   C  +1      the class: 0 zero, 1 finite and nonzero, 2 infinite, 3 NaN
;   E  +2..3   the exponent, a signed word
;   M  +4..7   the significand, 32 bits little-endian
;   T  +8      scratch
; A finite value is M * 2^(E-31), normalized so that M's bit 31 is set: 1.f * 2^E. A float's 24
; significant bits fill M's top three bytes, so its low byte is room for the round bit (bit 7) and
; the sticky bits under it; a value made inexact keeps a 1 in M's bit 0 (it is "jammed"), which is
; all the rounding needs to know about what was lost.
;
; Every routine clobbers A, B, X and F and preserves Y; none changes the I flag.

        .global __sf_unpack, __sf_pack, __sf_norm, __sf_shrj

S       .equ 0
C       .equ 1
E       .equ 2
M       .equ 4
T       .equ 8

; The float at X unpacked into the slot. M is the 32-bit pattern shifted left 8: bytes 0..2 of the
; pattern become M's bytes 1..3, so M's bit 31 holds the exponent's low bit until it is replaced by
; the implicit bit (normal) or cleared (zero, subnormal, infinity, NaN).
__sf_unpack:
          LD   A, [X+3]
          AND  A, #0x80
          ST   [Y+S], A
          LD   A, #0
          ST   [Y+M+0], A
          LD   A, [X+0]
          ST   [Y+M+1], A
          LD   A, [X+1]
          ST   [Y+M+2], A
          LD   A, [X+2]
          ST   [Y+M+3], A
          SHL  A             ; C = the exponent's low bit
          LD   A, [X+3]
          ROL  A             ; A = the biased exponent (the sign shifted out)
          LD   B, A
          LD   A, #0         ; D = the biased exponent
          CMP  B, #0xFF
          JZ   .special
          CMP  B, #0
          JZ   .small
          ADD  B, #lo(-127)  ; E = e - 127
          ADC  A, #hi(-127)
          ST   [Y+E], D
          LD   A, [Y+M+3]
          OR   A, #0x80
          ST   [Y+M+3], A
          LD   A, #1
          ST   [Y+C], A
          RET
.small:   LD   D, #-126      ; a subnormal is 0.f * 2^-126, normalized; nothing left is a zero
          ST   [Y+E], D
          CALL .low
          JNZ  .sub
          ST   [Y+C], A      ; A = 0: the class zero
          RET
.sub:     LD   A, #1
          ST   [Y+C], A
          JMP  __sf_norm
.special: CALL .low          ; an infinity when nothing is left, else a NaN
          JZ   .inf
          LD   A, #3
          ST   [Y+C], A
          RET
.inf:     LD   A, #2
          ST   [Y+C], A
          RET
.low:     LD   A, [Y+M+3]    ; M's bit 31 cleared; Z set when the fraction is zero
          AND  A, #0x7F
          ST   [Y+M+3], A
          OR   A, [Y+M+2]
          OR   A, [Y+M+1]
          RET

; A finite M normalized: shifted left until bit 31 is set, E counting down. M must not be zero.
__sf_norm:
.bytes:   LD   A, [Y+M+3]
          JNZ  .bits
          LD   D, [Y+M+1]    ; M <<= 8
          ST   [Y+M+2], D
          LD   A, [Y+M+0]
          ST   [Y+M+1], A
          LD   A, #0
          ST   [Y+M+0], A
          LD   D, [Y+E]
          ADD  B, #lo(-8)
          ADC  A, #hi(-8)
          ST   [Y+E], D
          JMP  .bytes
.bits:    JN   .done
          LD   X, #0         ; X counts the bits down
.bit:     LD   D, [Y+M+0]    ; M <<= 1
          SHL  B
          ROL  A
          ST   [Y+M+0], D
          LD   D, [Y+M+2]
          ROL  B
          ROL  A
          ST   [Y+M+2], D
          DEC  X
          LD   A, [Y+M+3]
          JNN  .bit
          LD   D, [Y+E]
          ADD  X, D
          MOV  D, X
          ST   [Y+E], D
.done:    RET

; M shifted right by D (unsigned) with what is lost jammed into bit 0; 32 or more leaves 1 for a
; nonzero M.
__sf_shrj:
          CMP  A, #0
          JNZ  .all
          CMP  B, #32
          JNC  .all
          MOV  X, D          ; X counts
          LD   A, #0
          ST   [Y+T], A      ; T: nonzero once a 1 is lost
.bytes:   MOV  D, X          ; a byte at a time while 8 or more remain
          CMP  B, #8
          JC   .bits
          LD   A, [Y+T]
          OR   A, [Y+M+0]
          ST   [Y+T], A
          LD   D, [Y+M+1]
          ST   [Y+M+0], D
          LD   A, [Y+M+3]
          ST   [Y+M+2], A
          LD   A, #0
          ST   [Y+M+3], A
          ADD  X, #-8
          JMP  .bytes
.bits:    CMP  B, #0         ; then a bit at a time
          JZ   .jam
.bit:     LD   D, [Y+M+2]
          SHR  A
          ROR  B
          ST   [Y+M+2], D
          LD   D, [Y+M+0]
          ROR  A
          ROR  B
          ST   [Y+M+0], D
          JNC  .kept
          LD   A, #1
          ST   [Y+T], A
.kept:    DEC  X
          JNZ  .bit
.jam:     LD   A, [Y+T]
          JZ   .exact
          LD   A, [Y+M+0]
          OR   A, #1
          ST   [Y+M+0], A
.exact:   RET
.all:     LD   A, [Y+M+0]    ; everything lost: 1 for a nonzero M, else 0
          OR   A, [Y+M+1]
          OR   A, [Y+M+2]
          OR   A, [Y+M+3]
          LD   X, #0
          ST   [Y+M+2], X
          CMP  A, #0
          JZ   .none
          INC  X
.none:    ST   [Y+M+0], X
          RET

; The slot rounded to the nearest float, ties to even, and packed: the 32-bit pattern in M. A NaN is
; the canonical 0x7FC00000; past the largest finite value is an infinity; under the smallest normal
; the significand is shifted to the subnormal position first, so it is rounded once.
__sf_pack:
          LD   A, [Y+C]
          CMP  A, #1
          JZ   .finite
          LD   B, #0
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
          JMP  __sf_pack
.tiny:    NOT  A             ; shift right by 1 - e, the field 0
          NOT  B
          ADD  B, #2
          ADC  A, #0
          CALL __sf_shrj
          LD   A, #0
          ST   [Y+T], A
.round:   LD   A, [Y+M+0]    ; round bit: M bit 7; sticky: bits 6..0; even: bit 8
          CMP  A, #0x80
          JC   .down         ; under half way
          JNZ  .up           ; over
          LD   A, [Y+M+1]    ; half way: up only to an even significand
          AND  A, #1
          JMP  .add
.up:      LD   A, #1
          JMP  .add
.down:    LD   A, #0
.add:     ADD  A, [Y+M+1]    ; the significand M >> 8, plus the rounding
          ST   [Y+M+0], A
          LD   A, [Y+M+2]
          ADC  A, #0
          ST   [Y+M+1], A
          LD   A, [Y+M+3]
          ADC  A, #0
          ST   [Y+M+2], A
          LD   A, #0
          ADC  A, #0
          ST   [Y+M+3], A
          LD   A, [Y+T]      ; + field << 23
          LD   B, #0
          SHR  A
          ROR  B
          ADD  B, [Y+M+2]
          ADC  A, [Y+M+3]
          OR   A, [Y+S]
          ST   [Y+M+2], D
          RET
