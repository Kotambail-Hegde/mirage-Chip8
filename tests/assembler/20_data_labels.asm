; Labels on data, labels inside DW

    LD I, SPRITE
    DRW V0, V1, 3
    RET
SPRITE:
    DB 0xF0, 0x90, 0xF0
TABLE:
    DW SPRITE, TABLE
