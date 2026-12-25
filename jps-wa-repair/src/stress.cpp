// stress.cpp: random tests of the statements of Sections 5 and 6: certificate, w = 1, bounds and numbers of
// expansions of all repairs, for TP and IP, bounded jumps, corner cutting and four tie-breaking rules. usage:
// stress <seed> <number of maps> <generator 0..4> [any further argument: with the visibility test]
#include "jps_wa.hpp"
#include <random>
#include <map>
static std::mt19937_64 rng;
static int R(int a, int b) {
    return a + rng() % (b - a + 1);
}
static const char* CORE[9] = {"...FFFFF..", "...FF.FFF.", "...FFFFFFF", "...FFFFFFF", "...FF.FF.F",
                              "FFFFFFFFFF", "FFFFFFFFFF", "..FFF.FFF.", "...FFFFF.."};
int main(int c, char** v) {
    rng.seed(atoll(v[1]));
    VIS = c > 4;
    int N = atoi(v[2]), gen = atoi(v[3]);
    std::map<std::string, long> K;
    long bad = 0;
    auto fail = [&](const char* what, const Map& m, int s, int t, const char* cfg) {
        if (bad++ < 5) {
            printf("BAD %s %s s=%d,%d t=%d,%d\n", what, cfg, s % m.W, s / m.W, t % m.W, t / m.W);
            for (int y = 0; y < m.H; y++) {
                for (int x = 0; x < m.W; x++)
                    putchar(m.pass[m.id(x, y)] ? '.' : '#');
                putchar('\n');
            }
        }
    };
    static const int WS[7][2] = {{1, 1}, {6, 5}, {3, 2}, {2, 1}, {4, 1}, {10, 1}, {1000, 1}};
    for (int it = 0; it < N; it++) {
        Map m;
        int S = -1, T = -1;
        if (gen == 0) {
            m.W = R(4, 20);
            m.H = R(4, 20);
            m.pass.resize(m.W * m.H);
            int p = R(5, 45);
            for (auto& x : m.pass)
                x = R(0, 99) >= p;
        } else if (gen == 1 || gen == 2) {  // G_L with random flips; generator 2 has more of them
            int L = R(3, 30);
            m.W = L + 10;
            m.H = 9;
            m.pass.assign(m.W * m.H, 0);
            for (int x = 0; x < L; x++)
                m.pass[m.id(x, 5)] = m.pass[m.id(x, 6)] = 1;
            m.pass[m.id(2, 4)] = 1;
            for (int y = 0; y < 9; y++)
                for (int x = 0; x < 10; x++)
                    m.pass[m.id(L + x, y)] = CORE[y][x] == 'F';
            int k = gen == 1 ? R(0, 3) : R(2, 10);
            while (k--) {
                int q = R(0, m.W * m.H - 1);
                m.pass[q] ^= 1;
            }
            S = m.id(0, 6);
            T = m.id(L + 5, 5);
        } else if (gen == 3) {  // corridor of width 1-3 into a random block
            int L = R(3, 40), CW = R(6, 14), CH = R(6, 14), cw = R(1, 3);
            m.W = L + CW;
            m.H = CH;
            m.pass.assign(m.W * m.H, 0);
            int y0 = R(0, CH - cw);
            for (int x = 0; x < L; x++)
                for (int k = 0; k < cw; k++)
                    m.pass[m.id(x, y0 + k)] = 1;
            int nn = R(0, 6);
            while (nn--) {
                int x = R(0, L - 1), y = R(0, 1) ? y0 - 1 : y0 + cw;
                if (y >= 0 && y < CH) m.pass[m.id(x, y)] = 1;
            }
            int p = R(15, 45);
            for (int y = 0; y < CH; y++)
                for (int x = L; x < m.W; x++)
                    m.pass[m.id(x, y)] = R(0, 99) >= p;
            S = m.id(R(0, 2), y0 + R(0, cw - 1));
        } else {  // rooms with doors
            int k = R(3, 7);
            m.W = k * R(2, 5) + 1;
            m.H = k * R(2, 5) + 1;
            m.pass.resize(m.W * m.H);
            for (int y = 0; y < m.H; y++)
                for (int x = 0; x < m.W; x++)
                    m.pass[m.id(x, y)] = !(x % k == 0 || y % k == 0) || R(0, 99) < 25;
        }
        int NP = gen == 1 || gen == 2 ? 1 : 6;
        JPSWA J(m, 0, 0);
        for (int q = 0; q < NP; q++) {
            int s = S >= 0 ? S : R(0, m.W * m.H - 1), t = T >= 0 ? T : R(0, m.W * m.H - 1);
            if (s == t || !m.pass[s] || !m.pass[t]) continue;
            for (int var = 0; var < 4; var++) {
                CC = var == 3;
                BOUND = var == 1 ? R(1, 3) : var == 2 ? R(4, 13) : 0;
                W2 = QQ = 1;
                Stats o = wastar_grid(m, s % m.W, s / m.W, t % m.W, t / m.W, 1, HIG);
                bool reach = !isinf(o.cost);
                for (int ip = 0; ip < 2; ip++)
                    for (int tie = 0; tie < 4; tie++) {
                        int k = R(0, 6);
                        W2 = WS[k][0];
                        QQ = WS[k][1];
                        IP = ip;
                        J.gx = t % m.W;
                        J.gy = t / m.W;
                        Stats r[8];
                        static const int KS[8] = {0, 0, 0, 0, 0, 1, 2, 1000000};
                        std::string key0 = ip ? "IP" : "TP";
                        char cfg[99];
                        sprintf(cfg, "%s bound=%d cc=%d w=%d/%d tie=%d", ip ? "IP" : "TP", BOUND, CC, W2, QQ,
                                tie);
                        for (int mo = 0; mo < 8; mo++) {
                            KRE = KS[mo];
                            r[mo] = J.search(s % m.W, s / m.W, (Tie)tie, std::min(mo, 4));
                        }
                        KRE = 0;
                        Stats rf = J.fls_indexed(s % m.W, s / m.W, (Tie)tie);
                        if (rf.expanded != r[2].expanded || cmp(rf.cost, r[2].cost))
                            K[key0 + " indexed fls differs"]++;
                        std::string key = std::string(ip ? "IP" : "TP") + (var == 0   ? ""
                                                                           : var == 3 ? " cc"
                                                                                      : " bounded");
                        K[key + " runs"]++;
                        auto ok = [&](const Stats& a) {
                            return !isinf(a.cost) &&
                                   cmp({QQ * a.cost.a, QQ * a.cost.b}, {W2 * o.cost.a, W2 * o.cost.b}) <= 0;
                        };
                        if (!reach) {
                            for (int mo = 0; mo < 8; mo++)
                                if (!isinf(r[mo].cost)) fail("found unreachable", m, s, t, cfg);
                            K["unreachable"]++;
                            if (r[0].late == 0) K["unreachable certified"]++;
                            continue;
                        }
                        if (isinf(r[0].cost)) K[key + " none"]++;
                        else if (!ok(r[0])) K[key + " above"]++;
                        if (W2 == QQ && (isinf(r[0].cost) || cmp(r[0].cost, o.cost) || r[0].late))
                            fail("w=1", m, s, t, cfg);
                        bool cert = !isinf(r[0].lb) && cmp(r[0].lb, o.cost) <= 0;
                        if (!ok(r[0]) && !cert) fail("certificate", m, s, t, cfg);
                        for (int mo = 1; mo < 8; mo++) {
                            if (!ok(r[mo])) fail("repair", m, s, t, cfg);
                            int lim = mo == 5            ? 3
                                      : mo == 6          ? 4
                                      : mo == 7          ? 1000000
                                      : mo > 1           ? 2
                                      : (ip && var == 0) ? 5
                                                         : 9;
                            if (r[mo].maxexp > lim) fail("expansions", m, s, t, cfg);
                            if (mo == 5 && r[mo].maxexp == 3) K[key + " K=1 thrice"]++;
                            if (mo > 1 && mo < 5 && r[mo].maxexp == 2)
                                K[key + (mo == 4 ? " lazy twice" : " fls twice")]++;
                        }
                        if (r[2].expanded != r[3].expanded || cmp(r[2].cost, r[3].cost) ||
                            r[2].scanned != r[3].scanned)
                            K[key + " lean differs from fls"]++;
                        if (r[0].late == 0 &&
                            (r[4].expanded != r[0].expanded || r[3].expanded != r[0].expanded))
                            fail("no late but different", m, s, t, cfg);
                    }
            }
        }
    }
    printf("generator %d maps %d BAD %ld\n", gen, N, bad);
    for (auto& a : K)
        printf("  %-32s %ld\n", a.first.c_str(), a.second);
}
