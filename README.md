# mirage-Chip8

CHIP-8 interpreter, assembler, disassembler, shared core, CLI and DLL/plugin.

Right now only the assembler is implemented. The rest is listed under To do.

The `.ch8` files it produces can be run in [Masquerade Emulator](https://github.com/Kotambail-Hegde/Masquerade-Emulator), a sister project that has a CHIP-8 core.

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

## Assembler features

- Most of the CHIP-8 instruction set (the rest is under To do)
- Labels, including forward references
- Constants with `EQU`
- Data with `DB` and `DW`
- `ORG`, with overlap detection
- `.include` files
- Decimal, hex (`0x12`, `$12`) and binary (`0b1010`) numbers
- Error messages with file and line number
- Log levels, from quiet to debug
- Built-in regression tests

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
