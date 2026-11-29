; EXPECTED FAILURE: Program exceeds CHIP-8 memory (0x1000)
; CLS at 0xFFF needs 0xFFF-0x1000

    ORG 0xFFF
    CLS
