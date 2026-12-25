// jps_wa.hpp: Jump Point Search under Weighted A* without re-expansions, in exact arithmetic.
//
// A cost is a pair of integers (a, b) that stands for a + b*sqrt(2). The weight is the rational number W2/QQ,
// and priorities are stored multiplied by QQ, so that all comparisons are exact.
//
// Global options
//   IP     false: version TP (a diagonal scan ends at the first turning point, which is a node of the search)
//          true:  version IP (intermediate pruning: the scan returns what its straight scans find and
//                 goes on)
//   BOUND  b > 0: every scan ends after b steps (bounded JPS)
//   CC     true: corners may be cut (a diagonal move is legal if its target is free)
//   VIS    true: visibility test as in the warthog library (if t is reachable from the expanded cell by
//          diagonal and then straight moves that start in a successor direction, only t is generated)
//   KRE    the parameter K of Algorithm 1
//
// JPSWA::search(sx, sy, tie, mode), target in the fields gx, gy
//   mode 0  cell-closing (canonical JPS under WA* without re-expansions)
//   mode 1  state-closing (pairs of a cell and an arrival direction are closed)
//   mode 2  focal-list search (FLS) of Carlson, Harabor and Stuckey (SoCS 2024), with lazy deletion
//   mode 3  as mode 4 with K = 0, but the second list is tested before every expansion
//   mode 4  Algorithm 1 of the paper with K = KRE
//   mode 5  not used in the paper (every pair of a cell and a scan direction is executed at most once)
// JPSWA::fls_indexed  FLS with indexed heaps, line by line after the published pseudocode
// wastar_grid         WA* without re-expansions on the grid graph
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <sstream>
#include <limits>
#include <cstdint>
#include <unordered_map>

#ifndef EXP_COUNT  // type of the counters of expansions; values_of_K.cpp uses a larger one, since K = infinity has no limit
#define EXP_COUNT uint8_t
#endif
static const double SQ2 = std::sqrt(2.0);
static const double INF = std::numeric_limits<double>::infinity();
typedef long long ll;
struct C {
    ll a, b;
};
static const ll BIG = (ll)1 << 50;
static inline int sgn(ll a, ll b) {  // sign of a + b sqrt2
    // For |a|, |b| < 2^20 a nonzero |a + b sqrt2| is at least 1/(|a| + |b| sqrt2) > 3e-7, far above the
    // rounding error, so the double decides exactly.
    if (a < (1 << 20) && a > -(1 << 20) && b < (1 << 20) && b > -(1 << 20)) {
        double v = (double)a + (double)b * SQ2;
        return (v > 1e-7) - (v < -1e-7);
    }
    if (a >= 0 && b >= 0) return (a || b) ? 1 : 0;
    if (a <= 0 && b <= 0) return -1;
    __int128 s = (__int128)a * a - (__int128)2 * b * b;  // nonzero since sqrt2 irrational
    return a > 0 ? (s > 0 ? 1 : -1) : (s > 0 ? -1 : 1);
}
static inline int cmp(C x, C y) {
    return sgn(x.a - y.a, x.b - y.b);
}
static inline bool isinf(C x) {
    return x.a >= BIG;
}
static const C CINF = {BIG, 0};
static inline double dbl(C x) {
    return isinf(x) ? INF : x.a + x.b * SQ2;
}
static inline C oct(int dx, int dy) {
    dx = std::abs(dx);
    dy = std::abs(dy);
    int mn = std::min(dx, dy), mx = std::max(dx, dy);
    return {mx - mn, mn};
}
static int W2 = 2;  // P (numerator of w)
static int QQ = 2;  // Q (denominator of w)
static bool CC = false, IP = false, COUNT = true;
static int BOUND = 0;
static bool VIS = false;
static int KRE = 0;
static inline C fval(C g, C h, int w2) {
    return {QQ * g.a + w2 * h.a, QQ * g.b + w2 * h.b};
}
struct Map {
    int W = 0, H = 0;
    std::vector<uint8_t> pass;
    inline int id(int x, int y) const { return y * W + x; }
    inline bool in(int x, int y) const { return x >= 0 && y >= 0 && x < W && y < H; }
    inline bool fr(int x, int y) const { return in(x, y) && pass[id(x, y)]; }
    inline bool legal(int x, int y, int dx, int dy) const {
        if (!fr(x + dx, y + dy)) return false;
        if (dx && dy) return CC || (fr(x + dx, y) && fr(x, y + dy));
        return true;
    }
};
static bool load_map(const std::string& fn, Map& m) {
    std::ifstream f(fn);
    if (!f) return false;
    std::string tok;
    f >> tok;
    f >> tok;
    f >> tok >> m.H;
    f >> tok >> m.W;
    f >> tok;
    m.pass.assign(m.W * m.H, 0);
    for (int y = 0; y < m.H; y++) {
        std::string line;
        do {
            std::getline(f, line);
            if (!line.empty() && line.back() == '\r') line.pop_back();
        } while (line.empty() && f);
        for (int x = 0; x < m.W && x < (int)line.size(); x++)
            m.pass[m.id(x, y)] = (line[x] == '.' || line[x] == 'G');
    }
    return true;
}
struct Inst {
    int sx, sy, gx, gy;
    double opt;
};
static bool load_scen(const std::string& fn, std::vector<Inst>& v, std::string& mapname) {
    std::ifstream f(fn);
    if (!f) return false;
    std::string line;
    std::getline(f, line);
    while (std::getline(f, line)) {
        if (line.empty()) continue;
        std::istringstream ss(line);
        int b, w, h;
        Inst in;
        std::string mn;
        ss >> b >> mn >> w >> h >> in.sx >> in.sy >> in.gx >> in.gy >> in.opt;
        mapname = mn;
        v.push_back(in);
    }
    return true;
}

