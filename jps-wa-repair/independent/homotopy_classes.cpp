// homotopy_classes.cpp: test of Theorem 5.7, without using the programs in src/.
// On random grids with holes, all homotopy classes of legal move sequences from a random start that contain a
// sequence of cost at most B are listed with their least costs (Dijkstra on pairs of a cell and a class), and
// all JPS paths of cost at most B are followed. Every class must contain exactly one JPS path, and this path
// must have the least cost of its class. A class is represented by the word of its crossings with rays: from
// one cell of every hole a ray runs to the east, slightly below the row of this cell, at a different height
// for every hole. A crossing towards the south is written a, b, c, ... and towards the north A, B, C, ...;
// neighbouring letters aA, Aa cancel. Two sequences with the same ends are homotopic if and only if their
// reduced words are equal. usage: homotopy_classes <seed> <number of grids> <largest side> <B> <cc 0/1>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <queue>
#include <random>
#include <string>
#include <vector>
using std::string;
using std::vector;
static int W, H;
static bool cc;
// directions 0..7 = N, NE, E, SE, S, SW, W, NW; even = straight, odd = diagonal
static const int DX[8] = {0, 1, 1, 1, 0, -1, -1, -1}, DY[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
static vector<char> F;
static bool is_free(int x, int y) { return x >= 0 && y >= 0 && x < W && y < H && F[y * W + x]; }

static bool legal(int x, int y, int d) {
    int X = x + DX[d], Y = y + DY[d];
    if (!is_free(X, Y)) return false;
    if (d % 2 == 1 && !cc) return is_free(X, y) && is_free(x, Y);
    return true;
}

static int direction(int dx, int dy) {
    static const int T[3][3] = {{7, 0, 1}, {6, -1, 2}, {5, 4, 3}};
    return T[dy + 1][dx + 1];
}

// successor directions of the cell (x,y) reached in direction d (Section 3 for cc = 0, Appendix D for cc = 1)
static int succ(int x, int y, int d, int* o) {
    int n = 0, a = DX[d], b = DY[d];
    o[n++] = d;
    if (d % 2 == 1) {
        o[n++] = direction(a, 0);
        o[n++] = direction(0, b);
        if (cc) {
            if (!is_free(x - a, y) && is_free(x - a, y + b)) o[n++] = direction(-a, b);
            if (!is_free(x, y - b) && is_free(x + a, y - b)) o[n++] = direction(a, -b);
        }
        return n;
    }
    for (int c = -1; c <= 1; c += 2) {
        int sx = a ? 0 : c, sy = a ? c : 0;  // the step to the side c
        if (!cc && !is_free(x - a + sx, y - b + sy) && is_free(x + sx, y + sy)) {
            o[n++] = direction(sx, sy);
            o[n++] = direction(a + sx, b + sy);
        }
        if (cc && !is_free(x + sx, y + sy) && is_free(x + a + sx, y + b + sy))
            o[n++] = direction(a + sx, b + sy);
    }
    return n;
}

struct Hole {
    int x, y;
    double eps;  // the ray starts at (x, y + eps) and runs to the east, 0 < eps < 1
};
static vector<Hole> holes;

// groups of blocked cells joined through edges or (cc = 0) corners that do not touch the border of the grid
static void find_holes() {
    vector<char> seen(W * H, 0);
    holes.clear();
    for (int s = 0; s < W * H; s++) {
        if (F[s] || seen[s]) continue;
        vector<int> todo{s};
        seen[s] = 1;
        bool outside = false;
        while (!todo.empty()) {
            int n = todo.back(), x = n % W, y = n / W;
            todo.pop_back();
            if (!x || !y || x == W - 1 || y == H - 1) outside = true;
            for (int d = 0; d < 8; d += cc ? 2 : 1) {
                int X = x + DX[d], Y = y + DY[d];
                if (X < 0 || Y < 0 || X >= W || Y >= H || F[Y * W + X] || seen[Y * W + X]) continue;
                seen[Y * W + X] = 1;
                todo.push_back(Y * W + X);
            }
        }
        if (!outside) holes.push_back({s % W, s / W, 0});
    }
    for (size_t i = 0; i < holes.size(); i++) holes[i].eps = 0.1 + 0.8 * (i + 1) / (holes.size() + 1);
}

// adds the crossings of the move from (x,y) in direction d to the reduced word
static void cross(int x, int y, int d, string& word) {
    if (!DY[d]) return;
    bool south = DY[d] > 0;
    int row = std::min(y, y + DY[d]);  // the move joins the rows row and row + 1
    double top = south ? x : x + DX[d], bottom = south ? x + DX[d] : x;
    vector<std::pair<double, int>> hit;
    for (size_t i = 0; i < holes.size(); i++)
        if (holes[i].y == row && top + holes[i].eps * (bottom - top) > holes[i].x)
            hit.push_back({south ? holes[i].eps : -holes[i].eps, (int)i});
    std::sort(hit.begin(), hit.end());
    for (auto& h : hit) {
        char letter = (char)((south ? 'a' : 'A') + h.second),
             inverse = (char)((south ? 'A' : 'a') + h.second);
        if (!word.empty() && word.back() == inverse) word.pop_back();
        else word.push_back(letter);
    }
}

typedef std::pair<int, int> Cost;  // (a,b) stands for a + b*sqrt(2)
static double val(Cost c) { return c.first + c.second * std::sqrt(2.0); }
static Cost add(Cost c, int d) {
    return d % 2 == 0 ? Cost(c.first + 1, c.second) : Cost(c.first, c.second + 1);
}
typedef std::pair<int, string> Class;  // last cell and reduced word

int main(int c, char** v) {
    if (c < 6) return 1;
    std::mt19937 rng(atoi(v[1]));
    int N = atoi(v[2]), S = atoi(v[3]);
    double B = atof(v[4]) + 1e-9;
    cc = atoi(v[5]);
    long grids = 0, nholes = 0, classes = 0, paths = 0, twice = 0, without = 0, dearer = 0;
    for (int it = 0; it < N; it++) {
        W = 3 + rng() % (S - 2);
        H = 3 + rng() % (S - 2);
        F.assign(W * H, 1);
        int blocked = 5 + rng() % 45;
        for (auto& f : F) f = (int)(rng() % 100) >= blocked;
        find_holes();
        if (holes.empty() || holes.size() > 20) continue;
        grids++;
        nholes += holes.size();
        for (int q = 0; q < 3; q++) {
            int s, tries = 0;
            do s = rng() % (W * H);
            while (!F[s] && ++tries < 1000);
            if (!F[s]) break;
            // least costs of all classes
            std::map<Class, Cost> least;
            typedef std::pair<double, std::pair<Class, Cost>> Entry;
            std::priority_queue<Entry, vector<Entry>, std::greater<Entry>> open;
            least[{s, ""}] = {0, 0};
            open.push({0.0, {{s, ""}, {0, 0}}});
            while (!open.empty()) {
                Entry e = open.top();
                open.pop();
                const Class& k = e.second.first;
                if (least[k] != e.second.second) continue;
                int x = k.first % W, y = k.first / W;
                for (int d = 0; d < 8; d++) {
                    if (!legal(x, y, d)) continue;
                    Cost g = add(e.second.second, d);
                    if (val(g) > B) continue;
                    Class n{(y + DY[d]) * W + x + DX[d], k.second};
                    cross(x, y, d, n.second);
                    auto f = least.find(n);
                    if (f == least.end() || val(g) < val(f->second) - 1e-9) {
                        least[n] = g;
                        open.push({val(g), {n, g}});
                    }
                }
            }
            classes += least.size();
            // all JPS paths; the empty path belongs to the class of the start with the empty word
            struct Path {
                int cell, dir;
                Cost g;
                string word;
            };
            std::map<Class, int> count;
            count[{s, ""}] = 1;
            paths++;
            vector<Path> todo;
            auto go = [&](const Path& p, int d) {
                int x = p.cell % W, y = p.cell / W;
                if (!legal(x, y, d) || val(add(p.g, d)) > B) return;
                Path n{(y + DY[d]) * W + x + DX[d], d, add(p.g, d), p.word};
                cross(x, y, d, n.word);
                todo.push_back(n);
            };
            for (int d = 0; d < 8; d++) go({s, 0, {0, 0}, ""}, d);
            while (!todo.empty()) {
                Path p = todo.back();
                todo.pop_back();
                paths++;
                twice += count[{p.cell, p.word}]++ > 0;
                auto f = least.find({p.cell, p.word});
                dearer += f == least.end() || f->second != p.g;
                int o[8], n = succ(p.cell % W, p.cell / W, p.dir, o);
                for (int i = 0; i < n; i++) go(p, o[i]);
            }
            for (auto& k : least) without += !count.count(k.first);
        }
    }
    printf(
        "cc %d seed %s: %ld grids with %.1f holes on average, classes of cost at most %s: %ld, JPS paths: "
        "%ld, classes with two JPS paths: %ld, "
        "without a JPS path: %ld, JPS paths that are not cheapest in their class: %ld\n",
        cc, v[1], grids, (double)nholes / grids, v[4], classes, paths, twice, without, dearer);
}
