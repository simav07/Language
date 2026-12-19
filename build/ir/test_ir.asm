PUSH 5002
POP BX
PUSH 1
POP [5000]
PUSH 2
POP [5001]
CALL :Hogwarts
HLT

:fibonacci
PUSH [BX+0]
PUSH 0
JB :.cmp1
PUSH 0
JUMP :.cend1
:.cmp1
PUSH 1
:.cend1
PUSH 0
JE :.if0
PUSH 0
PUSH 1
SUB
POP AX
RET
:.if0
PUSH [BX+0]
PUSH 2
JB :.cmp3
PUSH 0
JUMP :.cend3
:.cmp3
PUSH 1
:.cend3
PUSH 0
JE :.if2
PUSH [BX+0]
POP AX
RET
JUMP :.end2
:.if2
PUSH [BX+0]
PUSH 1
SUB
PUSH BX
PUSH 1
ADD
POP BX
POP [BX+0]
CALL :fibonacci
PUSH BX
PUSH 1
SUB
POP BX
PUSH AX
PUSH [BX+0]
PUSH 2
SUB
PUSH BX
PUSH 1
ADD
POP BX
POP [BX+0]
CALL :fibonacci
PUSH BX
PUSH 1
SUB
POP BX
PUSH AX
ADD
POP AX
RET
:.end2
PUSH 0
POP AX
RET

:Hogwarts
PUSH 0
POP [BX+0]
:.while4
PUSH [BX+0]
PUSH 8
JB :.cmp5
PUSH 0
JUMP :.cend5
:.cmp5
PUSH 1
:.cend5
PUSH 0
JE :.wend4
PUSH [BX+0]
PUSH BX
PUSH 1
ADD
POP BX
POP [BX+0]
CALL :fibonacci
PUSH BX
PUSH 1
SUB
POP BX
PUSH AX
OUT
PUSH [BX+0]
PUSH 1
ADD
POP [BX+0]
JUMP :.while4
:.wend4
PUSH 0
POP AX
RET
PUSH 0
POP AX
RET

; Patronus(x, y, radius): [BX+0], [BX+1], [BX+2]

:Patronus
    ; AX = x, CX = y
    PUSH 0
    POP CX

:Patronus_row
    PUSH CX
    PUSH 50
    JAE :Patronus_end

    PUSH 0
    POP AX

:Patronus_column
    PUSH AX
    PUSH 100
    JAE :Patronus_next_row

    CALL :Patronus_check
    PUSH 38
    MUL

    ; RAM[x + y * 100] = 38 or 0
    PUSH AX
    PUSH CX
    PUSH 100
    MUL
    ADD
    POP DX
    POP [DX]

    ; x++
    PUSH AX
    PUSH 1
    ADD
    POP AX
    JUMP :Patronus_column

:Patronus_next_row
    ; y++
    PUSH CX
    PUSH 1
    ADD
    POP CX
    JUMP :Patronus_row

:Patronus_end
    ; DrawRam
    PUSH 6999
    POP AX

    PUSH 0
    POP AX
    RET

:Patronus_check
    ; OX = x - centerX, DX = y - centerY
    PUSH AX
    PUSH [BX+0]
    SUB
    POP OX

    PUSH CX
    PUSH [BX+1]
    SUB
    POP DX

    ; OX^2 * (2 / 12) + DX^2 <= radius^2
    PUSH OX
    PUSH OX
    MUL
    PUSH 2
    PUSH 12
    DIV
    MUL

    PUSH DX
    PUSH DX
    MUL
    ADD

    PUSH [BX+2]
    PUSH [BX+2]
    MUL
    JA :Patronus_outside

    PUSH 1
    RET

:Patronus_outside
    PUSH 0
    RET

