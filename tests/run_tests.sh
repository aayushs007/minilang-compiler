#!/usr/bin/env bash
# Basic regression test runner for MiniLang.
# Builds the interpreter, runs each example, and diffs against expected output.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

echo "Building minilang..."
g++ -std=c++17 -O2 -Wall -Wextra -o minilang src/main.cpp

pass=0
fail=0

check() {
    local script="$1"
    local expected="$2"
    local actual
    actual="$(./minilang "$script")"
    if [ "$actual" == "$expected" ]; then
        echo "PASS: $script"
        pass=$((pass+1))
    else
        echo "FAIL: $script"
        echo "  expected: $(echo "$expected" | tr '\n' ',')"
        echo "  actual:   $(echo "$actual" | tr '\n' ',')"
        fail=$((fail+1))
    fi
}

check "examples/fib.mini" "55"
check "examples/prime.mini" "$(printf '2\n3\n5\n7\n11\n13\n17\n19\n23\n29')"
check "examples/ifelse.mini" "2"

echo ""
echo "Results: $pass passed, $fail failed"
if [ "$fail" -ne 0 ]; then
    exit 1
fi
