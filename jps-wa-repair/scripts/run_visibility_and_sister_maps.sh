#!/bin/bash
# (vis) all sets with the visibility test, cell-closing and K = 1; (sis) the two sister maps with aisles one cell wide.
cd "$(dirname "$0")"; B=${BENCH:?set BENCH}; W=6/5,2,4,8; mkdir -p ../out; g++ -O3 -march=native -std=c++17 -o ../src/run ../src/run.cpp
for c in "vis.wh1 warehouse-10-20-10-2-2 1" "vis.wh2 warehouse-20-40-10-2-2 1" "sis.ws1 warehouse-10-20-10-2-1 0" "sis.ws2 warehouse-20-40-10-2-1 0"; do set -- $c; o=../out/$1.out; : > $o
 for k in random even; do for i in $(seq 1 25); do echo "# $k-$i" >> $o; ../src/run $B/maps/mapf/$2.map $B/scenarios/mapf/scen-$k/$2-$k-$i.scen 1 $W TP,IP 06 0 0 $3 >> $o; done; done; done
for c in dao da2 bg512 sc1 rooms random mazes; do o=../out/vis.$c.out; ev=20; [ $c = mazes ] && ev=50; : > $o
 for sc in $B/scenarios/$c/*.scen; do n=$(basename $sc .map.scen); [ -f $B/maps/$c/$n.map ] || continue; echo "# $n" >> $o; ../src/run $B/maps/$c/$n.map $sc $ev $W TP,IP 06 0 0 1 >> $o; done; done
