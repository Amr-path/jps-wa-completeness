# Compares cell-closing in src/run.cpp with the independent implementation lit.py on random maps: outcome, cost and number of
# expansions for both versions, with bounded jumps and with corner cutting. Both programs prefer the larger g; they may differ
# only in runs in which a tie remains (equal priority, or equal cost from two directions), and these runs are counted.
# usage: python3 compare.py <seed> <number of maps>   (compiles src/run.cpp into a temporary directory)
import os, random, subprocess, sys, tempfile
from fractions import Fraction
from lit import Search, Grid

here = os.path.dirname(os.path.abspath(__file__))
random.seed(int(sys.argv[1]))
tmp = tempfile.mkdtemp()
exe = os.path.join(tmp, 'run')
subprocess.run(['g++', '-O2', '-std=c++17', '-o', exe, os.path.join(here, '..', 'src', 'run.cpp')], check=True)
W = {'6/5': Fraction(6, 5), '3/2': Fraction(3, 2), '2/1': Fraction(2), '8/1': Fraction(8)}
n = same = diff_ties = unexplained = failures = 0
for i in range(int(sys.argv[2])):
    w, h, p = random.randint(5, 18), random.randint(5, 18), random.choice([.1, .2, .3, .4])
    R = [''.join('#' if random.random() < p else '.' for _ in range(w)) for _ in range(h)]
    F = [(x, y) for y in range(h) for x in range(w) if R[y][x] == '.']
    P = [tuple(random.sample(F, 2)) for _ in range(6)]
    mp, sc = os.path.join(tmp, 'm.map'), os.path.join(tmp, 'm.map.scen')
    open(mp, 'w').write(f'type octile\nheight {h}\nwidth {w}\nmap\n' + '\n'.join(r.replace('#', '@') for r in R) + '\n')
    open(sc, 'w').write('version 1\n' + ''.join(f'0 m.map {w} {h} {a[0]} {a[1]} {b[0]} {b[1]} 0\n' for a, b in P))
    for bound, cc in ((0, 0), (3, 0), (0, 1)):
        out = subprocess.run([exe, mp, sc, '1', ','.join(W), 'TP,IP', '0', str(bound), str(cc)], capture_output=True, text=True, check=True).stdout
        for line in out.split('\n'):
            f = line.split()
            if not f:
                continue
            s, t = P[int(f[0])]
            ties = []
            cost, _, ex = Search(Grid(R, bool(cc)), s, t, W[f[2]], bound=bound or None, turning_nodes=f[1] == 'TP').run(None, ties)
            a = None if f[4] == '0' else (int(f[5]), int(f[6]))
            b = None if cost is None else (cost.a, cost.b)
            n += 1
            failures += a is None and f[7] != '-1'
            if a == b and int(f[10]) == ex:
                same += 1
            elif ties:
                diff_ties += 1
            else:
                unexplained += 1
                print('DIFFERENT WITHOUT A TIE', f, s, t, b, ex, R)
print(f'{n} runs compared, {same} identical, {diff_ties} different in runs with ties, {unexplained} different in runs without ties; '
      f'{failures} runs failed although the target is reachable')
