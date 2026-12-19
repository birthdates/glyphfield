# glyphfield

[![CI & Release](https://github.com/liam/glyphfield/actions/workflows/ci.yml/badge.svg)](https://github.com/liam/glyphfield/actions/workflows/ci.yml)
![Language](https://img.shields.io/badge/language-C11-blue.svg)
![License](https://img.shields.io/badge/license-GPL--3.0-green.svg)

A fast, zero-dependency **C11 physics-driven typography specimen viewer, glyph inspector, and kerning playground**.

![glyphfield preview](assets/preview.svg)

## Why I built this

Typography tools usually treat letters as rigid, static boxes. **glyphfield** treats every glyph as a physical body whose mass comes from its real ink area, linked to its neighbors by spring-damper kerning constraints and optical spacing profiles. You can drop glyphs under gravity, send impulse waves across a line of text, inspect exact left/right optical margin profiles, and run a damped physics relaxation solver to compute balanced kerning pairs.

## Features

| Feature | Description |
| :--- | :--- |
| **Physics Kerning Playground** | Live semi-implicit Euler simulation with spring-damper kerning constraints, gravity drop, wall/floor restitution, impulse waves, and an energy sparkline |
| **Optical Auto-Kern Solver** | Uses per-row left/right ink margin profiles to balance adjacent glyph pairs via damped physics relaxation (`k` or `--kern-solve`) |
| **Glyph Inspector** | Enlarged glyph grid with center-of-mass crosshair (`+`), per-row optical profiles, advance width, LSB/RSB, ink area, and physics mass |
| **Kerning Matrix & Undo/Redo** | Live pair-by-pair editor with visual delta bars and full undo/redo stack (`u`/`y`) |
| **SFNT / TTF Inspector** | Real binary TrueType/OpenType header & table directory parser (`--font <file.ttf>`) with clean error reporting |
| **Zero Dependencies** | Pure C11 linking only `-lm` on POSIX; compiles cleanly on macOS, Linux, and Windows |
| **Themes & Persistence** | 5 built-in 256-color themes (`Obsidian`, `Blueprint`, `Amber CRT`, `Paper`, `Solarized`) and JSON session/kerning export |

## Quick Start

```bash
make all && make run
```

Useful CLI flags:

```bash
# Single-frame snapshot with custom specimen
./build/glyphfield --snapshot --text "AVATAR"

# Auto-solve kerning pairs via optical physics
./build/glyphfield --kern-solve --text "AVATAR"

# Inspect a real TrueType/OpenType font file
./build/glyphfield --font /path/to/font.ttf --tab 4

# Export kerning table to JSON
./build/glyphfield --export-kern kerning.json

# Run physics simulation benchmark
make bench
```

## Benchmarks

Measured on Apple Silicon (arm64, `clang -std=c11 -O2`):

```
glyphfield v0.1.0 physics benchmark
  bodies:          39 glyphs
  steps:           100000
  elapsed:         0.0248 s
  throughput:      4025591 steps/s (157.00 M body-updates/s)
  final energy:    0.238747
  struct size:     3408 bytes (gf_world_t), 14064 bytes (gf_font_t)
```

## Running Tests

```bash
make test
```

## License

Licensed under the [GNU General Public License v3.0](LICENSE).
