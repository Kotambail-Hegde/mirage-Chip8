; EXPECTED FAILURE: Undefined symbol 'LATER' (EQU only sees symbols defined above it)

X EQU LATER + 1
LATER EQU 5
    CLS
