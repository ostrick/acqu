#!/bin/bash

directory="/data/2025-07_He/Full"
outfile="input.txt"

shopt -s nullglob

for file in "$directory"/*.root; do
    printf 'input = %s\n' "$file"
done > "$outfile"
