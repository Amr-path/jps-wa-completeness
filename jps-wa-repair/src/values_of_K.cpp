// values_of_K.cpp: total expansions of cell-closing and of Algorithm 1 with K = 1, 2 and infinity (WA* with
// re-expansions). usage: values_of_K <map> <scen> <every> one row per version and weight (0..3 for w = 1.2,
// 2, 4, 8): map, version, weight, number of instances, then for the four searches the total number of
// expansions, the largest number of expansions of one cell, and the number of failures
#define EXP_COUNT uint32_t
#include "jps_wa.hpp"
int main(int c, char** v) {
    Map m;
    std::vector<Inst> in;
    std::string mn;
    if (c < 4 || !load_map(v[1], m) || !load_scen(v[2], in, mn)) return 1;
    int ev = atoi(v[3]);
    const int WS[4][2] = {{6, 5}, {2, 1}, {4, 1}, {8, 1}}, MODE[4] = {0, 4, 4, 4},
              K[4] = {0, 1, 2, 1000000000};
    long E[2][4][4] = {}, MX[2][4][4] = {}, F[2][4][4] = {}, n = 0;
    JPSWA J(m, 0, 0);
    for (size_t i = 0; i < in.size(); i += ev) {
        const Inst& a = in[i];
        if ((a.sx == a.gx && a.sy == a.gy) || a.opt < 0.5) continue;  // length 0 with s != t: not reachable
        n++;
        for (int ip = 0; ip < 2; ip++)
            for (int k = 0; k < 4; k++) {
                IP = ip;
                W2 = WS[k][0];
                QQ = WS[k][1];
                J.gx = a.gx;
                J.gy = a.gy;
                for (int q = 0; q < 4; q++) {
                    KRE = K[q];
                    Stats s = J.search(a.sx, a.sy, HIG, MODE[q]);
                    E[ip][k][q] += s.expanded;
                    MX[ip][k][q] = std::max(MX[ip][k][q], (long)s.maxexp);
                    F[ip][k][q] += isinf(s.cost) || dbl(s.cost) > (double)W2 / QQ * a.opt + 0.02;
                }
            }
    }
    for (int ip = 0; ip < 2; ip++)
        for (int k = 0; k < 4; k++) {
            printf("%s %s %d %ld", v[1], ip ? "IP" : "TP", k, n);
            for (int q = 0; q < 4; q++) printf(" %ld", E[ip][k][q]);
            for (int q = 0; q < 4; q++) printf(" %ld", MX[ip][k][q]);
            for (int q = 0; q < 4; q++) printf(" %ld", F[ip][k][q]);
            printf("\n");
        }
}
