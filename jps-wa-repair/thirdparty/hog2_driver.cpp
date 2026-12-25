// runs HOG2's JPS class (unchanged) on all instances of scenario files. usage: drv2 <map> <weights comma> <scen files...>   row: file idx w found cost expanded
#include "Map.h"
#include "Map2DEnvironment.h"
#include "JPS.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
int main(int c, char** v) {
    Map m(v[1]); MapEnvironment env(&m); env.SetEightConnected(); std::vector<double> ws; { std::stringstream ss(v[2]); std::string x; while (std::getline(ss, x, ',')) ws.push_back(atof(x.c_str())); }
    std::vector<JPS*> js; for (double w : ws) { js.push_back(new JPS(&m)); js.back()->SetWeight(w); }
    for (int f = 3; f < c; f++) { std::ifstream in(v[f]); std::string l; std::getline(in, l); int idx = 0;
        while (std::getline(in, l)) { std::istringstream ss(l); int b, W, H; std::string mn; xyLoc s, g; int sx, sy, gx, gy; double opt; if (!(ss >> b >> mn >> W >> H >> sx >> sy >> gx >> gy >> opt)) continue; s.x = sx; s.y = sy; g.x = gx; g.y = gy; int id = idx++; if (sx == gx && sy == gy) continue;
            for (size_t k = 0; k < ws.size(); k++) { std::vector<xyLoc> p; JPS& j = *js[k]; j.InitializeSearch(&env, s, g, p); while (!j.DoSingleSearchStep(p)) if (j.GetNumOpenItems() == 0) { break; }
                double len = 0; for (size_t i = 1; i < p.size(); i++) len += env.HCost(p[i - 1], p[i]); printf("%d %d %g %d %.4f %llu\n", f - 2, id, ws[k], !p.empty(), len, (unsigned long long)j.GetNodesExpanded()); } } } }
