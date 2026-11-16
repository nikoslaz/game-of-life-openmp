# Game of Life with OpenMP

[Conway's Game of Life](https://en.wikipedia.org/wiki/Conway%27s_Game_of_Life) in C,
parallelized with OpenMP. Assignment 2 for HY-342 (Parallel Programming), University of Crete.

Each generation is computed in parallel over all cells (`omp for collapse(2)`) into a second
grid, which is then copied back. The world wraps around at the edges, like a torus.

## Files

| File | Description |
|---|---|
| `main.c` | Game of Life implementation |
| `test.txt` | Small 8x8 example |
| `glid1.txt` | 1000x1000 example |
| `Report.pdf` / `Report.odt` | Report with timings (in Greek) |

The 10000x10000 benchmark input (`glid2.txt`, 200 MB) is not in the repository because it is
over GitHub's file size limit.

## Build & run

```bash
# Linux
gcc -O2 -fopenmp main.c -o gol

# macOS (brew install libomp)
clang -O2 -Xpreprocessor -fopenmp -I$(brew --prefix libomp)/include \
      -L$(brew --prefix libomp)/lib -lomp main.c -o gol
```

```bash
./gol <input_file> <generations> <output_file> [threads]
./gol test.txt 10 result.txt 4
```

If `threads` is omitted, OpenMP's default is used (usually the number of CPU cores).

## Input / output format

Each row is a line of cells separated by `|`. `*` is a live cell and a space is a dead cell:

```
| |*| |
| |*| |
| |*| |
```

The output file uses the same format.
