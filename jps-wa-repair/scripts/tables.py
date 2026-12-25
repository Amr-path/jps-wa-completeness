#!/usr/bin/env python3
"""Computes the tables and most numbers of Section 7 and Appendix E from the raw results in out/.

usage: python3 tables.py [failures] [straight] [all_instances] [other_maps] [no_holes] [expansions] [cost] [hog2] [warthog]
  failures    Table 2, the late-arrival statistics and the share of runs whose bound is not confirmed by Theorem 5.4
  straight    failures on the warehouse maps with a free straight line from s to t (needs the variable BENCH)
  all_instances  cell-closing on all instances of the game maps, rooms, random maps and city maps
  other_maps  cell-closing on the 31 other maps of the multi-agent path finding benchmarks
  no_holes    results on the maps without holes, to which Corollary 5.8 applies
  expansions  total expansions of all searches relative to cell-closing and to the best repair, and largest numbers of expansions of a cell
  cost        Tables 3 and 5 (LaTeX), with 95% bootstrap intervals for the ratios of the running times
  hog2        run-by-run comparison of the version IP with the JPS class of HOG2 on the warehouse maps
  warthog     run-by-run comparison of both versions with the visibility test with the library warthog
"""
import collections, glob, os, sys

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'out')
SETS = ['dao', 'da2', 'bg512', 'sc1', 'rooms', 'random', 'mazes', 'wh1', 'wh2']
FIRST = SETS[:7]
WEIGHTS = ['6/5', '2/1', '4/1', '8/1']
MODES = {'0': 'cell', '1': 'state', '2': 'FLS', '4': 'K=0', '6': 'K=1'}
NAMES = {**MODES, '2K': 'K=2', 'inf': 'K=infinity'}
R2 = 2 ** 0.5


def load(label):
    """T[set, version, weight, mode] -> counter with n, none, above, exp, late, second, maxexp, maxratio"""
    T = collections.defaultdict(collections.Counter)
    for fn in glob.glob(os.path.join(OUT, label + '.*')):
        c = os.path.basename(fn).split('.')[1]
        for line in open(fn):
            f = line.split()
            if line[0] == '#' or f[7] == '-1':  # map header, or target unreachable
                continue
            u = T[c, f[1], f[2], f[3]]
            u['n'] += 1
            u['none'] += f[4] == '0'
            u['above'] += f[4] == '1' and f[9] == '0'
            u['exp'] += int(f[10])
            u['maxexp'] = max(u['maxexp'], int(f[13]))
            u['late'] += int(f[14]) > 0
            u['second'] += int(f[15]) > 0
            if f[4] == '1':
                r = (int(f[5]) + int(f[6]) * R2) / (int(f[7]) + int(f[8]) * R2)
                u['maxratio'] = max(u['maxratio'], r)
    return T


def fails(t):
    return t['none'] + t['above']


def failures():
    for label, name in (('can', 'canonical'), ('vis', 'visibility test'), ('bj', 'bound 8'), ('cc', 'corner cutting'), ('sis', 'sister maps')):
        T = load(label)
        groups = [('ws1', ['ws1']), ('ws2', ['ws2'])] if label == 'sis' else [('first group', FIRST), ('wh1', ['wh1']), ('wh2', ['wh2'])]
        for v in ('IP', 'TP'):
            for g, ss in groups:
                ss = [c for c in ss if (c, v, '2/1', '0') in T]
                if ss:
                    print(f"{name:16s} {v} {g:12s} n={sum(T[c, v, '2/1', '0']['n'] for c in ss):6d} failures at w=1.2,2,4,8:",
                          [sum(fails(T[c, v, w, '0']) for c in ss) for w in WEIGHTS], 'of which above the bound:',
                          [sum(T[c, v, w, '0']['above'] for c in ss) for w in WEIGHTS],
                          'largest ratio %.2f' % max(T[c, v, w, '0']['maxratio'] for c in ss for w in WEIGHTS),
                          'share of runs with late arrivals', [round(sum(T[c, v, w, '0']['late'] for c in ss) / sum(T[c, v, w, '0']['n'] for c in ss), 3) for w in WEIGHTS])
        if label == 'can':  # with K = 0 the second list is used exactly if the bound is not confirmed without it
            runs = {w: [T[c, v, w, '4'] for c in FIRST for v in ('IP', 'TP')] for w in WEIGHTS}
            print('first group: share of runs whose bound is not confirmed', {w: round(sum(t['second'] for t in r) / sum(t['n'] for t in r), 4) for w, r in runs.items()},
                  'all weights', round(sum(t['second'] for r in runs.values() for t in r) / sum(t['n'] for r in runs.values() for t in r), 4))
        rep = {k: t for k, t in T.items() if k[3] != '0'}
        print(f"{name:16s} runs of the repaired searches: {sum(t['n'] for t in rep.values())}, failures: {sum(fails(t) for t in rep.values())}, "
              f"largest number of expansions of a cell: { {MODES[m]: max(t['maxexp'] for k, t in rep.items() if k[3] == m) for m in sorted({k[3] for k in rep})} }")


