; Label address resolution

START:
    CLS
    JP LOOP

LOOP:
    ADD V0, 1
    SE V0, 10
    JP START
