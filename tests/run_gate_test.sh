#!/bin/sh
# Test der Gate-Laenge (Bianca). Ohne Rack-SDK, nur g++/clang++.
# Aufruf aus dem Plugin-Ordner:  sh tests/run_gate_test.sh
# Die Engine-Datei wird wie in run_loop_tests.sh in einen Arbeitsordner
# kopiert, damit sie die Attrappe in rack_stub/ statt src/plugin.hpp findet.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${TMPDIR:-/tmp}/sofonisba_gate_test
mkdir -p "$OUT"
cp "$HERE/../src/Sofonisba.hpp" "$OUT/Marf248.hpp"
${CXX:-g++} -std=c++11 -O3 -Wall -Wextra -I"$OUT" -I"$HERE/rack_stub" -I"$HERE" \
	"$HERE/test_bianca_gate.cpp" -o "$OUT/test_bianca_gate"
"$OUT/test_bianca_gate"
