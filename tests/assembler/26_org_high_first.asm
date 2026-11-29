; Higher block first, lower block after, gap zero-filled

    ORG 0x250
BLOCK_B:
    CLS
    RET
    ORG 0x200
BLOCK_A:
    LD V0, 1
    JP BLOCK_B
