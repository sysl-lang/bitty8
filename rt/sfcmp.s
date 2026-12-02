; __cmpsf2: two floats compared (a pushed first, then b: b at [SP+2..5], a at [SP+6..9]). It answers
; in D: -1 when a < b, 0 when a == b, 1 when a > b, and 2 when they are unordered (either is a NaN);
; the caller drops both operands. It clobbers A, B, X, F and the operands' sign bits, and preserves Y
; and SP.
;
; The answer turns every C comparison into one test of B (docs/abi.md): == is B = 0, != is B != 0,
; < is A negative, <= is B < 1 signed, > is B = 1, >= is B < 2 unsigned; so a NaN makes every one
; false but !=.
;
; No unpacking: +0 and -0 are equal; otherwise the signs decide when they differ, and when they are
; the same the magnitudes compare as unsigned integers, the order turned round for two negatives.

        .global __cmpsf2

__cmpsf2: LD   A, [SP+5]     ; b a NaN?
          AND  A, #0x7F
          CMP  A, #0x7F
          JNZ  .an
          LD   A, [SP+4]
          CMP  A, #0x80
          JC   .an
          AND  A, #0x7F
          OR   A, [SP+3]
          OR   A, [SP+2]
          JNZ  .unord
.an:      LD   A, [SP+9]     ; a a NaN?
          AND  A, #0x7F
          CMP  A, #0x7F
          JNZ  .bn
          LD   A, [SP+8]
          CMP  A, #0x80
          JC   .bn
          AND  A, #0x7F
          OR   A, [SP+7]
          OR   A, [SP+6]
          JNZ  .unord
.bn:      LD   A, [SP+9]     ; X = a's sign : b's sign, the signs then cleared
          AND  A, #0x80
          LD   B, [SP+5]
          AND  B, #0x80
          MOV  X, D
          LD   A, [SP+5]
          AND  A, #0x7F
          ST   [SP+5], A
          LD   A, [SP+9]
          AND  A, #0x7F
          ST   [SP+9], A
          LD   A, [SP+2]     ; +0 and -0 are equal
          OR   A, [SP+3]
          OR   A, [SP+4]
          OR   A, [SP+5]
          OR   A, [SP+6]
          OR   A, [SP+7]
          OR   A, [SP+8]
          OR   A, [SP+9]
          JZ   .eq
          MOV  D, X
          CMP  A, B
          JNZ  .signs
          LD   B, [SP+2]     ; the same sign and the same magnitude
          XOR  B, [SP+6]
          LD   A, [SP+3]
          XOR  A, [SP+7]
          OR   B, A
          LD   A, [SP+4]
          XOR  A, [SP+8]
          OR   B, A
          LD   A, [SP+5]
          XOR  A, [SP+9]
          OR   B, A
          JZ   .eq
          LD   A, [SP+6]     ; C = |a| < |b|
          CMP  A, [SP+2]
          LD   A, [SP+7]
          SBC  A, [SP+3]
          LD   A, [SP+8]
          SBC  A, [SP+4]
          LD   A, [SP+9]
          SBC  A, [SP+5]
          JMP  cmp_order

.signs:   CMP  A, #0         ; different signs: the negative one is less
          JZ   .gt
          JMP  cmp_less
.gt:      JMP  cmp_greater
.eq:      LD   D, #0
          RET
.unord:   LD   D, #2
          RET

; The same signs (X's high byte), C set when |a| < |b|: the answer, turned round for negatives.
cmp_order:
          JC   .smaller
          MOV  D, X
          CMP  A, #0
          JNZ  cmp_less
          JMP  cmp_greater
.smaller: MOV  D, X
          CMP  A, #0
          JNZ  cmp_greater
cmp_less: LD   D, #-1
          RET
cmp_greater:
          LD   D, #1
          RET