enum Tie { HIG, LOG, FIFO, LIFO };
struct Entry {
    C f, g;
    long seq;
    int node;
    int dir;
};
struct Heap {
    std::vector<Entry> h;
    Tie tie;
    bool before(const Entry& a, const Entry& b) const {
        int c = cmp(a.f, b.f);
        if (c) return c < 0;
        switch (tie) {
            case HIG:
                return cmp(a.g, b.g) > 0;
            case LOG:
                return cmp(a.g, b.g) < 0;
            case FIFO:
                return a.seq < b.seq;
            default:
                return a.seq > b.seq;
        }
    }
    void push(Entry e) {
        h.push_back(e);
        size_t i = h.size() - 1;
        while (i) {
            size_t p = (i - 1) / 2;
            if (before(h[i], h[p])) {
                std::swap(h[i], h[p]);
                i = p;
            } else break;
        }
    }
    Entry pop() {
        Entry e = h[0];
        h[0] = h.back();
        h.pop_back();
        size_t i = 0, n = h.size();
        while (true) {
            size_t l = 2 * i + 1, r = l + 1, b = i;
            if (l < n && before(h[l], h[b])) b = l;
            if (r < n && before(h[r], h[b])) b = r;
            if (b == i) break;
            std::swap(h[i], h[b]);
            i = b;
        }
        return e;
    }
    bool empty() const { return h.empty(); }
    const Entry& top() const { return h[0]; }
};
// indexed binary heap: one entry per node, with decrease-key and removal, as in the pseudocode of the
// focal-list search
struct IHeap {
    std::vector<Entry> h;
    std::vector<int> pos;
    Tie tie;
    bool before(const Entry& a, const Entry& b) const {
        int c = cmp(a.f, b.f);
        if (c) return c < 0;
        switch (tie) {
            case HIG:
                return cmp(a.g, b.g) > 0;
            case LOG:
                return cmp(a.g, b.g) < 0;
            case FIFO:
                return a.seq < b.seq;
            default:
                return a.seq > b.seq;
        }
    }
    void put(size_t i, const Entry& e) {
        h[i] = e;
        pos[e.node] = (int)i;
    }
    void up(size_t i) {
        Entry e = h[i];
        while (i) {
            size_t p = (i - 1) / 2;
            if (!before(e, h[p])) break;
            put(i, h[p]);
            i = p;
        }
        put(i, e);
    }
    void down(size_t i) {
        Entry e = h[i];
        size_t n = h.size();
        while (true) {
            size_t l = 2 * i + 1;
            if (l >= n) break;
            if (l + 1 < n && before(h[l + 1], h[l])) l++;
            if (!before(h[l], e)) break;
            put(i, h[l]);
            i = l;
        }
        put(i, e);
    }
    void push(const Entry& e) {
        int p = pos[e.node];
        if (p >= 0) {
            h[p] = e;
            up(p);
        } else {
            h.push_back(e);
            pos[e.node] = (int)h.size() - 1;
            up(h.size() - 1);
        }
    }
    void removeAt(size_t i) {
        pos[h[i].node] = -1;
        Entry e = h.back();
        h.pop_back();
        if (i < h.size()) {
            put(i, e);
            if (i && before(h[i], h[(i - 1) / 2])) up(i);
            else down(i);
        }
    }
    Entry pop() {
        Entry e = h[0];
        removeAt(0);
        return e;
    }
    void remove(int node) {
        if (pos[node] >= 0) removeAt(pos[node]);
    }
    void init(size_t n, Tie t) {
        if (pos.size() != n) pos.assign(n, -1);
        for (auto& e : h)
            pos[e.node] = -1;
        h.clear();
        tie = t;
    }
    bool empty() const { return h.empty(); }
    const Entry& top() const { return h[0]; }
};
static inline bool eq(C x, C y) {
    return x.a == y.a && x.b == y.b;
}
static inline bool lt(C x, C y) {
    return cmp(x, y) < 0;
}
struct Stats {
    C cost = CINF;
    long expanded = 0, generated = 0, scanned = 0;
    int maxexp = 0;
    long late = 0, reexp = 0, peak = 0;
    C lb = CINF;
};  // lb: least g + h among the arrivals dropped by cell-closing although they improve a closed cell
static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1};
static const int DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
static inline int dirIndex(int dx, int dy) {
    for (int k = 0; k < 8; k++)
        if (DX[k] == dx && DY[k] == dy) return k;
    return 8;
}

