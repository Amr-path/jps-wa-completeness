// holes_in_maps.cpp: number of holes of a map, that is, of groups of blocked cells (joined through edges or
// corners) that are not joined to the outside of the map. Corollary 5.8 applies to the maps without holes.
// usage: holes_in_maps <map> [<map> ...]
#include "jps_wa.hpp"
int main(int c, char** v) {
    for (int f = 1; f < c; f++) {
        Map m;
        if (!load_map(v[f], m)) continue;
        int W = m.W + 2, H = m.H + 2, groups = 0;  // with a frame of blocked cells, which is the first group
        std::vector<char> seen(W * H, 0);
        auto blocked = [&](int x, int y) { return !m.fr(x - 1, y - 1); };
        for (int s = 0; s < W * H; s++) {
            if (seen[s] || !blocked(s % W, s / W)) continue;
            groups++;
            std::vector<int> todo{s};
            seen[s] = 1;
            while (!todo.empty()) {
                int n = todo.back();
                todo.pop_back();
                int x = n % W, y = n / W;
                for (int d = 0; d < 8; d++) {
                    int a = x + DX[d], b = y + DY[d];
                    if (a < 0 || b < 0 || a >= W || b >= H || seen[b * W + a] || !blocked(a, b)) continue;
                    seen[b * W + a] = 1;
                    todo.push_back(b * W + a);
                }
            }
        }
        printf("%s %d\n", v[f], groups - 1);
    }
}
