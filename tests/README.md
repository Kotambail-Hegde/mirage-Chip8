# Mirage CHIP-8 Assembler Tests

This archive contains the initial assembly-source test cases for `mirage-Chip8`.

## Contents

- `tests/assembler/01_basic.asm` through `10_include.asm`
- `tests/assembler/constants.inc` (included by `10_include.asm`)
- `tests/expected/` (reserved for verified `.ch8` outputs)

## Conventions used by these tests

- Default program start address: `0x200`
- CHIP-8 instructions are 2 bytes.
- Instruction words and `DW` values are emitted big-endian.
- `DB` emits bytes directly.
- `.include "file.inc"` includes another source file.
- `EQU` defines a constant.

## Running

The intended CLI usage is:

```bat
mc8 assemble tests/assembler/01_basic.asm -o tests/expected/01_basic.ch8
```

Repeat for each test case.
