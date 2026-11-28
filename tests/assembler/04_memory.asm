; Memory and index register

LD I, 0x200
LD I, 0xFFF
LD V0, [I]
LD [I], V0
