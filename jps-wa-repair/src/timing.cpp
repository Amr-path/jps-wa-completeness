// timing.cpp: paired running times. All algorithms are run on an instance one after another, in a random
// order, in each of R rounds; the median of the R times is printed. usage: timing <map> <scen> <every>
// <weights P/Q,...> <versions> <algorithms> <R> [bound] [corner cutting]
//   algorithms: c cell-closing, s state-closing, F FLS (lazy deletion), f FLS (indexed heaps), a Algorithm 1
//   with K = 0 and the test before every expansion, l Algorithm 1 with K = 0, k with K = 1, g WA* on the grid
// one row per run: instance version weight algorithm median_ns expanded found
#include "jps_wa.hpp"
#include <random>
int main(int c, char** v) {
    Map m;
    if (c < 8 || !load_map(v[1], m)) return 1;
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
    std::string vers = v[5], algs = v[6];
    int R = atoi(v[7]);
    if (c > 8) BOUND = atoi(v[8]);
    if (c > 9) CC = atoi(v[9]);
    COUNT = false;
    JPSWA J(m, 0, 0);
    std::mt19937 rng(12345);
    bool warm = false;
    int K = (int)algs.size();
    auto run = [&](char a, const Inst& q) {
        J.gx = q.gx;
        J.gy = q.gy;
        switch (a) {
            case 'c':
                return J.search(q.sx, q.sy, HIG, 0);
            case 's':
                return J.search(q.sx, q.sy, HIG, 1);
            case 'F':
                return J.search(q.sx, q.sy, HIG, 2);
            case 'a':
                return J.search(q.sx, q.sy, HIG, 3);
            case 'l':
                return J.search(q.sx, q.sy, HIG, 4);
            case 'k': {
                KRE = 1;
                Stats z = J.search(q.sx, q.sy, HIG, 4);
                KRE = 0;
                return z;
            }
            case 'f':
                return J.fls_indexed(q.sx, q.sy, HIG);
            default:
                return wastar_grid(m, q.sx, q.sy, q.gx, q.gy, W2, HIG);
        }
    };
    for (size_t i = 0; i < in.size(); i += ev) {
        const Inst& q = in[i];
        if (q.sx == q.gx && q.sy == q.gy) continue;
        for (int ip = 0; ip < 2; ip++) {
            if (vers.find(ip ? "IP" : "TP") == std::string::npos) continue;
            IP = ip;
            for (auto& w : ws) {
                W2 = w.first;
                QQ = w.second;
                if (!warm) {
                    for (char a : algs)
                        run(a, q);
                    warm = true;
                }
                std::vector<std::vector<long>> T(K);
                std::vector<Stats> S(K);
                std::vector<int> ord(K);
                for (int k = 0; k < K; k++)
                    ord[k] = k;
                for (int r = 0; r < R; r++) {
                    std::shuffle(ord.begin(), ord.end(), rng);
                    for (int k : ord) {
                        auto t0 = std::chrono::steady_clock::now();
                        S[k] = run(algs[k], q);
                        T[k].push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                           std::chrono::steady_clock::now() - t0)
                                           .count());
                    }
                }
                for (int k = 0; k < K; k++) {
                    std::sort(T[k].begin(), T[k].end());
                    printf("%zu %s %d/%d %c %ld %ld %d\n", i,
                           algs[k] == 'g' ? "-"
                           : ip           ? "IP"
                                          : "TP",
                           W2, QQ, algs[k], T[k][R / 2], S[k].expanded, !isinf(S[k].cost));
                }
            }
        }
    }
}
