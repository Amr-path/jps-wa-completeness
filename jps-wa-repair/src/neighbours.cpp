// neighbours.cpp: all grids that differ from G_L in one or two cells other than s and t; IP from s = (0,5),
// TP from (0,6). usage: neighbours <L> <w>
#include "jps_wa.hpp"
static const char* CORE[9] = {".FFFFF..", ".FF.FFF.", ".FFFFFFF", ".FFFFFFF", ".FF.FF.F",
                              "FFFFFFFF", "FFFFFFFF", "FFF.FFF.", ".FFFFF.."};
int main(int c, char** v) {
    int L = atoi(v[1]), w = atoi(v[2]);
    Map b;
    b.W = L + 8;
    b.H = 9;
    b.pass.assign(b.W * b.H, 0);
    for (int x = 0; x < L; x++)
        b.pass[b.id(x, 5)] = b.pass[b.id(x, 6)] = 1;
    b.pass[b.id(2, 4)] = 1;
    for (int y = 0; y < 9; y++)
        for (int x = 0; x < 8; x++)
            b.pass[b.id(L + x, y)] = CORE[y][x] == 'F';
    int t = b.id(L + 3, 5), n = b.W * b.H;
    for (int ip = 1; ip >= 0; ip--) {
        int sy = ip ? 5 : 6, s = b.id(0, sy);
        long T[3] = {}, R[3] = {}, N[3] = {}, A[3] = {}, W[3] = {};
        IP = ip;
        auto test = [&](const Map& m, int k) {
            T[k]++;
            W2 = QQ = 1;
            Stats o = wastar_grid(m, 0, sy, L + 3, 5, 1, HIG);
            if (isinf(o.cost)) return;
            R[k]++;
            W2 = w;
            JPSWA J(m, L + 3, 5);
            Stats a = J.search(0, sy, HIG, 0);
            if (isinf(a.cost)) N[k]++;
            else if (cmp(a.cost, {w * o.cost.a, w * o.cost.b}) > 0) A[k]++;
            Stats r = J.search(0, sy, HIG, 4);
            if (isinf(r.cost) || cmp(r.cost, {w * o.cost.a, w * o.cost.b}) > 0) W[k]++;
        };
        test(b, 0);
        for (int i = 0; i < n; i++) {
            if (i == s || i == t) continue;
            Map m = b;
            m.pass[i] ^= 1;
            test(m, 1);
            for (int j = i + 1; j < n; j++) {
                if (j == s || j == t) continue;
                Map q = m;
                q.pass[j] ^= 1;
                test(q, 2);
            }
        }
        for (int k = 0; k < 3; k++)
            printf(
                "%s L=%d w=%d cells changed %d: grids %ld, t reachable %ld, no path %ld, above bound %ld, "
                "repair wrong %ld\n",
                ip ? "IP" : "TP", L, w, k, T[k], R[k], N[k], A[k], W[k]);
    }
}
