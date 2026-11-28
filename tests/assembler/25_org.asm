; ORG with a gap, a label at the new origin, and ORG going backwards

    JP MAIN
    ORG 0x208
DATA:
    DB 0xAA, 0xBB
    ORG 0x204
MAIN:
    LD I, DATA
    RET
