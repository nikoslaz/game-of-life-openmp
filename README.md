# Game of Life with OpenMP

Parallel [Conway's Game of Life](https://en.wikipedia.org/wiki/Conway%27s_Game_of_Life) in C with
OpenMP, written for CS342 (Parallel Programming) at the University of Crete.
The world wraps around at the edges (torus).

## Build & run

```bash
# Linux
gcc -O2 -fopenmp main.c -o gol
# macOS (brew install libomp)
clang -O2 -Xpreprocessor -fopenmp -I$(brew --prefix libomp)/include -L$(brew --prefix libomp)/lib -lomp main.c -o gol

./gol <input_file> <generations> <output_file> [threads]
./gol test.txt 10 result.txt 4
```

`threads` defaults to the OpenMP default (usually the number of CPU cores).

## Input / output format

Each row is a line of cells separated by `|`; `*` is alive and a space is dead:

```
| |*| |
| |*| |
| |*| |
```

`test.txt` and `glid1.txt` are sample inputs. The report with timings is `Report.pdf` (in Greek).
