#!/usr/bin/env python3
"""Simple serial Game of Life on a torus, used to check the OpenMP version.

Usage: reference.py input_file generations output_file
"""
import sys


def read_world(path):
    with open(path) as f:
        return [[1 if ch == "*" else 0 for ch in line.rstrip("\n") if ch in "* "] for line in f]


def step(world):
    rows, cols = len(world), len(world[0])
    nxt = [[0] * cols for _ in range(rows)]
    for i in range(rows):
        for j in range(cols):
            n = sum(world[(i + di) % rows][(j + dj) % cols]
                    for di in (-1, 0, 1) for dj in (-1, 0, 1)) - world[i][j]
            nxt[i][j] = 1 if n == 3 or (world[i][j] and n == 2) else 0
    return nxt


def write_world(path, world):
    with open(path, "w") as f:
        for row in world:
            f.write("|" + "|".join("*" if c else " " for c in row) + "|\n")


if __name__ == "__main__":
    world = read_world(sys.argv[1])
    for _ in range(int(sys.argv[2])):
        world = step(world)
    write_world(sys.argv[3], world)
