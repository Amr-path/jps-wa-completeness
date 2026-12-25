// run.cpp: runs several versions, weights and closing rules on the instances of a scenario file.
// usage: run <map> <scen> <every> <weights P/Q,P/Q,...> <versions TP,IP> <modes> [bound] [corner cutting 0/1]
// [visibility test 0/1]
//   modes: 0 cell-closing, 1 state-closing, 2 FLS, 4 Algorithm 1 with K = 0, 6 K = 1, 7 K = 2, 9 K = infinity
// one row per run: instance version weight mode found cost_a cost_b opt_a opt_b within_bound expanded
// generated scanned
//   largest number of expansions of a cell, late arrivals, expansions from the second list, largest list size
#include "jps_wa.hpp"
int main(int c, char** v) {
    Map m;
    if (c < 7 || !load_map(v[1], m)) return 1;
    std::vector<Inst> in;
    std::string mn;
    if (!load_scen(v[2], in, mn)) return 1;
    int ev = atoi(v[3]);
    std::vector<std::pair<int, int>> ws;
    {
        std::stringstream ss(v[4]);
        std::string x;
        while (std::getline(ss, x, ',')) {
            int p = 1, q = 1;
            sscanf(x.c_str(), "%d/%d", &p, &q);
            ws.push_back({p, q});
        }
    }
    std::string vers = v[5], modes = v[6];
    if (c > 7) BOUND = atoi(v[7]);
    if (c > 8) CC = atoi(v[8]);
    if (c > 9) VIS = atoi(v[9]);
    JPSWA J(m, 0, 0);
    for (size_t i = 0; i < in.size(); i += ev) {
        const Inst& a = in[i];
        if (a.sx == a.gx && a.sy == a.gy) continue;
        W2 = QQ = 1;
        Stats o = wastar_grid(m, a.sx, a.sy, a.gx, a.gy, 1, HIG);
        for (int ip = 0; ip < 2; ip++) {
            if (vers.find(ip ? "IP" : "TP") == std::string::npos) continue;
            IP = ip;
            for (auto& w : ws) {
                W2 = w.first;
                QQ = w.second;
                for (char ch : modes) {
                    int mo = ch - 48;
                    KRE = 0;
                    if (mo >= 6) {
                        KRE = mo == 9 ? 1000000 : mo - 5;
                        mo = 4;
                    }
                    J.gx = a.gx;
                    J.gy = a.gy;
                    Stats s = J.search(a.sx, a.sy, HIG, mo);
                    bool f = !isinf(s.cost), oo = !isinf(o.cost);
                    bool ok =
                        f && oo && cmp({QQ * s.cost.a, QQ * s.cost.b}, {W2 * o.cost.a, W2 * o.cost.b}) <= 0;
                    printf("%zu %s %d/%d %d %d %lld %lld %lld %lld %d %ld %ld %ld %d %ld %ld %ld\n", i,
                           ip ? "IP" : "TP", W2, QQ, ch - 48, f, f ? s.cost.a : -1, f ? s.cost.b : -1,
                           oo ? o.cost.a : -1, oo ? o.cost.b : -1, ok, s.expanded, s.generated, s.scanned,
                           s.maxexp, s.late, s.reexp, s.peak);
                }
            }
        }
    }
}
