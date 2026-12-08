#!/usr/bin/env python3
"""Write a random square world for benchmarks.

Usage: make_input.py size [density] [seed] > world.txt
Example: make_input.py 10000 0.3 1 > glid2.txt   (about 200 MB)
"""
import random
import sys

size = int(sys.argv[1])
density = float(sys.argv[2]) if len(sys.argv) > 2 else 0.3
random.seed(int(sys.argv[3]) if len(sys.argv) > 3 else 1)

out = sys.stdout
for _ in range(size):
    out.write("|" + "|".join("*" if random.random() < density else " " for _ in range(size)) + "|\n")