struct JPSWA {
    const Map& m;
    int gx, gy;
    long scanned = 0;
    JPSWA(const Map& mm, int gx_, int gy_) : m(mm), gx(gx_), gy(gy_) {}
    inline bool blocked(int x, int y) const { return !m.fr(x, y); }
    inline bool has_forced(int x, int y, int dx, int dy) const {
        if (CC) {  // Harabor & Grastien 2011 rules
            if (dx && dy)
                return (blocked(x - dx, y) && m.fr(x - dx, y + dy)) ||
                       (blocked(x, y - dy) && m.fr(x + dx, y - dy));
            if (dx)
                return (blocked(x, y + 1) && m.fr(x + dx, y + 1)) ||
                       (blocked(x, y - 1) && m.fr(x + dx, y - 1));
            return (blocked(x + 1, y) && m.fr(x + 1, y + dy)) || (blocked(x - 1, y) && m.fr(x - 1, y + dy));
        }
        if (dx)
            return (blocked(x - dx, y + 1) && m.fr(x, y + 1)) || (blocked(x - dx, y - 1) && m.fr(x, y - 1));
        return (blocked(x + 1, y - dy) && m.fr(x + 1, y)) || (blocked(x - 1, y - dy) && m.fr(x - 1, y));
    }
    bool jump(int x, int y, int dx, int dy, C gg, int& jx, int& jy, C& jg) {
        int steps = 0;
        while (true) {
            if (!m.legal(x, y, dx, dy)) return false;
            x += dx;
            y += dy;
            if (dx && dy) gg.b++;
            else gg.a++;
            scanned++;
            steps++;
            if (x == gx && y == gy) {
                jx = x;
                jy = y;
                jg = gg;
                return true;
            }
            if (BOUND && steps >= BOUND) {
                jx = x;
                jy = y;
                jg = gg;
                return true;
            }  // BJPS: bounded jump
            if (dx && dy) {
                if (CC && has_forced(x, y, dx, dy)) {
                    jx = x;
                    jy = y;
                    jg = gg;
                    return true;
                }
                int a, b;
                C c;
                if (jump(x, y, dx, 0, gg, a, b, c) || jump(x, y, 0, dy, gg, a, b, c)) {
                    jx = x;
                    jy = y;
                    jg = gg;
                    return true;
                }
            } else if (has_forced(x, y, dx, dy)) {
                jx = x;
                jy = y;
                jg = gg;
                return true;
            }
        }
    }
    // calls emit(jx, jy, jg, direction) for every returned cell
    template <class F>
    void scan(int x, int y, int dx, int dy, C gg, F emit) {
        int jx, jy;
        C jg;
        if (!IP || !(dx && dy)) {
            if (jump(x, y, dx, dy, gg, jx, jy, jg)) emit(jx, jy, jg, dirIndex(dx, dy));
            return;
        }
        int steps = 0;
        while (m.legal(x, y, dx, dy)) {
            x += dx;
            y += dy;
            gg.b++;
            scanned++;
            steps++;
            if ((x == gx && y == gy) || (BOUND && steps >= BOUND) || (CC && has_forced(x, y, dx, dy))) {
                emit(x, y, gg, dirIndex(dx, dy));
                return;
            }
            if (jump(x, y, dx, 0, gg, jx, jy, jg)) emit(jx, jy, jg, dirIndex(dx, 0));
            if (jump(x, y, 0, dy, gg, jx, jy, jg)) emit(jx, jy, jg, dirIndex(0, dy));
        }
    }
    int dirs(int x, int y, int dx, int dy, int* ox, int* oy) {
        int n = 0;
        if (!dx && !dy) {
            for (int k = 0; k < 8; k++) {
                ox[n] = DX[k];
                oy[n] = DY[k];
                n++;
            }
            return n;
        }
        if (dx && dy) {
            ox[n] = dx;
            oy[n] = dy;
            n++;
            ox[n] = dx;
            oy[n] = 0;
            n++;
            ox[n] = 0;
            oy[n] = dy;
            n++;
            if (CC) {
                if (blocked(x - dx, y)) {
                    ox[n] = -dx;
                    oy[n] = dy;
                    n++;
                }
                if (blocked(x, y - dy)) {
                    ox[n] = dx;
                    oy[n] = -dy;
                    n++;
                }
            }
            return n;
        }
        ox[n] = dx;
        oy[n] = dy;
        n++;
        if (CC) {
            if (dx) {
                if (blocked(x, y + 1)) {
                    ox[n] = dx;
                    oy[n] = 1;
                    n++;
                }
                if (blocked(x, y - 1)) {
                    ox[n] = dx;
                    oy[n] = -1;
                    n++;
                }
            } else {
                if (blocked(x + 1, y)) {
                    ox[n] = 1;
                    oy[n] = dy;
                    n++;
                }
                if (blocked(x - 1, y)) {
                    ox[n] = -1;
                    oy[n] = dy;
                    n++;
                }
            }
            return n;
        }
        if (dx) {
            if (blocked(x - dx, y + 1) && m.fr(x, y + 1)) {
                ox[n] = 0;
                oy[n] = 1;
                n++;
                ox[n] = dx;
                oy[n] = 1;
                n++;
            }
            if (blocked(x - dx, y - 1) && m.fr(x, y - 1)) {
                ox[n] = 0;
                oy[n] = -1;
                n++;
                ox[n] = dx;
                oy[n] = -1;
                n++;
            }
        } else {
            if (blocked(x + 1, y - dy) && m.fr(x + 1, y)) {
                ox[n] = 1;
                oy[n] = 0;
                n++;
                ox[n] = 1;
                oy[n] = dy;
                n++;
            }
            if (blocked(x - 1, y - dy) && m.fr(x - 1, y)) {
                ox[n] = -1;
                oy[n] = 0;
                n++;
                ox[n] = -1;
                oy[n] = dy;
                n++;
            }
        }
        return n;
    }
    std::vector<C> gcell;
    std::vector<C> gst;
    std::vector<uint8_t> closedCell, closedSt, expOptimal, inOpen, done, pend;
    std::vector<EXP_COUNT> expCount;  // number of expansions of each cell
    std::vector<int> touchedCell, touchedState;
    void ensure() {
        int N = m.W * m.H;
        if ((int)gcell.size() != N) {
            gcell.assign(N, CINF);
            closedCell.assign(N, 0);
            expCount.assign(N, 0);
            expOptimal.assign(N, 0);
            inOpen.assign(N, 0);
            done.assign(N, 0);
            pend.assign(N, 0);
            gst.assign((size_t)N * 9, CINF);
            closedSt.assign((size_t)N * 9, 0);
        }
    }
    inline void touchCell(int n) {
        if (isinf(gcell[n]) && !closedCell[n] && !expCount[n] && !inOpen[n]) touchedCell.push_back(n);
    }
    inline void touchState(size_t k) {
        if (isinf(gst[k]) && !closedSt[k]) touchedState.push_back((int)k);
    }
    void reset() {
        for (int n : touchedCell) {
            gcell[n] = CINF;
            closedCell[n] = 0;
            expCount[n] = 0;
            expOptimal[n] = 0;
            inOpen[n] = 0;
            done[n] = 0;
            pend[n] = 0;
        }
        for (int k : touchedState) {
            gst[k] = CINF;
            closedSt[k] = 0;
        }
        touchedCell.clear();
        touchedState.clear();
        scanned = 0;
    }
    IHeap iopen, ifocal;
    // focal-list search with indexed heaps, line by line after the published pseudocode
    Stats fls_indexed(int sx, int sy, Tie tie) {
        ensure();
        reset();
        Stats st;
        int s = m.id(sx, sy), t = m.id(gx, gy);
        const C Z = {0, 0};
        size_t N = (size_t)m.W * m.H;
        iopen.init(N, tie);
        ifocal.init(N, tie);
        long seq = 0;
        auto hval = [&](int x, int y) { return oct(x - gx, y - gy); };
        touchCell(s);
        gcell[s] = Z;
        {
            C h0 = hval(sx, sy);
            iopen.push({fval(Z, h0, QQ), Z, seq++, s, 8});
            ifocal.push({fval(Z, h0, W2), Z, seq++, s, 8});
        }
        while (!iopen.empty()) {
            Entry e;
            bool takeO = ifocal.empty();
            if (!takeO) {
                C a = ifocal.top().f, b = iopen.top().f;
                takeO = cmp({QQ * a.a, QQ * a.b}, {W2 * b.a, W2 * b.b}) > 0;
            }
            if (takeO) {
                e = iopen.pop();
                st.reexp++;
            } else {
                e = ifocal.pop();
                iopen.remove(e.node);
            }
            st.expanded++;
            expCount[e.node]++;
            if (e.node == t) {
                st.cost = e.g;
                st.scanned = scanned;
                return st;
            }
            closedCell[e.node] = 1;
            int x = e.node % m.W, y = e.node / m.W;
            auto relax = [&](int jx, int jy, C jg, int di) {
                int jn = m.id(jx, jy);
                if (lt(jg, gcell[jn])) {
                    touchCell(jn);
                    gcell[jn] = jg;
                    C hf = hval(jx, jy);
                    iopen.push({fval(jg, hf, QQ), jg, seq++, jn, di});
                    st.generated++;
                    if (!closedCell[jn]) ifocal.push({fval(jg, hf, W2), jg, seq++, jn, di});
                }
            };
            int dx = e.dir < 8 ? DX[e.dir] : 0, dy = e.dir < 8 ? DY[e.dir] : 0;
            int ox[8], oy[8];
            int nd = dirs(x, y, dx, dy, ox, oy);
            for (int i = 0; i < nd; i++)
                scan(x, y, ox[i], oy[i], e.g, relax);
        }
        st.scanned = scanned;
        return st;
    }
    uint8_t mask(int x, int y, int d) {
        int ox[8], oy[8];
        int n = d < 8 ? dirs(x, y, DX[d], DY[d], ox, oy) : dirs(x, y, 0, 0, ox, oy);
        uint8_t r = 0;
        for (int i = 0; i < n; i++)
            r |= 1 << dirIndex(ox[i], oy[i]);
        return r;
    }
    Stats search(int sx, int sy, Tie tie, int mode) {
        ensure();
        reset();
        Stats st;
        int s = m.id(sx, sy), t = m.id(gx, gy);
        const C Z = {0, 0};
        Heap open;
        open.tie = tie;
        Heap focal;
        focal.tie = tie;
        long seq = 0;
        auto hval = [&](int x, int y) { return oct(x - gx, y - gy); };
        touchCell(s);
        gcell[s] = Z;
        if (mode == 1) {
            touchState((size_t)s * 9 + 8);
            gst[(size_t)s * 9 + 8] = Z;
        }
        if (mode == 5) pend[s] = 255;
        if (mode < 3 || mode == 5) {
            open.push({(mode == 2 ? fval(Z, hval(sx, sy), QQ) : fval(Z, hval(sx, sy), W2)), Z, seq++, s, 8});
            st.generated++;
        }
        if (mode == 2 || mode == 3 || mode == 4) {
            inOpen[s] = 1;
            focal.push({fval(Z, hval(sx, sy), W2), Z, seq++, s, 8});
            if (mode != 2) st.generated++;
        }
        // modes 3, 4: focal = cells never expanded, open = improved closed cells
        while (!open.empty() || !focal.empty()) {
            Entry e;
            if (mode == 2) {
                while (!focal.empty()) {
                    const Entry& f = focal.top();
                    if (!eq(f.g, gcell[f.node]) || closedCell[f.node]) focal.pop();
                    else break;
                }
                while (!open.empty()) {
                    const Entry& o = open.top();
                    if (!eq(o.g, gcell[o.node]) || !inOpen[o.node] || expOptimal[o.node]) open.pop();
                    else break;
                }
                if (open.empty()) break;
                bool takeF = false;
                if (!focal.empty()) {
                    C a = focal.top().f, b = open.top().f;
                    takeF = cmp({QQ * a.a, QQ * a.b}, {W2 * b.a, W2 * b.b}) <= 0;
                }
                if (takeF) {
                    e = focal.pop();
                    touchCell(e.node);
                    closedCell[e.node] = 1;
                    inOpen[e.node] = 0;
                } else {
                    e = open.pop();
                    touchCell(e.node);
                    if (closedCell[e.node]) st.reexp++;
                    expOptimal[e.node] = 1;
                    closedCell[e.node] = 1;
                    inOpen[e.node] = 0;
                }
            } else if (mode == 3 || mode == 4) {
                while (!focal.empty()) {
                    const Entry& f = focal.top();
                    if (closedCell[f.node] || !eq(f.g, gcell[f.node])) focal.pop();
                    else break;
                }
                while (!open.empty()) {
                    const Entry& o = open.top();
                    if (!inOpen[o.node] || !eq(o.g, gcell[o.node])) open.pop();
                    else break;
                }
                if (focal.empty() && open.empty()) break;
                bool takeF = !focal.empty();
                if (takeF && !open.empty() && (mode == 3 || focal.top().node == t)) {
                    C a = focal.top().f, b = open.top().f;
                    takeF = cmp({QQ * a.a, QQ * a.b}, {W2 * b.a, W2 * b.b}) <= 0;
                }
                if (takeF) {
                    e = focal.pop();
                    closedCell[e.node] = 1;
                } else {
                    e = open.pop();
                    st.reexp++;
                }
                inOpen[e.node] = 0;
            } else {
                e = open.pop();
                if (mode == 0) {
                    if (closedCell[e.node] || !eq(e.g, gcell[e.node])) continue;
                    touchCell(e.node);
                    closedCell[e.node] = 1;
                } else if (mode == 1) {
                    size_t k = (size_t)e.node * 9 + e.dir;
                    if (closedSt[k] || !eq(e.g, gst[k])) continue;
                    touchState(k);
                    closedSt[k] = 1;
                } else {
                    if (!eq(e.g, gcell[e.node]) || (!pend[e.node] && e.node != t)) continue;
                    if (closedCell[e.node]) st.reexp++;
                    closedCell[e.node] = 1;
                }
            }
            st.expanded++;
            touchCell(e.node);
            expCount[e.node]++;
            st.maxexp = std::max(st.maxexp, (int)expCount[e.node]);
            if (e.node == t) {
                st.cost = e.g;
                st.scanned = scanned;
                return st;
            }
            int x = e.node % m.W, y = e.node / m.W;
            auto relax = [&](int jx, int jy, C jg, int di) {
                int jn = m.id(jx, jy);
                if (mode == 0) {
                    if (closedCell[jn]) {
                        if (COUNT && lt(jg, gcell[jn])) {
                            st.late++;
#ifdef LATE_HOOK
                            LATE_HOOK(
                                jn, jg,
                                gcell[jn]);  // cell, cost of the late arrival, cost at which it was closed
#endif
                            C hh = hval(jx, jy);
                            C ff = {jg.a + hh.a, jg.b + hh.b};
                            if (lt(ff, st.lb)) st.lb = ff;
                        }
                        return;
                    }
                    if (lt(jg, gcell[jn])) {
                        touchCell(jn);
                        gcell[jn] = jg;
                        open.push({fval(jg, hval(jx, jy), W2), jg, seq++, jn, di});
                        st.generated++;
                    }
                } else if (mode == 1) {
                    size_t k = (size_t)jn * 9 + di;
                    if (closedSt[k]) return;
                    if (lt(jg, gst[k])) {
                        touchState(k);
                        gst[k] = jg;
                        open.push({fval(jg, hval(jx, jy), W2), jg, seq++, jn, di});
                        st.generated++;
                    }
                } else if (mode == 2) {
                    if (lt(jg, gcell[jn])) {
                        touchCell(jn);
                        gcell[jn] = jg;
                        inOpen[jn] = 1;
                        C hf = hval(jx, jy);
                        open.push({fval(jg, hf, QQ), jg, seq++, jn, di});
                        st.generated++;
                        if (!closedCell[jn]) focal.push({fval(jg, hf, W2), jg, seq++, jn, di});
                        else st.late++;
                    }
                } else if (mode <= 4) {
                    if (lt(jg, gcell[jn])) {
                        touchCell(jn);
                        gcell[jn] = jg;
                        inOpen[jn] = 1;
                        st.generated++;
                        if (!closedCell[jn]) focal.push({fval(jg, hval(jx, jy), W2), jg, seq++, jn, di});
                        else {
                            st.late++;
                            if (expCount[jn] <= KRE) {
                                closedCell[jn] = 0;
                                focal.push({fval(jg, hval(jx, jy), W2), jg, seq++, jn, di});
                            } else open.push({fval(jg, hval(jx, jy), QQ), jg, seq++, jn, di});
                        }
                    }
                } else {
                    touchCell(jn);
                    uint8_t need = jn == t ? 0 : (uint8_t)(mask(jx, jy, di) & ~done[jn] & ~pend[jn]);
                    bool imp = lt(jg, gcell[jn]);
                    if (imp) {
                        gcell[jn] = jg;
                    }
                    bool was = pend[jn];
                    pend[jn] |= need;
                    if (jn == t ? imp : (pend[jn] && (imp || !was))) {
                        open.push({fval(gcell[jn], hval(jx, jy), W2), gcell[jn], seq++, jn, di});
                        st.generated++;
                    }
                }
            };
            if (VIS && mode != 5) {
                int a = gx - x, b = gy - y, sx = (a > 0) - (a < 0), sy = (b > 0) - (b < 0);
                int ox[8], oy[8];
                int nd = e.dir < 8 ? dirs(x, y, DX[e.dir], DY[e.dir], ox, oy) : dirs(x, y, 0, 0, ox, oy);
                bool in = false;
                for (int i = 0; i < nd; i++)
                    in = in || (ox[i] == sx && oy[i] == sy);
                if (in) {
                    int u = x, v = y, last = dirIndex(sx, sy);
                    C c = e.g;
                    bool ok = true;
                    while (ok && (u != gx || v != gy)) {
                        int mx = u == gx ? 0 : sx, my = v == gy ? 0 : sy;
                        if (!m.legal(u, v, mx, my)) {
                            ok = false;
                            break;
                        }
                        u += mx;
                        v += my;
                        if (mx && my) c.b++;
                        else c.a++;
                        last = dirIndex(mx, my);
                    }
                    if (ok) {
                        relax(gx, gy, c, last);
                        st.peak = std::max(st.peak, (long)(open.h.size() + focal.h.size()));
                        continue;
                    }
                }
            }
            if (mode == 5) {
                uint8_t p = pend[e.node];
                pend[e.node] = 0;
                done[e.node] |= p;
                for (int k = 0; k < 8; k++)
                    if (p >> k & 1) scan(x, y, DX[k], DY[k], e.g, relax);
            } else {
                int dx = e.dir < 8 ? DX[e.dir] : 0, dy = e.dir < 8 ? DY[e.dir] : 0;
                int ox[8], oy[8];
                int nd = dirs(x, y, dx, dy, ox, oy);
                for (int i = 0; i < nd; i++)
                    scan(x, y, ox[i], oy[i], e.g, relax);
            }
            st.peak = std::max(st.peak, (long)(open.h.size() + focal.h.size()));
        }
        st.scanned = scanned;
        return st;
    }
};

