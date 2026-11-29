; __udiv16: D = D / X, X = D % X (unsigned). Clobbers A, B, F; preserves Y and SP.
; __umod16: D = D % X (unsigned). Clobbers A, B, X, F; preserves Y and SP.
; A zero divisor gives quotient 0xFFFF and remainder = dividend.
;
; Restoring division. The remainder lives in D, the quotient in X, the dividend in Y, and the
; divisor and the step counter on the stack. Each step stashes the remainder to shift the
; dividend's top bit out through D.

        .global __udiv16, __umod16

__udiv16: PUSH Y
          PUSH X             ; divisor M
          MOV  Y, D          ; Y = dividend N
          LD   D, #17
          PUSH D             ; [SP+0] = counter; M at [SP+2..3]
          LD   X, #0         ; X = quotient Q
          LD   D, #0         ; D = remainder R
.loop:    PUSH D             ; stash R (counter now at [SP+2])
          MOV  D, Y
          SHL  B
          ROL  A             ; C = next dividend bit
          MOV  Y, D
          LD   A, [SP+2]
          DEC  A             ; Z = done; C unchanged
          ST   [SP+2], A
          POP  D             ; R back; flags unchanged
          JZ   .done
          ROL  B
          ROL  A             ; R = 2R + bit; C = bit 16 of R
          ADD  X, X          ; Q <<= 1 (no flags)
          JC   .big
          SUB  B, [SP+2]     ; trial R - M
          SBC  A, [SP+3]
          JNC  .fits
          ADD  B, [SP+2]     ; R < M: restore
          ADC  A, [SP+3]
          JR   .loop
.big:     SUB  B, [SP+2]     ; R >= 2^16 > M: always fits;
          SBC  A, [SP+3]     ; the borrow cancels bit 16
.fits:    INC  X             ; Q |= 1
          JR   .loop
.done:    ADD  SP, #4        ; drop counter and M
          POP  Y
          PUSH D             ; swap: D = Q, X = R
          MOV  D, X
          POP  X
          RET

__umod16: CALL __udiv16
          MOV  D, X
          RET
