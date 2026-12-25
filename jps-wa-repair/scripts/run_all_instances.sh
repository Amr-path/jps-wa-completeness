#!/bin/bash
# Cell-closing on all instances of the scenario files of the given sets (default: all sets of the first group except the mazes, to which
# Corollary 5.8 applies, and the city maps). Writes out/all.<set>.txt.
cd "$(dirname "$0")"; B=${BENCH:?set BENCH}; mkdir -p ../out; g++ -O3 -march=native -std=c++17 -o ../src/scan_failures ../src/scan_failures.cpp
p=$PWD/../src/scan_failures; d=$PWD/../out; cd "$B" || exit 1
for c in ${1:-dao da2 bg512 sc1 rooms random cities}; do : > $d/all.$c.txt.tmp
 for s in scenarios/$c/*.scen; do n=$(basename $s .map.scen); [ -f maps/$c/$n.map ] && $p maps/$c/$n.map $s 1 >> $d/all.$c.txt.tmp; done; mv $d/all.$c.txt.tmp $d/all.$c.txt; done