static Stats wastar_grid(const Map& m, int sx, int sy, int gx, int gy, int w2, Tie tie) {
    Stats st;
    int N = m.W * m.H;
    int s = m.id(sx, sy), t = m.id(gx, gy);
    const C Z = {0, 0};
    static std::vector<C> g;
    static std::vector<uint8_t> closed;
    static std::vector<int> touched;
    static const Map* lastm = nullptr;
    if (lastm != &m || (int)g.size() != N) {
        g.assign(N, CINF);
        closed.assign(N, 0);
        touched.clear();
        lastm = &m;
    }
    for (int n : touched) {
        g[n] = CINF;
        closed[n] = 0;
    }
    touched.clear();
    auto touch = [&](int n) {
        if (isinf(g[n]) && !closed[n]) touched.push_back(n);
    };
    Heap open;
    open.tie = tie;
    long seq = 0;
    touch(s);
    g[s] = Z;
    open.push({fval(Z, oct(sx - gx, sy - gy), w2), Z, seq++, s, 8});
    st.generated++;
    while (!open.empty()) {
        Entry e = open.pop();
        if (closed[e.node] || !eq(e.g, g[e.node])) continue;
        touch(e.node);
        closed[e.node] = 1;
        st.expanded++;
        if (e.node == t) {
            st.cost = e.g;
            return st;
        }
        int x = e.node % m.W, y = e.node / m.W;
        for (int k = 0; k < 8; k++) {
            if (!m.legal(x, y, DX[k], DY[k])) continue;
            int nn = m.id(x + DX[k], y + DY[k]);
            if (closed[nn]) continue;
            C ng = e.g;
            if (DX[k] && DY[k]) ng.b++;
            else ng.a++;
            if (lt(ng, g[nn])) {
                touch(nn);
                g[nn] = ng;
                open.push({fval(ng, oct(x + DX[k] - gx, y + DY[k] - gy), w2), ng, seq++, nn, k});
                st.generated++;
            }
        }
    }
    return st;
}
