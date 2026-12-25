#!/bin/bash
# Paired running times on one core. First group: every 100th instance (mazes: every 500th); warehouse maps: every 10th instance.
cd "$(dirname "$0")"; B=${BENCH:?set BENCH}; W=2,8; mkdir -p ../out; g++ -O3 -march=native -std=c++17 -o ../src/timing ../src/timing.cpp; T="taskset -c 1 ../src/timing"
for c in wh1 wh2 bg512 da2 dao rooms sc1 random mazes; do o=../out/tim.$c.out; : > $o
 case $c in
 wh1|wh2) m=warehouse-10-20-10-2-2; [ $c = wh2 ] && m=warehouse-20-40-10-2-2
  for k in random even; do for i in $(seq 1 25); do echo "# $k-$i" >> $o; $T $B/maps/mapf/$m.map $B/scenarios/mapf/scen-$k/$m-$k-$i.scen 10 $W TP,IP csFflkg 5 >> $o; done; done;;
 *) ev=100; [ $c = mazes ] && ev=500
  for sc in $B/scenarios/$c/*.scen; do n=$(basename $sc .map.scen); [ -f $B/maps/$c/$n.map ] || continue; echo "# $n" >> $o; $T $B/maps/$c/$n.map $sc $ev $W TP,IP csFflkg 5 >> $o; done;;
 esac; done
