# CC3k

CC3k is a turn-based terminal dungeon crawler originally built as a university
assignment. Choose a race, fight monsters, collect gold, and find the stairs
through five floors. Each floor uses the same five-chamber layout, with newly
placed enemies, potions, and treasure. The game redraws the 79-by-25 map and
status panel after each turn.

## Build and play

You need GNU Make and a C++14 compiler. From the repository root in a Unix
shell (such as WSL on Windows):

```sh
make
./cc3k             # Standard scrolling output
./cc3k -i          # Interactive mode (overwrites map in-place each turn)
./cc3k --help      # Show all CLI flags (--interactive, --seed)
```

The Makefile uses `clang++` by default; use `make CXX=g++` for GCC. Run the
game from the repository root so it can find [the default floor layout](assets/layout.txt).
`make test` builds and runs the unit and integration test suite under [`tests/`](tests/),
and `make coverage` builds an instrumented test binary with `g++ --coverage` and prints
a per-file `gcov` line and function coverage report.
`make clean` removes the executable and intermediate build files. `make format`
applies the repository's [clang-format style](.clang-format) to all sources, and
`make bear` regenerates `compile_commands.json` for `clangd`.

### Controls

Choose **human** (`h`), **dwarf** (`d`), **elf** (`e`), or **orc** (`o`) when
prompted, then enter one command at a time:

| Command | Action |
| --- | --- |
| `no`, `so`, `ea`, `we`, `ne`, `nw`, `se`, `sw` | Move in one of eight directions |
| `a<direction>` (e.g. `ano`) | Attack an adjacent enemy |
| `u<direction>` (e.g. `une`) | Use an adjacent potion |
| `s` | Ask for a filename, save, and exit |
| `r` | Restart |
| `q` | Quit |

### Example maps and saves

```sh
./cc3k examples/maps/layout1.txt
./cc3k examples/saves/save.txt read
```

The first command starts from a supplied map; the second restores saved player
stats as well. A save named `run.txt` creates `run.txt` and `data_run.txt` in the
same directory, overwriting any existing files with those names. Keep the two
files together when moving a save. To save into a subdirectory, create it first
and enter the path without spaces at the prompt.

Custom maps and saves are legacy coursework features and may not continue
correctly across floors. Use `./cc3k` without arguments for a full run.

## Repository layout

| Path | Contents |
| --- | --- |
| [`src/`](src/) | Command-line entry point (`main.cc`) |
| [`src/core/`](src/core/) | Shared geometry/direction types, RNG, and CLI option parser |
| [`src/actors/`](src/actors/) | Playable races, enemies, and combat |
| [`src/items/`](src/items/) | Potions, treasure, and equipment |
| [`src/world/`](src/world/) | Flat floor grid, BFS chamber detection, cells, and turn simulation |
| [`src/io/`](src/io/) | Buffered standard/interactive renderer, ANSI colors, and save serializer |
| [`src/game/`](src/game/) | Unified game loop and session controller |
| [`tests/`](tests/) | Self-contained C++14 unit and integration test suite (`make test`) |
| [`assets/`](assets/) | Default floor layout required at runtime |
| [`examples/`](examples/) | Sample map and paired save files |
| [`docs/`](docs/) | Original [design write-up](docs/design.pdf), [UML diagram](docs/uml-final.pdf), and [assignment notes](docs/bonus.txt) |
| [`archive/`](archive/) | [`cc3k.zip`](archive/cc3k.zip) source snapshot of v2.1.0, an older map snapshot, and a standalone course example; not part of the build |

## License

Original material that Jiaze Xiao has the right to license is available under
the [MIT + NO CLAUDE License (MITNC-1.0)](LICENSE). Third-party materials are
not covered by this grant and remain subject to their own terms and rights.
In particular, [`archive/shuffle.cc`](archive/shuffle.cc) is copyright the
University of Waterloo and retains its existing notice.
