# Game of Life with OpenMP

[![CI](https://github.com/nikoslaz/game-of-life-openmp/actions/workflows/ci.yml/badge.svg)](https://github.com/nikoslaz/game-of-life-openmp/actions/workflows/ci.yml)

[Conway's Game of Life](https://en.wikipedia.org/wiki/Conway%27s_Game_of_Life) in C, parallelised with
OpenMP. The world wraps around at the edges (a torus). The result is **identical for any number of
threads** and matches a simple serial reference, which CI checks on every push.

*Course assignment for HY-342 Parallel Programming, University of Crete (2024), revised in 2026.*

## How it works

- One `#pragma omp parallel` region covers the whole run, so threads are created once, not every
  generation.
- Each generation is a `#pragma omp for collapse(2) schedule(static)` over all cells. Every cell reads the
  current grid and writes only its own cell of the next grid, so there are no data races and no locks.
- After each generation the two grids are **swapped** (a pointer swap in `#pragma omp single`) instead of
  being copied back, which saves a full pass over the grid per generation.
- Neighbours are counted with wrap-around indices, so cells on the edges see the opposite side.

## Build and run

```bash
# Linux
make

# macOS (brew install libomp)
make CC=clang OMPFLAG="-Xpreprocessor -fopenmp -I$(brew --prefix libomp)/include" \
     LDFLAGS="-L$(brew --prefix libomp)/lib -lomp"
```

```bash
./gol <input_file> <generations> <output_file> [threads]
./gol inputs/test.txt 10 result.txt 4
```

If `threads` is omitted, OpenMP's default is used (usually all CPU cores). The program prints the
grid size, thread count and time of the generation loop.

## Verification

`make test` runs `tests/check.sh`, which checks that:

- a **blinker** has period 2
- a **glider** on an 8×8 torus is back in its starting place after 32 generations (it moves one cell
  diagonally every 4 generations), which tests the wrap-around
- the output matches **`tests/reference.py`**, an independent serial implementation, on the sample inputs
- the result on **1, 2, 3 and 4 threads is byte-identical**

## Performance

Generation loop only (file I/O not included), 2-core Intel Xeon VM, `gcc -O2`:

| World | Generations | 1 thread | 2 threads | Speedup |
|---|---|---|---|---|
| 1000 × 1000 (`inputs/glid1.txt`) | 100 | 2.58 s | 1.35 s | 1.9× |
| 2000 × 2000 (random, 30% alive) | 50 | 5.30 s | 2.77 s | 1.9× |

The loop scales almost linearly, because every cell is independent and the work per cell is equal, so
`schedule(static)` balances it well.

Larger worlds can be generated with `bench/make_input.py` (the original 10000 × 10000 benchmark input
is about 200 MB, over GitHub's file size limit):

```bash
python3 bench/make_input.py 10000 0.3 1 > glid2.txt
./gol glid2.txt 10 result.txt
```

## Input and output format

Each row is a line of cells separated by `|`. `*` is a live cell and a space is a dead cell:

```
| |*| |
| |*| |
| |*| |
```

All rows must have the same number of cells. The output file uses the same format.

## Files

| Path | Description |
|---|---|
| `src/gol.c` | OpenMP implementation |
| `inputs/` | `test.txt` (8 × 8) and `glid1.txt` (1000 × 1000) |
| `tests/` | `check.sh`, the serial `reference.py`, and small pattern files |
| `bench/make_input.py` | Random world generator for benchmarks |
| `docs/report_gr.pdf` | Original course report (in Greek), with timings from the 2024 version |
