// scan_failures.cpp: cell-closing for IP and TP at w = 1.2, 2, 4 and 8 on the instances of one scenario file,
// without output for every run. The optimal cost is taken from the scenario file, where the length 0 with s
// != t means that t is not reachable. usage: scan_failures <map> <scen> <every> one line FAIL for every
// failure, then one line SUM per version and weight (0..3 for w = 1.2, 2, 4, 8): number of instances,
// unreachable targets, reported failures, paths above the bound, runs with late arrivals, runs whose bound is
// not confirmed by Theorem 5.4
#include "jps_wa.hpp"
int main(int c, char** v) {
    Map m;
    std::vector<Inst> in;
    std::string mn;
    if (c < 4 || !load_map(v[1], m) || !load_scen(v[2], in, mn)) return 1;
    int ev = atoi(v[3]);
    const int WS[4][2] = {{6, 5}, {2, 1}, {4, 1}, {8, 1}};
    long n = 0, unreachable = 0, none[2][4] = {}, above[2][4] = {}, late[2][4] = {}, open[2][4] = {};
    JPSWA J(m, 0, 0);
    for (size_t i = 0; i < in.size(); i += ev) {
        const Inst& a = in[i];
        if (a.sx == a.gx && a.sy == a.gy) continue;
        if (a.opt < 0.5) {
            unreachable++;
            continue;
        }
        n++;
        for (int ip = 0; ip < 2; ip++)
            for (int k = 0; k < 4; k++) {
                IP = ip;
                W2 = WS[k][0];
                QQ = WS[k][1];
                J.gx = a.gx;
                J.gy = a.gy;
                Stats s = J.search(a.sx, a.sy, HIG, 0);
                double w = (double)W2 / QQ;
                late[ip][k] += s.late > 0;
                bool no = isinf(s.cost), ab = !no && dbl(s.cost) > w * a.opt + 0.02;
                none[ip][k] += no;
                above[ip][k] += ab;
                if (no || ab)
                    printf("FAIL %s %zu %s w=%g %s optimum %.2f (%d,%d) (%d,%d)\n", v[1], i, ip ? "IP" : "TP",
                           w, no ? "no path" : "above the bound", a.opt, a.sx, a.sy, a.gx, a.gy);
                if (!no && !isinf(s.lb) && dbl(s.cost) > w * dbl(s.lb) + 1e-9) open[ip][k]++;
            }
    }
    for (int ip = 0; ip < 2; ip++)
        for (int k = 0; k < 4; k++)
            printf("SUM %s %s %d n %ld unreachable %ld none %ld above %ld late %ld uncertified %ld\n", v[1],
                   ip ? "IP" : "TP", k, n, unreachable, none[ip][k], above[ip][k], late[ip][k], open[ip][k]);
}
