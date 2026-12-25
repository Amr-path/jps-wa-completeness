#!/bin/bash
# Cell-closing on all instances of the 31 other maps of the multi-agent path finding benchmarks. Writes out/mapf_rest.txt.
cd "$(dirname "$0")"; B=${BENCH:?set BENCH}; mkdir -p ../out; g++ -O3 -march=native -std=c++17 -o ../src/scan_failures ../src/scan_failures.cpp
o=$PWD/../out/mapf_rest.txt; p=$PWD/../src/scan_failures; : > $o; cd "$B" || exit 1
for f in maps/mapf/*.map; do m=$(basename $f .map); case $m in warehouse-*-2-2) continue;; esac
 for k in random even; do for i in $(seq 1 25); do s=scenarios/mapf/scen-$k/$m-$k-$i.scen; [ -f $s ] && $p $f $s 1 >> $o; done; done; done