def straight():
    bench = os.environ.get('BENCH')
    if not bench:
        return print('straight: set the variable BENCH')
    for m, c in (('warehouse-10-20-10-2-2', 'wh1'), ('warehouse-20-40-10-2-2', 'wh2')):
        grid = open(os.path.join(bench, 'maps', 'mapf', m + '.map')).read().split('\n')[4:]
        n, cur, inst = collections.Counter(), '', []
        for line in open(os.path.join(OUT, f'can.{c}.txt')):
            f = line.split()
            if line[0] == '#':
                name = os.path.join(bench, 'scenarios', 'mapf', 'scen-' + f[1].split('-')[0], f'{m}-{f[1]}.scen')
                inst = [list(map(int, l.split()[4:8])) for l in open(name).read().split('\n')[1:] if l]
            elif f[3] == '0' and f[4] == '0':
                x, y, u, v = inst[int(f[0])]
                cells = [(i, y) for i in range(min(x, u), max(x, u) + 1)] if y == v else [(x, j) for j in range(min(y, v), max(y, v) + 1)] if x == u else []
                n[f[1], f[2]] += bool(cells) and all(grid[j][i] in '.G' for i, j in cells)
        print(m, 'reported failures with a free straight line from s to t', dict(n))


def scan(files):
    """sums up the lines SUM of src/scan_failures.cpp (see the comment there) and prints the lines FAIL"""
    n, bad, late, maps, unreachable = collections.Counter(), collections.Counter(), collections.Counter(), set(), 0
    for fn in files:
        for line in open(os.path.join(OUT, fn)):
            f = line.split()
            if f[0] == 'FAIL':
                print(line.strip())
            elif f[0] == 'SUM':
                k = f[2], WEIGHTS[int(f[3])]
                n[k] += int(f[5])
                unreachable += int(f[7]) if k == ('IP', '8/1') else 0
                bad[k] += int(f[9]) + int(f[11])
                late[k] += int(f[13])
                maps.add(f[1])
    print(files, 'maps', len(maps), 'instances', set(n.values()), 'further ones with an unreachable target', unreachable,
          'failures', dict(bad), 'share of runs with late arrivals', {k: round(late[k] / n[k], 3) for k in n})


def all_instances():
    for c in ('dao', 'da2', 'bg512', 'sc1', 'rooms', 'random', 'cities'):
        scan([f'all.{c}.txt'])
    scan([f'all.{c}.txt' for c in ('dao', 'da2', 'bg512', 'sc1')])
    scan([f'all.{c}.txt' for c in ('dao', 'da2', 'bg512', 'sc1', 'rooms', 'random', 'cities')])


def other_maps():
    scan(['mapf_rest.txt'])


def no_holes():
    free = {tuple(l.split()[0][5:-4].split('/')) for l in open(os.path.join(OUT, 'holes_in_maps.txt')) if l.split()[1] == '0'}
    print('maps without holes', {c: sum(a == c for a, _ in free) for c in FIRST})
    for label in ('can', 'bj', 'vis'):
        n = late = other = 0
        for fn in glob.glob(os.path.join(OUT, label + '.*')):
            c, cur = os.path.basename(fn).split('.')[1], ''
            for line in open(fn):
                f = line.split()
                if line[0] == '#':
                    cur = f[1]
                elif (c, cur) in free and f[7] != '-1' and f[3] == '0':
                    n += 1
                    late += int(f[14]) > 0
                    other += f[4] == '0' or f[5:7] != f[7:9]
        print(label, 'runs of cell-closing', n, 'with late arrivals', late, 'without an optimal path', other)


