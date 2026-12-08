#!/usr/bin/env bash
# Correctness checks for the OpenMP Game of Life.
# Usage: tests/check.sh [path/to/gol]
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
GOL="$(realpath "${1:-$ROOT/gol}")"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK"

fail() { echo "FAIL: $*"; exit 1; }

# 1. Known patterns
"$GOL" "$ROOT/tests/data/blinker5.txt" 2 out.txt 2 > /dev/null
cmp -s out.txt "$ROOT/tests/data/blinker5.txt" || fail "blinker does not return after 2 generations"
"$GOL" "$ROOT/tests/data/blinker5.txt" 1 out.txt 2 > /dev/null
cmp -s out.txt "$ROOT/tests/data/blinker5.txt" && fail "blinker did not change after 1 generation"
echo "ok: blinker has period 2"

# A glider moves one cell diagonally every 4 generations, so on an 8x8 torus it is back after 32
"$GOL" "$ROOT/tests/data/glider8.txt" 32 out.txt 2 > /dev/null
cmp -s out.txt "$ROOT/tests/data/glider8.txt" || fail "glider does not wrap around the torus"
echo "ok: glider wraps around the torus"

# 2. Same result as a simple serial reference implementation
for case in "test.txt 10" "glid1.txt 5"; do
    set -- $case
    python3 "$ROOT/tests/reference.py" "$ROOT/inputs/$1" "$2" ref.txt
    "$GOL" "$ROOT/inputs/$1" "$2" out.txt 2 > /dev/null
    cmp -s out.txt ref.txt || fail "$1 after $2 generations differs from the reference"
done
echo "ok: matches the serial reference"

# 3. The result must not depend on the number of threads
"$GOL" "$ROOT/inputs/glid1.txt" 50 t1.txt 1 > /dev/null
for t in 2 3 4; do
    "$GOL" "$ROOT/inputs/glid1.txt" 50 "t$t.txt" "$t" > /dev/null
    cmp -s t1.txt "t$t.txt" || fail "result on $t threads differs from 1 thread"
done
echo "ok: same result on 1, 2, 3 and 4 threads"

echo "All checks passed."
