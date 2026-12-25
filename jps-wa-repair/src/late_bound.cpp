// late_bound.cpp: checks the inequalities in the proof of Proposition 5.5 for late arrivals of cell-closing on
// random maps. For every late arrival (cost g', closed cost g(y)):  g(y) <= w g'  and  g(y)^2 - g'^2 >= 1.
// For every late arrival at a relevant cell y with g' = dist(s,y), if C* is the octile distance from s to t:
//   g(y) - g' >= 2 - sqrt(2).
// usage: late_bound <seed> <number of maps>
#include <cstdio>
struct C;
static void hook(int, C, C);
#define LATE_HOOK hook
#include "jps_wa.hpp"
#include <random>
static long cnt = 0, bad = 0, rel = 0;
static std::vector<C> ds, dt;
static C best;
static bool octile;
static void hook(int y, C gn, C gy) {
    cnt++;
    if (cmp({QQ * gy.a, QQ * gy.b}, {W2 * gn.a, W2 * gn.b}) > 0) bad++;
    if (dbl(gy) * dbl(gy) - dbl(gn) * dbl(gn) < 1 - 1e-9) bad++;
    if (octile && eq(gn, ds[y]) && eq({ds[y].a + dt[y].a, ds[y].b + dt[y].b}, best)) {
        rel++;
        if (cmp({gy.a - gn.a, gy.b - gn.b}, {2, -1}) < 0) bad++;
    }
}
static std::vector<C> distances(const Map& m, int s) {  // least costs from s in the grid graph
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
                C c = e.g;
                if (DX[k] && DY[k]) c.b++;
                else c.a++;
                int n = m.id(x + DX[k], y + DY[k]);
                if (lt(c, d[n])) {
                    d[n] = c;
                    h.push({c, c, seq++, n, 0});
                }
            }
    }
    return d;
}
int main(int c, char** v) {
    if (c < 3) return 1;
    std::mt19937 r(atoi(v[1]));
    static const int WS[7][2] = {{1001, 1000}, {101, 100}, {21, 20}, {11, 10}, {6, 5}, {2, 1}, {8, 1}};
    long runs = 0, oct_runs = 0;
    for (int it = 0; it < atoi(v[2]); it++) {
        Map m;
        bool gl = it % 2;  // every second map is a grid G_L with up to six changed cells
        if (gl) {
            static const char* CORE[9] = {".FFFFF..", ".FF.FFF.", ".FFFFFFF", ".FFFFFFF", ".FF.FF.F",
                                          "FFFFFFFF", "FFFFFFFF", "FFF.FFF.", ".FFFFF.."};
            int L = 6 + r() % 60;
            m.W = L + 8;
            m.H = 9;
            m.pass.assign(m.W * m.H, 0);
            for (int x = 0; x < L; x++)
                m.pass[m.id(x, 5)] = m.pass[m.id(x, 6)] = 1;
            m.pass[m.id(2, 4)] = 1;
            for (int y = 0; y < 9; y++)
                for (int x = 0; x < 8; x++)
                    m.pass[m.id(L + x, y)] = CORE[y][x] == 'F';
            for (int k = r() % 7; k > 0; k--)
                m.pass[r() % (m.W * m.H)] ^= 1;
        } else {
            m.W = 10 + r() % 90;
            m.H = 10 + r() % 90;
            double p = 0.05 + (r() % 40) / 100.0;
            m.pass.assign(m.W * m.H, 0);
            for (auto& z : m.pass)
                z = (r() % 1000) >= p * 1000;
        }
        JPSWA J(m, 0, 0);
        for (int q = 0; q < 4; q++) {
            int s = r() % (m.W * m.H), t = r() % (m.W * m.H);
            if (gl) {  // the start and, in half of the cases, the target of Theorem 4.1
                s = m.id(0, 5 + r() % 2);
                t = r() % 2 ? m.id(m.W - 5, 5) : m.id(m.W - 8 + r() % 8, r() % 9);
            } else if (q % 2) {  // often a target in the same row
                t = m.id(std::min<int>(m.W - 1, s % m.W + r() % m.W), s / m.W);
            }
            if (s == t || !m.pass[s] || !m.pass[t]) continue;
            ds = distances(m, s);
            dt = distances(m, t);
            best = ds[t];
            if (isinf(best)) continue;
            octile = eq(best, oct(s % m.W - t % m.W, s / m.W - t / m.W));
            for (auto& w : WS)
                for (int ip = 0; ip < 2; ip++) {
                    IP = ip;
                    W2 = w[0];
                    QQ = w[1];
                    J.gx = t % m.W;
                    J.gy = t / m.W;
                    J.search(s % m.W, s / m.W, (Tie)(r() % 4), 0);
                    runs++;
                    oct_runs += octile;
                }
        }
    }
    printf(
        "%ld runs, %ld of them with octile C*; late arrivals %ld, optimal ones at relevant cells of octile "
        "instances %ld, violations %ld\n",
        runs, oct_runs, cnt, rel, bad);
}
