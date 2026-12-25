// no_holes.cpp: test of Corollary 5.8. On random grids without holes every cell must be reached by at most one
// JPS path from s, at its optimal cost, for TP and IP, with and without a bound on the jumps, without (cc =
// 0) and with (cc = 1) corner cutting. All scans that can follow one another from s are run, not only those
// of one search. The program prints every violation. usage: no_holes <seed> <number of grids> <largest side -
// 2> <cc 0/1>
#include "jps_wa.hpp"
#include <random>
static std::mt19937 rng;
static const int NX[8] = {0, 1, 1, 1, 0, -1, -1, -1}, NY[8] = {-1, -1, 0, 1, 1, 1, 0, -1};

// true if the blocked cell (x,y) can be freed so that the free space stays connected and without holes.
// cc = 0: free cells are connected through edges and blocked cells through edges or corners; cc = 1: the
// other way round.
static bool can_free(const Map& m, int x, int y, bool cc) {
    bool in_part[8];
    for (int i = 0; i < 8; i++)
        in_part[i] = m.fr(x + NX[i], y + NY[i]) != cc;  // cc = 0: free neighbours, cc = 1: blocked ones
    int st = -1;
    for (int i = 0; i < 8; i++)
        if (!in_part[i]) st = i;
    if (st < 0) return false;  // cc = 0: (x,y) is a hole of one cell; cc = 1: (x,y) has no free neighbour
    int parts = 0;
    bool in = false, edge = false;
    for (int k = 1; k <= 8; k++) {
        int i = (st + k) % 8;
        if (in_part[i]) {
            if (!in) {
                in = true;
                edge = false;
            }
            if (i % 2 == 0) edge = true;
        } else {
            if (in && edge) parts++;
            in = false;
        }
    }
    return parts == 1;  // exactly one run of the ring of neighbours that contains an edge neighbour
}

// grows a random free region from one cell
static Map random_grid(int S, bool cc, int& nfree) {
    Map m;
    m.W = 3 + rng() % S;
    m.H = 3 + rng() % S;
    int A = m.W * m.H;
    m.pass.assign(A, 0);
    int a0 = rng() % A;
    m.pass[a0] = 1;
    int bias = rng() % 5, target = A * (15 + rng() % 80) / 100, tries = 0;  // bias > 0: fewer narrow passages
    nfree = 1;
    std::vector<int> border;
    auto add_neighbours = [&](int n) {
        for (int i = 0; i < 8; i += cc ? 1 : 2) {
            int x = n % m.W + NX[i], y = n / m.W + NY[i];
            if (m.in(x, y) && !m.pass[m.id(x, y)]) border.push_back(m.id(x, y));
        }
    };
    add_neighbours(a0);
    while (nfree < target && !border.empty() && tries < 40 * A) {
        tries++;
        int i = rng() % border.size(), n = border[i];
        if (m.pass[n]) {
            border[i] = border.back();
            border.pop_back();
            continue;
        }
        int x = n % m.W, y = n / m.W;
        int n4 = m.fr(x + 1, y) + m.fr(x - 1, y) + m.fr(x, y + 1) + m.fr(x, y - 1);
        if (bias && n4 <= 1 && rng() % (bias * 8)) continue;
        if (!can_free(m, x, y, cc)) continue;
        m.pass[n] = 1;
        nfree++;
        add_neighbours(n);
    }
    return m;
}

// optimal costs from s
static std::vector<C> distances(const Map& m, int s) {
    std::vector<C> d(m.W * m.H, CINF);
    Heap h;
    h.tie = FIFO;
    long seq = 0;
    d[s] = {0, 0};
    h.push({d[s], d[s], seq++, s, 0});
    while (!h.empty()) {
        Entry e = h.pop();
        if (!eq(e.g, d[e.node])) continue;
        int x = e.node % m.W, y = e.node / m.W;
        for (int k = 0; k < 8; k++)
            if (m.legal(x, y, DX[k], DY[k])) {
                C g = e.g;
                if (DX[k] && DY[k]) g.b++;
                else g.a++;
                int n = m.id(x + DX[k], y + DY[k]);
                if (lt(g, d[n])) {
                    d[n] = g;
                    h.push({g, g, seq++, n, 0});
                }
            }
    }
    return d;
}