def values_of_K():
    """total expansions E[set, version, weight][search] of cell-closing and of K = 1, 2 and infinity, from src/values_of_K.cpp"""
    E, X, n, bad = {}, {}, collections.Counter(), 0
    for line in open(os.path.join(OUT, 'values_of_K.txt')):
        f = line.split()
        k = f[0], f[2], WEIGHTS[int(f[3])]
        v = list(map(int, f[4:]))
        n[k] += v[0]
        E[k] = [a + b for a, b in zip(E.get(k, [0] * 4), v[1:5])]
        X[k] = [max(a, b) for a, b in zip(X.get(k, [0] * 4), v[5:9])]
        bad += sum(v[10:13])
    return E, X, n, bad


def expansions():
    T = load('can')
    E, X, n, bad = values_of_K()
    for (c, v, w), e in E.items():  # the two sets of runs must agree
        assert n[c, v, w] == T[c, v, w, '0']['n'] and e[0] == T[c, v, w, '0']['exp'] and e[1] == T[c, v, w, '6']['exp']
        T[c, v, w, '2K']['exp'], T[c, v, w, 'inf']['exp'] = e[2], e[3]
    for v in ('IP', 'TP'):
        for w in WEIGHTS:  # on the mazes there are no late arrivals, so K has no influence
            assert T['mazes', v, w, '0']['late'] == 0
            T['mazes', v, w, '2K']['exp'] = T['mazes', v, w, 'inf']['exp'] = T['mazes', v, w, '0']['exp']
    print('runs with K = 2 and K = infinity:', 2 * sum(n.values()), 'failures with K > 0:', bad,
          'largest number of expansions of a cell for K = 1, 2, infinity:', [max(x[i] for x in X.values()) for i in (1, 2, 3)])
    for v in ('IP', 'TP'):
        for g, ss in (('first group', FIRST), ('warehouses', ['wh1', 'wh2'])):
            for w in WEIGHTS:
                print(v, g, 'w=' + w, 'expansions relative to cell-closing, range over the sets:',
                      {NAMES[m]: tuple(round(f(T[c, v, w, m]['exp'] / T[c, v, w, '0']['exp'] for c in ss), 3) for f in (min, max)) for m in NAMES if m != '0'})
        print(v, 'largest ratio to the best repaired search:', {NAMES[m]: round(max(T[c, v, w, m]['exp'] / min(T[c, v, w, k]['exp'] for k in NAMES if k != '0') for c in SETS for w in WEIGHTS), 2) for m in NAMES if m != '0'})


def cost():
    # FLS was timed with two implementations of the lists (F lazy deletion, f indexed heaps); the faster one is reported.
    # The rows of WA* on the grid carry no version; they are divided by the times of cell-closing measured in the same rounds.
    import numpy as np
    rng = np.random.default_rng(1)
    T = load('can')
    E = values_of_K()[0]
    fmt = lambda x: f'{x:.1f}' if x < 99.95 else f'{x:,.0f}'.replace(',', r'\,')
    data = {}
    for c in SETS:
        D, unreachable, cur, ver = collections.defaultdict(dict), set(), '', ''
        for line in open(os.path.join(OUT, f'tim.{c}.out')):
            f = line.split()
            if line[0] == '#':
                cur = f[1]
                continue
            ver = f[1] if f[1] != '-' else ver
            if f[3] == 'g' and f[6] == '0':
                unreachable.add((cur, f[0]))
            D[ver, f[2], cur, f[0]][f[3]] = int(f[4])
        data[c] = {k: d for k, d in D.items() if k[2:] not in unreachable}
        print(c, 'instances', len({k[2:] for k in data[c]}), 'excluded because t is unreachable', len(unreachable))
    for v in ('IP', 'TP'):
        rows = []
        for c in SETS:
            for w in ('2/1', '8/1'):
                X = np.array([[d[a] for a in 'csFflkg'] for k, d in data[c].items() if k[:2] == (v, w)], float)
                t = X.sum(0)
                X = X[:, [0, 1, 2 if t[2] <= t[3] else 3, 4, 5, 6]]
                r = X.sum(0) / X[:, 0].sum()
                B = np.array([(lambda Y: Y.sum(0) / Y[:, 0].sum())(X[rng.integers(0, len(X), len(X))]) for _ in range(1000)])
                lo, hi = np.percentile(B, [2.5, 97.5], axis=0)
                rows.append(' & '.join([c, w[0]] + [fmt(T[c, v, w, m]['exp'] / T[c, v, w, m]['n']) for m in '01246'] +
                            [fmt((E[c, v, w][3] if c != 'mazes' else T[c, v, w, '0']['exp']) / T[c, v, w, '0']['n'])] + [f'{x:.2f}' for x in r[1:]]) + r' \\ % ' +
                            f'mean time of cell-closing {X[:, 0].mean() / 1000:.1f} us, FLS lazy {t[2] / t[0]:.2f} indexed {t[3] / t[0]:.2f}, intervals ' +
                            ' '.join(f'{a}[{l:.3f},{h:.3f}]' for a, l, h in zip(('state', 'FLS', 'K0', 'K1', 'WA*'), lo[1:], hi[1:])))
        print(v, '\n' + '\n'.join(rows))


