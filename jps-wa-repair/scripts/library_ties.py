#!/usr/bin/env python3
"""Repeats the runs in which a library and run.cpp agree in the outcome but not in the cost or the number of expansions, under all rules for
ties (src/library_ties.cpp). Needs the raw results in out/ and the variable BENCH.

usage: python3 library_ties.py"""
import os, subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
OUT, SRC = os.path.join(HERE, '..', 'out'), os.path.join(HERE, '..', 'src')
B, R2 = os.path.abspath(os.environ['BENCH']), 2 ** 0.5
W = {'6/5': '1.2', '2/1': '2', '4/1': '4', '8/1': '8'}


def rows(name):
    cur = ''
    for line in open(os.path.join(OUT, name)):
        f = line.split()
        if line[0] == '#':
            cur = f[1]
        else:
            yield cur, f


def differs(cost, expansions, f):
    return abs(cost - int(f[5]) - int(f[6]) * R2) > 1e-2 or expansions != int(f[10])


def repeat(name, lines):
    exe = os.path.join(SRC, 'library_ties')
    subprocess.run(['g++', '-O3', '-march=native', '-std=c++17', '-o', exe, exe + '.cpp'], check=True)
    print(name)
    print(subprocess.run([exe], input='\n'.join(lines) + '\n', capture_output=True, text=True, check=True).stdout)


# HOG2 on the maps of Dragon Age 2 (columns: file, instance, weight, found, cost, expansions)
H = {(cur, f[1], f[2]): (f[3], float(f[4]), int(f[5])) for cur, f in rows('hog2.da2.txt')}
L = []
for cur, f in rows('ip.da2.txt'):
    h = H[cur, f[0], W[f[2]]]
    if h[0] == f[4] == '1' and differs(h[1], h[2], f):
        L.append(f"{B}/maps/da2/{cur}.map {B}/scenarios/da2/{cur}.map.scen {f[0]} {f[2].replace('/', ' ')} IP 0 {h[1]} {h[2]}")
repeat('HOG2, maps of Dragon Age 2', L)

# warthog on the warehouse maps, with the visibility test; it does not count the expansion of t
L = []
for m, c in (('warehouse-10-20-10-2-2', 'wh1'), ('warehouse-20-40-10-2-2', 'wh2')):
    G = {}
    for v, a in (('IP', 'jpsP'), ('TP', 'jps')):
        for w in W:
            for line in open(os.path.join(OUT, f'warthog.{m}.{a}.w{W[w]}.txt')):
                f = line.split()
                G[f[0], f[1], v, w] = float(f[4]), int(f[2]) + 1
    for cur, f in rows(f'vis.{c}.out'):
        if f[3] == '0' and f[4] == '1':
            cost, ex = G[cur, f[0], f[1], f[2]]
            if differs(cost, ex, f):
                L.append(f"{B}/maps/mapf/{m}.map {B}/scenarios/mapf/scen-{cur.split('-')[0]}/{m}-{cur}.scen {f[0]} {f[2].replace('/', ' ')} {f[1]} 1 {cost} {ex}")
repeat('warthog, warehouse maps', L)
