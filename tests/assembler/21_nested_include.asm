; Nested include in a subdirectory, code and constants from includes

    JP MAIN
.include "lib/a.inc"
MAIN:
    CALL HELPER
    DRW V0, V1, HEIGHT
    LD V2, WIDTH
