; __shl64, __shr64, __sar64: a shifted left, logically right or arithmetically right by n, over a.
; 64-bit convention for a shift: a pushed first, then the count n as one word, so on entry n is at
; [SP+2..3] and a at [SP+4..11]; the result replaces a and the caller drops n. Clobbers A, B, X and
; F; preserves Y and SP.
; n is read as unsigned; a count of 64 or more gives 0 (a copy of the sign in every bit for __sar64).
;
; The value shifts in its slot: by a byte while 8 or more bits remain, then one bit at a time
; through LD/ROL/ST (or ROR) chains over its four words, X counting the bits.

        .global __shl64, __shr64, __sar64

__shl64:  LD   D, [SP+2]
          CMP  A, #0
          JNZ  .zero
          CMP  B, #64
          JNC  .zero
.bytes:   CMP  B, #8
          JC   .bits
          LD   A, [SP+10]    ; a byte up
          ST   [SP+11], A
          LD   A, [SP+9]
          ST   [SP+10], A
          LD   A, [SP+8]
          ST   [SP+9], A
          LD   A, [SP+7]
          ST   [SP+8], A
          LD   A, [SP+6]
          ST   [SP+7], A
          LD   A, [SP+5]
          ST   [SP+6], A
          LD   A, [SP+4]
          ST   [SP+5], A
          LD   A, #0
          ST   [SP+4], A
          ADD  B, #-8
          JR   .bytes
.bits:    LD   A, #0
          MOV  X, D
          JZ   .done
.bit:     LD   D, [SP+4]
          SHL  B
          ROL  A
          ST   [SP+4], D
          LD   D, [SP+6]
          ROL  B
          ROL  A
          ST   [SP+6], D
          LD   D, [SP+8]
          ROL  B
          ROL  A
          ST   [SP+8], D
          LD   D, [SP+10]
          ROL  B
          ROL  A
          ST   [SP+10], D
          DEC  X
          JNZ  .bit
.done:    RET
.zero:    LD   D, #0
          ST   [SP+4], D
          ST   [SP+6], D
          ST   [SP+8], D
          ST   [SP+10], D
          RET

__shr64:  LD   D, [SP+2]
          CMP  A, #0
          JNZ  .zero
          CMP  B, #64
          JNC  .zero
.bytes:   CMP  B, #8
          JC   .bits
          LD   A, [SP+5]     ; a byte down
          ST   [SP+4], A
          LD   A, [SP+6]
          ST   [SP+5], A
          LD   A, [SP+7]
          ST   [SP+6], A
          LD   A, [SP+8]
          ST   [SP+7], A
          LD   A, [SP+9]
          ST   [SP+8], A
          LD   A, [SP+10]
          ST   [SP+9], A
          LD   A, [SP+11]
          ST   [SP+10], A
          LD   A, #0
          ST   [SP+11], A
          ADD  B, #-8
          JR   .bytes
.bits:    LD   A, #0
          MOV  X, D
          JZ   .done
.bit:     LD   D, [SP+10]
          SHR  A
          ROR  B
          ST   [SP+10], D
          LD   D, [SP+8]
          ROR  A
          ROR  B
          ST   [SP+8], D
          LD   D, [SP+6]
          ROR  A
          ROR  B
          ST   [SP+6], D
          LD   D, [SP+4]
          ROR  A
          ROR  B
          ST   [SP+4], D
          DEC  X
          JNZ  .bit
.done:    RET
.zero:    LD   D, #0
          ST   [SP+4], D
          ST   [SP+6], D
          ST   [SP+8], D
          ST   [SP+10], D
          RET

__sar64:  LD   D, [SP+2]
          CMP  A, #0
          JNZ  .fill
          CMP  B, #64
          JNC  .fill
.bytes:   CMP  B, #8
          JC   .bits
          LD   A, [SP+5]     ; a byte down, the sign copied into the top
          ST   [SP+4], A
          LD   A, [SP+6]
          ST   [SP+5], A
          LD   A, [SP+7]
          ST   [SP+6], A
          LD   A, [SP+8]
          ST   [SP+7], A
          LD   A, [SP+9]
          ST   [SP+8], A
          LD   A, [SP+10]
          ST   [SP+9], A
          LD   A, [SP+11]    ; N = the sign
          ST   [SP+10], A
          JN   .neg
          LD   A, #0
          JR   .top
.neg:     LD   A, #0xFF
.top:     ST   [SP+11], A
          ADD  B, #-8
          JR   .bytes
.bits:    LD   A, #0
          MOV  X, D
          JZ   .done
.bit:     LD   D, [SP+10]
          SAR  A
          ROR  B
          ST   [SP+10], D
          LD   D, [SP+8]
          ROR  A
          ROR  B
          ST   [SP+8], D
          LD   D, [SP+6]
          ROR  A
          ROR  B
          ST   [SP+6], D
          LD   D, [SP+4]
          ROR  A
          ROR  B
          ST   [SP+4], D
          DEC  X
          JNZ  .bit
.done:    RET
.fill:    LD   A, [SP+11]    ; N = the sign
          JN   .ones
          LD   D, #0
          JR   .store
.ones:    LD   D, #-1
.store:   ST   [SP+4], D
          ST   [SP+6], D
          ST   [SP+8], D
          ST   [SP+10], D
          RET
