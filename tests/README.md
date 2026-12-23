# CC3k Tests

This directory contains CC3k's self-contained C++14 unit and integration test
suite along with the cross-platform code coverage reporting tool. No external
test frameworks or package managers are required.

## Running tests

From the repository root:

```sh
make test
```

`make test` compiles all library objects under `src/` (excluding `src/main.cc`)
and all `tests/*.cc` files into `build/cc3k_tests` and executes the suite.

### Filtering tests

Pass any substring to run a matching subset of suites or individual test cases:

```sh
./build/cc3k_tests WorldTest
./build/cc3k_tests Interactive
./build/cc3k_tests CliTest.SeedParsingAndValidation
```

### Testing with GCC or sanitizers

```sh
# Build and run tests with GCC
make clean && make CXX=g++ test

# Run tests with AddressSanitizer + UndefinedBehaviorSanitizer
make clean && make \
  CXXFLAGS="-std=c++14 -O1 -g -Wall -Wextra -Werror=vla -fsanitize=address,undefined -fno-omit-frame-pointer" \
  LDFLAGS="-fsanitize=address,undefined" \
  test
```

## Code coverage

Run the instrumented coverage suite from the repository root:

```sh
make coverage
```

This compiles into an isolated `build/coverage/` directory with `--coverage -O0 -g`,
executes the full test suite, and runs [`coverage_report.py`](coverage_report.py)
to aggregate execution counts across all translation units (including inline
header functions in `src/`).

- **Linux / GNU `gcov`**: automatically uses `gcov --json-format --stdout` and
  reports both per-file **Lines** and **Functions** coverage.
- **macOS / Apple LLVM `gcov`**: automatically falls back to
  `gcov --stdout -o <obj_dir> <file.gcno>` and reports per-file **Lines**
  coverage.

### Advanced coverage script options

After running `make coverage`, you can invoke [`coverage_report.py`](coverage_report.py)
directly for deeper inspection or CI checks:

```sh
# Print uncovered line numbers for each file
python3 tests/coverage_report.py --uncovered build/coverage/src/*/*.o build/coverage/tests/*.o

# Enforce a minimum overall line coverage percentage (exits non-zero if below)
python3 tests/coverage_report.py --min-line 90 build/coverage/src/*/*.o build/coverage/tests/*.o

# Force the portable text-parser path (`gcov --stdout`)
python3 tests/coverage_report.py --text build/coverage/src/*/*.o build/coverage/tests/*.o
```

## Suite layout

| File | Responsibility |
| --- | --- |
| [`test_framework.h`](test_framework.h) | Lightweight header-only test registry, runner, and `EXPECT_*` assertions |
| [`test_main.cc`](test_main.cc) | Test runner `main()` with optional substring filtering |
| [`coverage_report.py`](coverage_report.py) | Cross-platform `gcov` aggregator for GNU and Apple/LLVM toolchains |
| [`test_core.cc`](test_core.cc) | `Pos`, bounds/indexing, all 8 directions, and deterministic `Rng` |
| [`test_cli.cc`](test_cli.cc) | CLI flag parsing (`-i`/`--interactive`, `--seed`, `-h`, `--`, map/save args) |
| [`test_actors.cc`](test_actors.cc) | Playable races, gold multipliers, buff clamping/clearing, combat formulas, enemies |
| [`test_items.cc`](test_items.cc) | Potions (`RH`/`BA`/`BD`/`PH`/`WA`/`WD`), Elf inversion, treasures, Barrier Suit |
| [`test_world.cc`](test_world.cc) | BFS chamber detection, floor generation invariants, movement, combat, compass/stairs, Dragons, Merchants, teleports, error paths |
| [`test_serializer.cc`](test_serializer.cc) | Companion `data_` paths, save/load round-trips, multi-floor maps, malformed input errors |
| [`test_renderer.cc`](test_renderer.cc) | Standard vs interactive rendering (`\033[?1049h`, `\033[H`, `\033[K`, `\033[J`), RAII session guard, revealed stairs |
| [`test_game.cc`](test_game.cc) | Scripted end-to-end sessions in standard and interactive modes (5-floor win, death/restart, save/reload, EOF handling) |

## Adding new tests

1. Add a `TEST(SuiteName, TestName)` block to an existing `test_*.cc` file, or
   create a new `tests/test_<module>.cc` file (`Makefile` picks up `tests/*.cc`
   automatically).
2. Use the assertions provided by [`test_framework.h`](test_framework.h):
   - `EXPECT_TRUE(cond)` / `EXPECT_FALSE(cond)`
   - `EXPECT_EQ(actual, expected)` / `EXPECT_NE(actual, unexpected)`
   - `EXPECT_NEAR(actual, expected, tol)`
   - `EXPECT_CONTAINS(haystack, needle)` / `EXPECT_NOT_CONTAINS(haystack, needle)`
   - `EXPECT_THROWS(expr, ExceptionType)`
3. Run `make format`, `make test`, and `make coverage` (and `make bear` if you
   added a new `.cc` file so `compile_commands.json` stays up to date for
   `clangd`).
