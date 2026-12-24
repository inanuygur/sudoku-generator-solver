# Sudoku Generator and Solver

A small C++17 library and command line tool that generates sudoku puzzles with a unique solution and solves arbitrary 9x9 puzzles. No third-party dependencies.

This started as a single-file student program in 2021 and was rewritten; see [What changed since 2021](#what-changed-since-2021). A shorter [Turkish section](#türkçe) follows the English one.

## Build and test

Requires CMake 3.20 or newer and a C++17 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Single-configuration generators (Make, Ninja) put the binaries in `build/`; Visual Studio puts them in `build/Release/`. With MinGW, add `-DCMAKE_EXE_LINKER_FLAGS=-static` if the executables cannot find the runtime DLLs.

## Usage

```
sudoku generate [--difficulty easy|medium|hard] [--seed N]
sudoku solve <81 characters, '0' or '.' for empty>
sudoku --help
```

```console
$ sudoku generate --difficulty hard --seed 42
. . 6 | 5 . . | . . .
. 7 . | . . . | . . 4
8 . . | . 1 . | 3 . .
------+-------+------
. . 5 | 1 . . | . 4 9
. 8 . | . . 5 | . . 7
. . 3 | . . 4 | . . .
------+-------+------
6 . . | 2 . 9 | . 7 .
. . . | . . . | . 2 .
. 1 . | 8 7 . | 9 6 .

puzzle: ..65......7......48...1.3....51...49.8...5..7..3..4...6..2.9.7........2..1.87.96.
clues: 26
seed: 42
```

Without `--difficulty` the level is medium. Without `--seed` a random seed is chosen and printed, so any puzzle can be regenerated.

Bad input exits with a nonzero status and a message on stderr: 2 for wrong arguments, 1 for a puzzle that has conflicting digits or no solution. If a puzzle has several solutions, `solve` prints one and warns on stderr.

## How it works

**Board** (`include/sudoku/board.hpp`): a value type over 81 bytes, with parsing, printing and conflict checking.

**Solver** (`include/sudoku/solver.hpp`): backtracking. Used digits of each row, column and box are kept as 9-bit masks, and each step picks the empty cell with the fewest candidates (minimum remaining values). When that cell still has more than one, the solver also checks every row, column and box:

- a missing digit that fits in only one cell (hidden single) is placed there without branching on anything else;
- a missing digit that fits in no cell means the position is a dead end.

Neither rule discards a solution, so `count_solutions` is exact up to the caller-given limit.

**Generator** (`include/sudoku/generator.hpp`):

1. Fill an empty grid with the solver, trying digits in random order.
2. Visit the 81 cells in shuffled order.
3. Remove a clue only if `count_solutions(board, 2) == 1` still holds.
4. Stop at the target clue count, or when every cell has been tried.

| Difficulty | Target clues |
|------------|--------------|
| easy       | 40           |
| medium     | 32           |
| hard       | 24           |

A puzzle can end up with **more** clues than the target, when no remaining clue can be removed without creating a second solution. This mostly affects hard. Difficulty here means clue count only; it does not rate which solving techniques a human would need.

A given seed produces the same puzzle on every platform. `std::mt19937_64` is fully specified by the standard, but `std::shuffle` and `std::uniform_int_distribution` are not, so the project implements its own Fisher-Yates and bounded random numbers.

## Benchmark

```sh
./build/sudoku_bench 200          # Visual Studio: build/Release/sudoku_bench
```

One run on an Intel Core i5-12450H, Windows 11, g++ 13.1 Release build. Times are in microseconds and will differ on your machine; clue and node counts depend only on the seeds.

| Level  | Mean clues | Generate mean | Generate max | Solve mean | Solve max | Mean search nodes |
|--------|-----------:|--------------:|-------------:|-----------:|----------:|------------------:|
| easy   |       40.0 |         147.8 |        222.0 |        4.2 |      16.1 |              42.0 |
| medium |       32.0 |         224.5 |        386.4 |        9.2 |      23.6 |              51.0 |
| hard   |       24.7 |         861.3 |       1557.8 |       24.0 |      72.2 |              74.1 |

## Limitations

The only deductions are single candidates and hidden singles; everything else is search. Generated puzzles solve quickly, but hand-crafted inputs can still cost far more. This unsolvable one visits 247,296 search nodes (about 0.15 s for the whole command on the machine above) before reporting "no solution", against a mean of 74 for generated hard puzzles:

```sh
sudoku solve .....5.8....6.1.43..........1.5........1.6...3.......553.....61........4.........
```

## What changed since 2021

The original program had a real bug. To check that a clue could be removed, it compared only the **first** solution the solver found with the full grid. A puzzle with a second solution passed that check whenever the intended one was found first.

Measured on the original code with seeds 1 and up (g++ 13.1, -O2), where "difficulty" was the number of removal attempts:

| Original difficulty | Boards with multiple solutions | Average time per board |
|--------------------:|-------------------------------:|-----------------------:|
| 100                 | 20 of 20                       | 1783 ms                |
| 60                  | 66 of 113                      | 342 ms                 |
| 40                  | 30 of 170                      | 233 ms                 |

The rewrite counts solutions and stops at two, and the tests check uniqueness on 100 generated puzzles per difficulty. The times above are not a like-for-like comparison with the benchmark table, since difficulty is defined differently now.

Also changed: one file became a library, CLI, tests, benchmark and CI; `vector<vector<int>>` became a fixed-size value type; `rand()` seeded with the clock became an explicit, reproducible seed; identifiers and comments are now in English.

## License

[MIT](LICENSE)

## Türkçe

Tek çözümlü sudoku bulmacaları üreten ve verilen 9x9 bulmacaları çözen, C++17 ile yazılmış küçük bir kütüphane ve komut satırı aracı. Harici bağımlılığı yoktur. İlk hâli 2021'de yazılmış tek dosyalık bir öğrenci programıydı.

### Derleme ve test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### Kullanım

```sh
sudoku generate --difficulty hard --seed 42   # easy, medium veya hard
sudoku solve <81 karakter; boş hücre için 0 veya .>
```

### Nasıl çalışır

- **Çözücü:** Geri izleme kullanır. Satır, sütun ve kutulardaki rakamlar bit maskeleriyle tutulur; her adımda en az adayı olan boş hücre seçilir. Bir satır, sütun veya kutuda tek bir hücreye sığan rakam doğrudan yerleştirilir; bir rakam hiçbir hücreye sığmıyorsa o dal budanır.
- **Üretici:** Rastgele dolu bir ızgara oluşturur, hücreleri karışık sırayla boşaltır ve yalnızca bulmacanın tek çözümü kalıyorsa silme işlemini korur.
- Hedeflenen ipucu sayıları 40, 32 ve 24'tür. Çözümün tekliği bozulmadan daha fazla ipucu silinemiyorsa bulmacada hedeften fazla ipucu kalabilir.
- Aynı tohum (seed) her platformda aynı bulmacayı üretir.

### 2021'den bu yana

Eski program, bir ipucunu silerken yalnızca çözücünün bulduğu **ilk** çözümü karşılaştırıyordu; bu yüzden birden fazla çözümü olan bulmacalar denetimden geçiyordu. 100 zorluk seviyesinde 20 tahtanın 20'si, 60'ta 113 tahtanın 66'sı, 40'ta ise 170 tahtanın 30'u birden fazla çözümlüydü. Yeni sürüm çözümleri sayar ve ikinci çözümü bulduğu anda silme işlemini geri alır.

### Lisans

[MIT](LICENSE)
