# mirage-Chip8

CHIP-8 interpreter, assembler, disassembler, shared core, CLI and DLL/plugin.

Right now only the assembler is implemented. The rest is listed under To do.

## Build

Needs CMake 3.25+ and a C++23 compiler.

```
cmake -S . -B build
cmake --build build --config Release
```

Targets:
- `mirage_chip8_core`: static library with the assembler
- `mirage_chip8_cli`: the `mc8` command line tool
- `mirage_chip8_plugin`: shared library (DLL)

## Usage

```
mc8 [-q | -v | -vv] <input.asm> [-o output.ch8]
mc8 [-q | -v | -vv] -test [all | test_number]
```

If `-o` is not given, the output is the input name with a `.ch8` extension.

Log levels: `-q` errors only, default is errors/warnings/info, `-v` verbose, `-vv` debug.

## Assembler

The output is a flat binary that loads at 0x200, and the first byte of the file is address 0x200.

Syntax:
- `;` starts a comment
- Labels: `NAME:`. Several per line are allowed, and the instruction can follow on the same line. Names are case-sensitive.
- Numbers: decimal, `0x12`, `$12`, `0b1010`
- Mnemonics are uppercase. Registers, `I` and `[I]` are case-insensitive.
- `NAME EQU value` defines a constant (numeric literal only)
- `DB v, v, ...` emits bytes
- `DW v, v, ...` emits 16-bit words, big-endian
- `ORG addr` sets the address for the lines after it. It must be between 0x200 and 0xFFF and alone on its line. Gaps are zero-filled and overlapping code or data is an error.
- `.include "file"` splices the file in place, relative to the including file. Circular includes are rejected.

Instructions: `CLS`, `RET`, `JP addr`, `JP V0, addr`, `CALL`, `SE`, `SNE`, `LD Vx, byte`, `LD Vx, Vy`, `LD I, addr`, `LD Vx, [I]`, `LD [I], Vx`, `ADD Vx, byte`, `ADD Vx, Vy`, `OR`, `AND`, `XOR`, `SUB`, `SHR`, `SHL`, `RND`, `DRW`, `SKP`, `SKNP`.

Two passes: pass 1 finds labels and constants and works out each line's address, pass 2 resolves symbols and encodes.

Errors print as `file:line: message`.

## Tests

Tests are in `tests/assembler`. Each `.asm` is assembled and the output is compared byte for byte with the `.ref` file next to it.

Anything under `tests/assembler/expected_fail/` passes only if assembly fails. There is no `.ref` for those, and the comment at the top of each file says which error to expect.

```
mc8 -test          # all
mc8 -test 12       # one test
```

## To do

Assembler:
- `SYS`, `SUBN`
- `LD Vx, DT`, `LD Vx, K`, `LD DT, Vx`, `LD ST, Vx`, `LD F, Vx`, `LD B, Vx`
- `ADD I, Vx`
- Expressions in `EQU` (`A EQU B + 1`)
- Include-once, so the same file can be included twice
- Share the duplicated operand matchers (`LD`/`ADD`/`SE`/`SNE` register and immediate forms)
- Expected-failure tests only check that assembly fails, not which error

Project:
- Interpreter
- Disassembler
- Plugin interface