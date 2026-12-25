#!/bin/bash
# Outcomes and expansions of all searches. usage: run_counts.sh <label> "<sets>" [bound] [corner cutting 0/1]
#   canonical JPS:   run_counts.sh can "dao da2 bg512 sc1 rooms random mazes wh1 wh2"
#   bounded jumps:   run_counts.sh bj "dao da2 bg512 sc1 rooms random mazes wh1 wh2" 8 0
#   corner cutting:  run_counts.sh cc "dao da2 bg512 sc1 rooms random mazes wh1 wh2" 0 1
# MODES selects the searches (default 01246, see src/run.cpp). The published runs with bounded jumps on wh2 and mazes and with corner
# cutting on mazes used MODES=06 (cell-closing and K = 1).
# BENCH must point to a copy of the Moving AI benchmarks with the folders maps/ and scenarios/.
cd "$(dirname "$0")"; B=${BENCH:?set BENCH}; l=$1; W=6/5,2,4,8; M=${MODES:-01246}; mkdir -p ../out; g++ -O3 -march=native -std=c++17 -o ../src/run ../src/run.cpp
for c in $2; do o=../out/$l.$c.txt; : > $o
 case $c in
 wh1|wh2) m=warehouse-10-20-10-2-2; [ $c = wh2 ] && m=warehouse-20-40-10-2-2
  for k in random even; do for i in $(seq 1 25); do echo "# $k-$i" >> $o; ../src/run $B/maps/mapf/$m.map $B/scenarios/mapf/scen-$k/$m-$k-$i.scen 1 $W TP,IP $M $3 $4 >> $o; done; done;;
 *) ev=20; [ $c = mazes ] && ev=50
  for sc in $B/scenarios/$c/*.scen; do n=$(basename $sc .map.scen); [ -f $B/maps/$c/$n.map ] || continue; echo "# $n" >> $o; ../src/run $B/maps/$c/$n.map $sc $ev $W TP,IP $M $3 $4 >> $o; done;;
 esac; done
