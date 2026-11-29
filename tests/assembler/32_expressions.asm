; Expressions in EQU, operands, DB/DW and ORG

BASE    EQU 0x300
SIZE    EQU 5 * 4
LAST    EQU BASE + SIZE - 1
HALF    EQU (SIZE + 2) / 2
NEG     EQU 10 - 3 * 2

    LD V0, SIZE + 1
    LD I, TABLE + 2
    JP DONE - 2
    DB HALF, NEG
    DW LAST
    ORG BASE + 0x10
TABLE:
    DB 1, 2, 3
DONE:
    RET
