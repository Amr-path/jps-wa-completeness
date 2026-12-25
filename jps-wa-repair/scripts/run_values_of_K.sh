#!/bin/bash
# Expansions of cell-closing and of Algorithm 1 with K = 1, 2 and infinity on the instances of run_counts.sh, without the mazes,
# where no late arrivals occur. Writes out/values_of_K.txt, whose rows start with the name of the set.
cd "$(dirname "$0")"; B=${BENCH:?set BENCH}; mkdir -p ../out; g++ -O3 -march=native -std=c++17 -o ../src/values_of_K ../src/values_of_K.cpp
o=$PWD/../out/values_of_K.txt; p=$PWD/../src/values_of_K; : > $o; cd "$B" || exit 1
for c in bg512 da2 rooms dao wh1 wh2 random sc1; do case $c in
 wh1|wh2) m=warehouse-10-20-10-2-2; [ $c = wh2 ] && m=warehouse-20-40-10-2-2
  for k in random even; do for i in $(seq 1 25); do $p maps/mapf/$m.map scenarios/mapf/scen-$k/$m-$k-$i.scen 1 | sed "s/^/$c /" >> $o; done; done;;
 *) for s in scenarios/$c/*.scen; do n=$(basename $s .map.scen); [ -f maps/$c/$n.map ] && $p maps/$c/$n.map $s 20 | sed "s/^/$c /" >> $o; done;;
 esac; done
