// ties.cpp: cell-closing under four tie-breaking rules; counts failures and the instances whose outcome
// depends on the rule. usage: ties <map> <0: TP and IP, 1: only IP> <scen> [<scen> ...]
#include "jps_wa.hpp"
int main(int c, char** v) {
    Map m;
    load_map(v[1], m);
    int only = atoi(v[2]);
    int ws[4][2] = {{6, 5}, {2, 1}, {4, 1}, {8, 1}};
    long fail[2][4][4] = {}, dep[2][4] = {}, n = 0;
    JPSWA J(m, 0, 0);
    for (int f = 3; f < c; f++) {
        std::vector<Inst> in;
        std::string mn;
        load_scen(v[f], in, mn);
        for (auto& a : in) {
            if (a.sx == a.gx && a.sy == a.gy) continue;
            n++;
            W2 = QQ = 1;
            Stats o = wastar_grid(m, a.sx, a.sy, a.gx, a.gy, 1, HIG);
            if (isinf(o.cost)) continue;
            for (int ip = only; ip < 2; ip++)
                for (int k = 0; k < 4; k++) {
                    IP = ip;
                    W2 = ws[k][0];
                    QQ = ws[k][1];
                    int s = 0;
                    for (int t = 0; t < 4; t++) {
                        J.gx = a.gx;
                        J.gy = a.gy;
                        Stats r = J.search(a.sx, a.sy, (Tie)t, 0);
                        bool bad = isinf(r.cost) ||
                                   cmp({QQ * r.cost.a, QQ * r.cost.b}, {W2 * o.cost.a, W2 * o.cost.b}) > 0;
                        fail[ip][k][t] += bad;
                        s += bad;
                    }
                    dep[ip][k] += s != 0 && s != 4;
                }
        }
    }
    printf("%ld instances\n", n);
    for (int ip = only; ip < 2; ip++)
        for (int k = 0; k < 4; k++)
            printf(
                "%s w=%d/%d failures by rule (larger g, smaller g, fifo, lifo): %ld %ld %ld %ld, instances "
                "that depend on the rule: %ld\n",
                ip ? "IP" : "TP", ws[k][0], ws[k][1], fail[ip][k][0], fail[ip][k][1], fail[ip][k][2],
                fail[ip][k][3], dep[ip][k]);
}
