# mirage-Chip8

[![Releases](https://img.shields.io/github/v/release/Kotambail-Hegde/mirage-Chip8?style=flat&label=Release)](https://github.com/Kotambail-Hegde/mirage-Chip8/releases/latest)
[![Linux](https://img.shields.io/github/actions/workflow/status/Kotambail-Hegde/mirage-Chip8/build.yml?branch=main&label=Linux)](https://github.com/Kotambail-Hegde/mirage-Chip8/actions/workflows/build.yml)
[![Windows](https://img.shields.io/github/actions/workflow/status/Kotambail-Hegde/mirage-Chip8/build.yml?branch=main&label=Windows)](https://github.com/Kotambail-Hegde/mirage-Chip8/actions/workflows/build.yml)
[![Emscripten](https://img.shields.io/github/actions/workflow/status/Kotambail-Hegde/mirage-Chip8/build.yml?branch=main&label=Emscripten)](https://github.com/Kotambail-Hegde/mirage-Chip8/actions/workflows/build.yml)
---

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
mc8 --version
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

## Supported instructions

| Instruction | Opcode |
|---|---|
| `CLS` | 00E0 |
| `RET` | 00EE |
| `JP addr` | 1nnn |
| `JP V0, addr` | Bnnn |
| `CALL addr` | 2nnn |
| `SE Vx, byte` | 3xkk |
| `SE Vx, Vy` | 5xy0 |
| `SNE Vx, byte` | 4xkk |
| `SNE Vx, Vy` | 9xy0 |
| `LD Vx, byte` | 6xkk |
| `LD Vx, Vy` | 8xy0 |
| `LD I, addr` | Annn |
| `LD Vx, [I]` | Fx65 |
| `LD [I], Vx` | Fx55 |
| `LD Vx, DT` | Fx07 |
| `LD DT, Vx` | Fx15 |
| `LD ST, Vx` | Fx18 |
| `LD Vx, K` | Fx0A |
| `LD F, Vx` | Fx29 |
| `LD B, Vx` | Fx33 |
| `SUBN Vx, Vy` | 8xy7 |
| `SYS addr` | 0nnn |
| `ADD Vx, byte` | 7xkk |
| `ADD Vx, Vy` | 8xy4 |
| `ADD I, Vx` | Fx1E |
| `OR Vx, Vy` | 8xy1 |
| `AND Vx, Vy` | 8xy2 |
| `XOR Vx, Vy` | 8xy3 |
| `SUB Vx, Vy` | 8xy5 |
| `SHR Vx` or `SHR Vx, Vy` | 8xy6 |
| `SHL Vx` or `SHL Vx, Vy` | 8xyE |
| `RND Vx, byte` | Cxkk |
| `DRW Vx, Vy, n` | Dxyn |
| `SKP Vx` | Ex9E |
| `SKNP Vx` | ExA1 |

Directives:

| Directive | What it does |
|---|---|
| `NAME:` | defines a label |
| `NAME EQU value` | defines a constant |
| `DB v, v, ...` | emits bytes |
| `DW v, v, ...` | emits 16-bit words (big-endian) |
| `ORG addr` | sets the address of the lines after it (0x200 to 0xFFF) |
| `.include "file"` | inserts another file |

Mnemonics are uppercase. Registers, `I` and `[I]` are not case-sensitive. Numbers can be decimal, `0x12`, `$12` or `0b1010`. A label or constant can be used wherever a number is expected. Comments start with `;`.

Instructions that are not supported yet are listed under To do.

## Example

```
; counts V0 up to 10 then returns
        LD V0, 0
LOOP:   ADD V0, 1
        SE V0, LIMIT
        JP LOOP
        RET

LIMIT   EQU 10
```

## Tests

Tests are in `tests/assembler`. Each `.asm` is assembled and the output is compared byte for byte with the `.ref` file next to it.

Anything under `tests/assembler/expected_fail/` passes only if assembly fails. There is no `.ref` for those, and the comment at the top of each file says which error to expect.

```
mc8 -test          # all
mc8 -test 12       # one test
```

## To do

Assembler:
- Include-once, so the same file can be included twice
- Expected-failure tests only check that assembly fails, not which error
