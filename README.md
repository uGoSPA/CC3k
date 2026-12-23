# CC3k

CC3k (ChamberCrawler3000) is a turn-based terminal dungeon crawler written in
C++14. Choose a playable race, battle monsters, gather treasure and potions,
find the compass to reveal the stairs, and survive all five floors.

Each floor uses a 79-by-25 five-chamber layout with procedurally placed
enemies, potions, treasure hoards, and a guarded Barrier Suit. CC3k supports
both classic scrolling output and a flicker-free in-place interactive terminal
mode (`-i` / `--interactive`).

## Build and play

You need GNU Make and a C++14 compiler (`clang++` or `g++`). From the
repository root in a Unix shell (macOS, Linux, or WSL on Windows):

```sh
make
./cc3k             # Classic scrolling output
./cc3k -i          # Interactive mode (overwrites map in-place each turn)
./cc3k --seed 42   # Deterministic floor generation
./cc3k --help      # Show CLI usage and options
```

Run `cc3k` from the repository root so it can load
[the default floor layout](assets/layout.txt).

### Make targets

| Target | Description |
| --- | --- |
| `make` / `make all` | Build the `cc3k` binary (`clang++` by default; pass `CXX=g++` for GCC) |
| `make test` | Build and run the C++14 test suite under [`tests/`](tests/) |
| `make coverage` | Run instrumented tests and print a per-file `gcov` coverage summary |
| `make format` | Apply [`.clang-format`](.clang-format) across all `src/` and `tests/` files |
| `make bear` | Regenerate `compile_commands.json` (for `clangd`) covering `src/` and `tests/` |
| `make clean` | Remove `build/` and the `cc3k` binary |

### Command-line options

| Option / Argument | Description |
| --- | --- |
| `-i`, `--interactive` | Render in an alternate screen buffer and overwrite the map in-place each turn |
| `--seed N` | Seed the random number generator for reproducible runs |
| `-h`, `--help` | Display usage information and exit |
| `<map>` | Load floor layout(s) from a custom 79×25 map file |
| `<map> read` | Resume a saved game using `<map>` and its paired `data_<map>` file |

Flags can be combined in any order, for example `./cc3k -i --seed 42` or
`./cc3k -i examples/saves/save.txt read`.

## Gameplay and controls

### Playable races

| Key | Race | HP | Atk | Def | Trait |
| --- | --- | --- | --- | --- | --- |
| `h` | Human | 140 | 20 | 20 | Balanced stats |
| `d` | Dwarf | 100 | 20 | 30 | Double gold value |
| `e` | Elves | 140 | 30 | 10 | Negative potions (`PH`, `WA`, `WD`) act as positive |
| `o` | Orc | 180 | 30 | 25 | Half gold value |

### Commands

| Command | Action |
| --- | --- |
| `no`, `so`, `ea`, `we`, `ne`, `nw`, `se`, `sw` | Move in one of eight directions |
| `a<direction>` (e.g. `ano`) | Attack an adjacent enemy |
| `u<direction>` (e.g. `une`) | Use an adjacent potion |
| `t<RR><CC>` (e.g. `t0410`) | Teleport to an empty tile at row `RR`, column `CC` |
| `s` | Prompt for a filename, save the current floor and stats, and exit |
| `r` | Restart from floor 1 |
| `q` | Quit |

### Custom maps and saves

```sh
./cc3k examples/maps/layout1.txt
./cc3k examples/saves/save.txt read
```

- **Custom maps**: Multi-floor map files (concatenated 25-row × 79-column
  floors) are read floor by floor. If a file contains fewer than five floors,
  subsequent floors seamlessly fall back to procedural generation.
- **Saves**: Saving to `run.txt` writes `run.txt` (floor state) and
  `data_run.txt` (floor level, race, gold, HP, Atk, Def, Barrier Suit) in the
  same directory. Keep both files together when moving a save, and create any
  target subdirectory beforehand.

## Testing and code coverage

CC3k includes a zero-dependency C++14 unit and integration test suite (40 tests)
along with cross-platform `gcov` coverage reporting (GNU `gcov` on Linux and
Apple/LLVM `gcov` on macOS):

```sh
make test
make coverage
```

See [`tests/README.md`](tests/README.md) for details on running filtered tests,
inspecting uncovered lines, running with ASan/UBSan, and adding new tests.

## Repository layout

| Path | Contents |
| --- | --- |
| [`src/`](src/) | Thin CLI entry point ([`main.cc`](src/main.cc)) |
| [`src/core/`](src/core/) | Geometry/direction primitives, seedable RNG, and CLI parser |
| [`src/actors/`](src/actors/) | Playable races, enemy types, and combat formulas |
| [`src/items/`](src/items/) | Data-driven potions, treasures, and the Barrier Suit |
| [`src/world/`](src/world/) | Contiguous floor grid, BFS chamber detection, cells, and turn simulation |
| [`src/io/`](src/io/) | Buffered standard/interactive terminal renderer, ANSI codes, and save serializer |
| [`src/game/`](src/game/) | Unified game loop and session lifecycle |
| [`tests/`](tests/) | Unit/integration test suite and coverage reporter ([`tests/README.md`](tests/README.md)) |
| [`assets/`](assets/) | Default five-chamber floor layout required at runtime |
| [`examples/`](examples/) | Sample multi-floor map and paired save files |
| [`docs/`](docs/) | Original [design write-up](docs/design.pdf), [UML diagram](docs/uml-final.pdf), and [assignment notes](docs/bonus.txt) |
| [`archive/`](archive/) | Historical source snapshot (`cc3k.zip`), older map snapshot, and course example; not part of the build |

## License

Original material that Jiaze Xiao has the right to license is available under
the [MIT + NO CLAUDE License (MITNC-1.0)](LICENSE). Third-party materials are
not covered by this grant and remain subject to their own terms and rights.
In particular, [`archive/shuffle.cc`](archive/shuffle.cc) is copyright the
University of Waterloo and retains its existing notice.