int main(int c, char** v) {
    if (c < 5) return 1;
    rng.seed(atoi(v[1]));
    int N = atoi(v[2]), S = atoi(v[3]);
    bool cc = atoi(v[4]);
    CC = cc;
    long arrivals = 0, twice = 0, notopt = 0, runs = 0, blocks = 0, cells = 0;
    for (int it = 0; it < N; it++) {
        int nfree;
        Map m = random_grid(S, cc, nfree);
        int A = m.W * m.H;
        cells += nfree;
        for (int y = 0; y + 1 < m.H; y++)
            for (int x = 0; x + 1 < m.W; x++)
                blocks += m.fr(x, y) && m.fr(x + 1, y) && m.fr(x, y + 1) && m.fr(x + 1, y + 1);
        JPSWA J(m, -5, -5);
        J.ensure();
        for (int q = 0; q < 3; q++) {  // q = 0: without a target, q > 0: with a random target
            int s, t = -1;
            do s = rng() % A;
            while (!m.pass[s]);
            J.gx = J.gy = -5;
            if (q) {
                do t = rng() % A;
                while (!m.pass[t]);
                if (t == s) continue;
                J.gx = t % m.W;
                J.gy = t / m.W;
            }
            std::vector<C> d = distances(m, s);
            for (int var = 0; var < 4; var++) {
                IP = var & 1;
                BOUND = var >= 2 ? 1 + rng() % 7 : 0;
                std::vector<uint8_t> count(A, 0);
                std::vector<std::pair<int, C>> todo;  // cell * 9 + direction of arrival, cost
                todo.push_back({s * 9 + 8, C{0, 0}});
                count[s] = 1;
                runs++;
                bool bad = false;
                while (!todo.empty() && !bad) {
                    auto [k, g] = todo.back();
                    todo.pop_back();
                    int n = k / 9, dir = k % 9;
                    if (n == t) continue;
                    int ox[8], oy[8];
                    int nd = J.dirs(n % m.W, n / m.W, dir < 8 ? DX[dir] : 0, dir < 8 ? DY[dir] : 0, ox, oy);
                    for (int i = 0; i < nd && !bad; i++)
                        J.scan(n % m.W, n / m.W, ox[i], oy[i], g, [&](int jx, int jy, C jg, int di) {
                            if (bad) return;
                            arrivals++;
                            int jn = m.id(jx, jy);
                            bool no = !eq(jg, d[jn]), tw = count[jn]++;
                            notopt += no;
                            twice += tw;
                            if (no || tw) {
                                bad = true;
                                printf("%s %s bound %d cc %d s=%d,%d t=%d,%d at %d,%d\n",
                                       tw ? "REACHED TWICE" : "NOT OPTIMAL", IP ? "IP" : "TP", BOUND, cc,
                                       s % m.W, s / m.W, t < 0 ? -1 : t % m.W, t < 0 ? -1 : t / m.W, jx, jy);
                                for (int yy = 0; yy < m.H; yy++) {
                                    for (int xx = 0; xx < m.W; xx++)
                                        putchar(m.pass[m.id(xx, yy)] ? '.' : '#');
                                    putchar('\n');
                                }
                                return;
                            }
                            todo.push_back({jn * 9 + di, jg});
                        });
                }
            }
            BOUND = 0;
        }
    }
    printf(
        "cc %d seed %s: %d grids without holes (sides up to %d, mean %.0f free cells, %.0f free 2x2 blocks), "
        "%ld runs, %ld arrivals, "
        "cells reached twice %ld, not optimal %ld\n",
        cc, v[1], N, S + 2, (double)cells / N, (double)blocks / N, runs, arrivals, twice, notopt);
}
