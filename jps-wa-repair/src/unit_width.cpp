// unit_width.cpp: cell-closing on random grids without a free 2x2 block (Proposition on such grids).
// usage: unit_width <seed> <number of maps>
#include "jps_wa.hpp"
#include <random>
int main(int c, char** v) {
    std::mt19937_64 g(atoll(v[1]));
    int N = atoi(v[2]);
    long runs = 0, bad = 0, late = 0;
    static const int WS[6][2] = {{1, 1}, {6, 5}, {3, 2}, {2, 1}, {8, 1}, {1000, 1}};
    for (int it = 0; it < N; it++) {
        Map m;
        m.W = 4 + g() % 22;
        m.H = 4 + g() % 22;
        m.pass.assign(m.W * m.H, 0);
        std::vector<int> o(m.W * m.H);
        for (size_t i = 0; i < o.size(); i++)
            o[i] = i;
        std::shuffle(o.begin(), o.end(), g);
        double keep = 0.6 + 0.4 * (g() % 1000) / 1000.0;
        for (int q : o) {
            if ((g() % 1000) / 1000.0 > keep) continue;
            int x = q % m.W, y = q / m.W;
            bool ok = true;
            for (int a = -1; a <= 0 && ok; a++)
                for (int b = -1; b <= 0 && ok; b++) {
                    int f = 0;
                    for (int i = 0; i < 2; i++)
                        for (int j = 0; j < 2; j++)
                            f += m.fr(x + a + i, y + b + j);
                    if (f == 3) ok = false;
                }
            if (ok) m.pass[q] = 1;
        }
        JPSWA J(m, 0, 0);
        for (int k = 0; k < 20; k++) {
            int s = g() % (m.W * m.H), t = g() % (m.W * m.H);
            if (s == t || !m.pass[s] || !m.pass[t]) continue;
            W2 = QQ = 1;
            Stats op = wastar_grid(m, s % m.W, s / m.W, t % m.W, t / m.W, 1, HIG);
            if (isinf(op.cost)) continue;
            for (int ip = 0; ip < 2; ip++)
                for (int tie = 0; tie < 4; tie++)
                    for (auto& w : WS) {
                        IP = ip;
                        W2 = w[0];
                        QQ = w[1];
                        J.gx = t % m.W;
                        J.gy = t / m.W;
                        Stats r = J.search(s % m.W, s / m.W, (Tie)tie, 0);
                        runs++;
                        late += r.late > 0;
                        if (isinf(r.cost) ||
                            cmp({QQ * r.cost.a, QQ * r.cost.b}, {W2 * op.cost.a, W2 * op.cost.b}) > 0)
                            bad++;
                    }
        }
    }
    printf("%ld runs on grids without a free 2x2 block, with late arrivals %ld, bad %ld\n", runs, late, bad);
}
