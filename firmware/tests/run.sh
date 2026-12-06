#!/bin/bash
# Build and run the host unit tests (scoring rules, BLE state encoding).
set -e
FW="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$FW/build/tests"
mkdir -p "$OUT"
# Use sanitizers when the host has them (Fedora: libasan, libubsan).
SAN=""
if echo 'int main(){}' | g++ -x c++ -fsanitize=address,undefined -o "$OUT/san-check" - 2>/dev/null; then
  SAN="-fsanitize=address,undefined"
fi
g++ -std=c++17 -O1 -Wall -Wextra -Werror $SAN \
    -I"$FW/src" \
    "$FW/tests/test_match.cpp" "$FW/src/match.cpp" "$FW/src/protocol.cpp" \
    -o "$OUT/test_match"
"$OUT/test_match"
