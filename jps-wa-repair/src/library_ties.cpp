// library_ties.cpp: repeats single runs of cell-closing under all rules for ties: among cells of equal value
// the one with the larger g, the smaller g, the older or the newer entry is expanded first, and among
// arrivals of equal cost at an open cell the first or the last one is kept. It is called by
// scripts/library_ties.py for the runs in which HOG2 or warthog differ from run.cpp in the cost or the number
// of expansions. stdin, one run per line: map, scenario file, instance, P, Q (weight P/Q), version TP/IP,
// visibility test 0/1, cost, expansions
#include "jps_wa.hpp"
#include <iostream>

static std::pair<double, long> cell_closing(const Map& m, const Inst& a, Tie tie, bool keep_last, bool vis) {
    JPSWA J(m, a.gx, a.gy);
    J.ensure();
    int A = m.W * m.H, s = m.id(a.sx, a.sy), t = m.id(a.gx, a.gy);
    std::vector<C> g(A, CINF);
    std::vector<uint8_t> dir(A, 8), closed(A, 0);
    Heap open;
    open.tie = tie;
    long seq = 0, n = 0;
    auto value = [&](int x, int y, C c) { return fval(c, oct(x - a.gx, y - a.gy), W2); };
    g[s] = {0, 0};
    open.push({value(a.sx, a.sy, g[s]), g[s], seq++, s, 8});
    while (!open.empty()) {
        Entry e = open.pop();
        if (closed[e.node] || !eq(e.g, g[e.node])) continue;
        closed[e.node] = 1;
        n++;
        if (e.node == t) return {dbl(e.g), n};
        int x = e.node % m.W, y = e.node / m.W, d = dir[e.node], ox[8], oy[8];
        int nd = J.dirs(x, y, d < 8 ? DX[d] : 0, d < 8 ? DY[d] : 0, ox, oy);
        auto arrive = [&](int jx, int jy, C c, int di) {
            int j = m.id(jx, jy);
            if (closed[j]) return;
            if (eq(c, g[j])) {
                if (keep_last) dir[j] = di;
                return;
            }
            if (!lt(c, g[j])) return;
            g[j] = c;
            dir[j] = di;
            open.push({value(jx, jy, c), c, seq++, j, di});
        };
        if (vis) {  // the test of the library warthog, see jps_wa.hpp
            int sx = (a.gx > x) - (a.gx < x), sy = (a.gy > y) - (a.gy < y), u = x, v = y;
            bool ok = false;
            for (int i = 0; i < nd; i++) ok = ok || (ox[i] == sx && oy[i] == sy);
            C c = e.g;
            int last = dirIndex(sx, sy);
            while (ok && (u != a.gx || v != a.gy)) {
                int mx = u == a.gx ? 0 : sx, my = v == a.gy ? 0 : sy;
                ok = m.legal(u, v, mx, my);
                u += mx;
                v += my;
                if (mx && my) c.b++;
                else c.a++;
                last = dirIndex(mx, my);
            }
            if (ok) {
                arrive(a.gx, a.gy, c, last);
                continue;
            }
        }
        for (int i = 0; i < nd; i++) J.scan(x, y, ox[i], oy[i], e.g, arrive);
    }
    return {-1, n};
}

int main() {
    std::string mf, sf, ver, lastm;
    int i, p, q, vis, runs = 0, ok = 0, plain = 0;
    double cost;
    long ex;
    Map m;
    const char* NAME[4] = {"larger g", "smaller g", "older entry", "newer entry"};
    while (std::cin >> mf >> sf >> i >> p >> q >> ver >> vis >> cost >> ex) {
        if (mf != lastm && !load_map(mf, m)) return 1;
        lastm = mf;
        std::vector<Inst> in;
        std::string mn;
        if (!load_scen(sf, in, mn)) return 1;
        IP = ver == "IP";
        W2 = p;
        QQ = q;
        std::string hits;
        bool first = false;
        for (int k = 0; k < 8; k++) {
            auto r = cell_closing(m, in[i], (Tie)(k % 4), k >= 4, vis);
            if (std::fabs(r.first - cost) < 1e-2 && r.second == ex) {
                hits += std::string(hits.empty() ? "" : "; ") + NAME[k % 4] +
                        (k >= 4 ? ", last arrival kept" : "");
                first = first || k < 4;
            }
        }
        runs++;
        ok += !hits.empty();
        plain += first;
        printf("%s %d w=%d/%d %s cost %.4f expansions %ld: %s\n", sf.c_str(), i, p, q, ver.c_str(), cost, ex,
               hits.empty() ? "NOT REPRODUCED" : hits.c_str());
    }
    printf(
        "%d runs, reproduced under one of the rules %d, of which with the first of several equal arrivals "
        "%d\n",
        runs, ok, plain);
}
