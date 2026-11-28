; EQU constants, including use before definition

    LD V0, COLOR
    LD I, SPRITE_ADDR
    DRW V0, V1, HEIGHT
    DB COLOR
    DW SPRITE_ADDR
    RND V2, MASK

COLOR       EQU 0x0F
SPRITE_ADDR EQU 0x300
HEIGHT      EQU 5
MASK        EQU 0b11110000
