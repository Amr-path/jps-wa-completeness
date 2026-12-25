// no_holes_exhaustive.cpp: exhaustive test of Corollary 5.8, without using the programs in src/.
// For every grid of the given size and every start, all JPS paths from the start are followed move by move.
// The successor directions are written directly from Section 3 (cc = 0) and Appendix D (cc = 1) of the paper.
// If a cell is reached twice, two cells are joined by two JPS paths. usage: no_holes_exhaustive <columns>
// <rows> <cc 0/1> [1: test the grids with holes instead]        (columns * rows <= 25, columns, rows <= 8)
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
static int W, H;
static bool cc;
// directions 0..7 = N, NE, E, SE, S, SW, W, NW; even = straight, odd = diagonal
static const int DX[8] = {0, 1, 1, 1, 0, -1, -1, -1}, DY[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
static uint8_t F[10][10];  // free cells, F[row][column], with a frame of blocked cells

static bool legal(int x, int y, int d) {
    int X = x + DX[d], Y = y + DY[d];
    if (!F[Y][X]) return false;
    if (d % 2 == 1 && !cc) return F[y][X] && F[Y][x];
    return true;
}

static int direction(int dx, int dy) {
    static const int T[3][3] = {{7, 0, 1}, {6, -1, 2}, {5, 4, 3}};
    return T[dy + 1][dx + 1];
}

// successor directions of the cell (x,y) reached in direction d
static int succ(int x, int y, int d, int* o) {
    int n = 0, a = DX[d], b = DY[d];
    o[n++] = d;
    if (d % 2 == 1) {
        o[n++] = direction(a, 0);
        o[n++] = direction(0, b);
        if (cc) {
            if (!F[y][x - a] && F[y + b][x - a]) o[n++] = direction(-a, b);
            if (!F[y - b][x] && F[y - b][x + a]) o[n++] = direction(a, -b);
        }
        return n;
    }
    for (int c = -1; c <= 1; c += 2) {
        int sx = a ? 0 : c, sy = a ? c : 0;  // the step to the side c
        if (!cc && !F[y - b + sy][x - a + sx] && F[y + sy][x + sx]) {
            o[n++] = direction(sx, sy);
            o[n++] = direction(a + sx, b + sy);
        }
        if (cc && !F[y + sy][x + sx] && F[y + b + sy][x + a + sx]) o[n++] = direction(a + sx, b + sy);
    }
    return n;
}

// a blocked cell that is not joined to the frame by blocked cells sharing an edge or (cc = 0) a corner
static bool has_hole() {
    uint8_t seen[10][10] = {};
    int todo[100], k = 0;
    for (int y = 0; y <= H + 1; y++)
        for (int x = 0; x <= W + 1; x++)
            if (!x || !y || x > W || y > H) {
                seen[y][x] = 1;
                todo[k++] = y * 10 + x;
            }
    while (k) {
        int q = todo[--k], x = q % 10, y = q / 10;
        for (int d = 0; d < 8; d += cc ? 2 : 1) {
            int X = x + DX[d], Y = y + DY[d];
            if (X < 0 || Y < 0 || X > W + 1 || Y > H + 1 || seen[Y][X] || F[Y][X]) continue;
            seen[Y][X] = 1;
            todo[k++] = Y * 10 + X;
        }
    }
    for (int y = 1; y <= H; y++)
        for (int x = 1; x <= W; x++)
            if (!F[y][x] && !seen[y][x]) return true;
    return false;
}

// true if some cell is reached twice from the start (sx,sy); the start itself counts as reached
static bool reached_twice(int sx, int sy, unsigned long long& arrivals) {
    uint8_t reached[10][10] = {};
    int todo[400], k = 0;  // (row * 10 + column) * 8 + direction
    reached[sy][sx] = 1;
    for (int d = 0; d < 8; d++)
        if (legal(sx, sy, d)) todo[k++] = ((sy + DY[d]) * 10 + sx + DX[d]) * 8 + d;
    while (k) {
        int q = todo[--k], d = q % 8, x = q / 8 % 10, y = q / 80;
        arrivals++;
        if (reached[y][x]) return true;
        reached[y][x] = 1;
        int o[8], n = succ(x, y, d, o);
        for (int i = 0; i < n; i++)
            if (legal(x, y, o[i])) todo[k++] = ((y + DY[o[i]]) * 10 + x + DX[o[i]]) * 8 + o[i];
    }
    return false;
}

int main(int c, char** v) {
    if (c < 4) return 1;
    W = atoi(v[1]);
    H = atoi(v[2]);
    cc = atoi(v[3]);
    bool holes = c > 4 && atoi(v[4]);
    if (W * H > 25 || W > 8 || H > 8) return 1;
    unsigned long long grids = 0, arrivals = 0, twice = 0;
    for (uint32_t m = 0; m < 1u << (W * H); m++) {
        memset(F, 0, sizeof F);
        for (int i = 0; i < W * H; i++) F[i / W + 1][i % W + 1] = m >> i & 1;
        if (has_hole() != holes) continue;
        grids++;
        bool bad = false;
        for (int y = 1; y <= H && !bad; y++)
            for (int x = 1; x <= W && !bad; x++)
                if (F[y][x]) bad = reached_twice(x, y, arrivals);
        twice += bad;
    }
    printf(
        "%d x %d, cc %d, grids %s holes: %llu, ends of JPS paths from all starts: %llu, grids with two JPS "
        "paths between two cells: %llu\n",
        W, H, cc, holes ? "with" : "without", grids, arrivals, twice);
}
