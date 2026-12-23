#!/bin/sh
# Test des Phasor-Ausgangs (Bianca). Ohne Rack-SDK, nur g++/clang++.
# Aufruf aus dem Plugin-Ordner:  sh tests/run_phasor_test.sh
# Die Engine-Datei wird wie in run_loop_tests.sh in einen Arbeitsordner
# kopiert, damit sie die Attrappe in rack_stub/ statt src/plugin.hpp findet.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
OUT=${TMPDIR:-/tmp}/sofonisba_phasor_test
mkdir -p "$OUT"
cp "$HERE/../src/Sofonisba.hpp" "$OUT/Marf248.hpp"
${CXX:-g++} -std=c++11 -O3 -Wall -Wextra -I"$OUT" -I"$HERE/rack_stub" -I"$HERE" \
	"$HERE/test_bianca_phasor.cpp" -o "$OUT/test_bianca_phasor"
"$OUT/test_bianca_phasor"
