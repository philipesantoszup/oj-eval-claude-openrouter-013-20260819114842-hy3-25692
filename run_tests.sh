#!/bin/bash
# Local test harness for map.hpp
set -u
SRC=/workspace/problem_013/src
ROOT=/workspace/problem_013
CXX=g++-13

run_one() {
    local d="$1"
    local name
    name=$(basename "$d")
    local work
    work=$(mktemp -d)
    # copy nothing; rely on -I
    ( cd "$work" || exit 1
      # compile
      "$CXX" -std=c++17 -O2 -I"$SRC" -I"$ROOT" -I"$d" "$d/code.cpp" -o prog 2>compile_err.txt
      if [ ! -x prog ]; then
          echo "[$name] COMPILE FAILED"
          cat compile_err.txt
          rm -rf "$work"
          return
      fi
      # run, capture stdout (post-freopen this is usually empty) and any .out files
      ./prog > stdout.txt 2>stderr.txt
      rc=$?
      # combine stdout (if any) + all *.out files
      : > combined.txt
      if [ -s stdout.txt ]; then cat stdout.txt >> combined.txt; fi
      for f in "$work"/*.out; do
          [ -e "$f" ] || continue
          cat "$f" >> combined.txt
      done
      # normalize CRLF before comparing
      tr -d '\r' < combined.txt > combined_n.txt
      tr -d '\r' < "$d/answer.txt" > answer_n.txt
      if diff -q combined_n.txt answer_n.txt >/dev/null 2>&1; then
          echo "[$name] PASS (lines: $(wc -l < combined_n.txt))"
      else
          echo "[$name] MISMATCH (rc=$rc)"
          echo "--- combined head ---"; head -5 combined_n.txt
          echo "--- answer head ---"; head -5 answer_n.txt
          if [ -s stderr.txt ]; then echo "--- stderr ---"; cat stderr.txt; fi
      fi
    )
    rm -rf "$work"
}

for d in "$ROOT"/data/*/; do
    run_one "$d"
done

for d in "$ROOT"/corner_data/*.cpp; do
    # corner tests use src.hpp (reference) not map.hpp, skip for map.hpp testing
    echo "skip corner: $(basename "$d") (uses reference src.hpp)"
done
