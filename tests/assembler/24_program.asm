; Small realistic program

START:
    CLS
    LD V0, 0
    LD V1, 0
    LD I, SPRITE
LOOP:
    DRW V0, V1, 4
    ADD V0, 8
    SE V0, 64
    JP LOOP
    SKP V2
    JP START
    RET
SPRITE:
    DB 0xF0, 0x90, 0x90, 0xF0