def hog2():
    tot = dif = 0
    for m, c in (('warehouse-10-20-10-2-2', 'wh1'), ('warehouse-20-40-10-2-2', 'wh2')):
        H = {}
        for line in open(os.path.join(OUT, f'hog2.{m}.txt')):
            f, i, w, ok, cst, ex = line.split()
            H[int(f), int(i), w] = (ok, float(cst), int(ex))
        k = 0
        for line in open(os.path.join(OUT, f'can.{c}.txt')):
            f = line.split()
            if line[0] == '#':
                k += 1
            elif f[1] == 'IP' and f[3] == '0':
                h = H[k, int(f[0]), {'6/5': '1.2', '2/1': '2', '4/1': '4', '8/1': '8'}[f[2]]]
                tot += 1
                dif += h[0] != f[4] or h[2] != int(f[10]) or (f[4] == '1' and abs(h[1] - int(f[5]) - int(f[6]) * R2) > 1e-3)
    print('warehouse maps: runs compared', tot, 'with a different outcome, cost or number of expansions', dif)
    H, cur, tot, out, dif, failed = {}, '', 0, 0, 0, 0
    for line in open(os.path.join(OUT, 'hog2.da2.txt')):
        f = line.split()
        if line[0] == '#':
            cur = f[1]
        else:
            H[cur, f[1], f[2]] = f[3], float(f[4]), int(f[5])
    for line in open(os.path.join(OUT, 'ip.da2.txt')):
        f = line.split()
        if line[0] == '#':
            cur = f[1]
            continue
        h = H[cur, f[0], {'6/5': '1.2', '2/1': '2', '4/1': '4', '8/1': '8'}[f[2]]]
        tot += 1
        failed += h[0] == '0'
        out += h[0] != f[4]
        dif += h[0] == f[4] and (h[2] != int(f[10]) or (f[4] == '1' and abs(h[1] - int(f[5]) - int(f[6]) * R2) > 1e-3))
    print('Dragon Age 2: runs compared', tot, 'failures of HOG2', failed, 'different outcome', out,
          'same outcome but different cost or number of expansions', dif)


def warthog():
    # rows of the warthog files: scenario file, instance, expansions (without that of t), re-openings, cost (negative: no path), optimal cost
    n = outcome = other = 0
    for m, c in (('warehouse-10-20-10-2-2', 'wh1'), ('warehouse-20-40-10-2-2', 'wh2')):
        W = {}
        for v, a in (('IP', 'jpsP'), ('TP', 'jps')):
            for w, wq in (('1.2', '6/5'), ('2', '2/1'), ('4', '4/1'), ('8', '8/1')):
                for line in open(os.path.join(OUT, f'warthog.{m}.{a}.w{w}.txt')):
                    f = line.split()
                    W[f[0], int(f[1]), v, wq] = (float(f[4]), int(f[2]))
        cur = ''
        for line in open(os.path.join(OUT, f'vis.{c}.out')):
            f = line.split()
            if line[0] == '#':
                cur = f[1]
            elif f[3] == '0':
                h = W[cur, int(f[0]), f[1], f[2]]
                n += 1
                if (h[0] < 0) != (f[4] == '0'):
                    outcome += 1
                elif h[0] >= 0:
                    other += abs(h[0] - int(f[5]) - int(f[6]) * R2) > 1e-2 or h[1] != int(f[10]) - 1
    print('runs compared', n, 'different outcome', outcome, 'same outcome but different cost or number of expansions', other)


if __name__ == '__main__':
    for a in sys.argv[1:] or ['failures', 'straight', 'all_instances', 'other_maps', 'no_holes', 'expansions', 'cost', 'hog2', 'warthog']:
        globals()[a]()
