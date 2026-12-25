# Jump Point Search under Weighted A* without re-expansions

Programs, grids, scripts and results for the paper *Bounded-Suboptimal Jump Point Search without Re-expansions: Incompleteness
and a Provable Repair* (A. Elshahed and M. K. B. Majahar Ali, School of Mathematical Sciences, Universiti Sains Malaysia).
The paper itself is not part of the repository.

| Folder | Contents |
|---|---|
| `src/` | C++17 programs in exact arithmetic: `jps_wa.hpp` (all searches; start with the comment at the top), `run.cpp` (outcomes and expansions), `timing.cpp` (paired running times), `stress.cpp` (random tests of the theorems), `no_holes.cpp`, `unit_width.cpp`, `late_bound.cpp`, `neighbours.cpp`, `ties.cpp`, `values_of_K.cpp`, `scan_failures.cpp` (cell-closing on complete scenario files), `holes_in_maps.cpp`, `library_ties.cpp` |
| `independent/` | second implementation in Python, written from the text of Carlson, Harabor and Stuckey (SoCS 2024) without using `src/`: `lit.py`; replays of the example in their Figure 2 (`fig2.py`), of the runs in the tables (`table_runs.py`) and of Theorems 4.1 and 4.2 (`theorem_fail.py`, `theorem_ratio.py`, `visibility_target.py`); two C++ tests of the results on JPS paths that do not use `src/` either (`homotopy_classes.cpp`, `no_holes_exhaustive.cpp`) |
| `grids/` | counterexample grids in the Moving AI format with scenario files: `G_24`, `G_25`, `G_30`, `Gprime_24` (target in the freed cell, for programs with a visibility test), `small_22x7`, `detour_L28_D29` (path above the bound), `corner_cutting_12x95` (Proposition 5.9 is false if corners may be cut: IP at w = 1.1), and `dragon_age_2.scen`, the instance of the benchmark set da2 on which IP fails at w = 8, and `warehouse_20.scen`, the example from warehouse-20 in Section 7 |
| `thirdparty/` | driver for HOG2 and patch for warthog |
| `scripts/` | benchmark runs and `tables.py`, which computes the tables and most numbers of the experimental section from the raw results |
| `results/` | raw results, one row per run, and test logs |

## Quick check

    g++ -O3 -march=native -std=c++17 -o run src/run.cpp
    ./run grids/G_25.map grids/G_25.map.scen 1 2 IP 0146

The four rows are cell-closing (column 5 is `0`: no path is found, although start and target lie in one free row),
state-closing, and Algorithm 1 with K = 0 and K = 1. The columns are explained at the top of `src/run.cpp`.

The failure on a map of a game (set `BENCH` as described below):

    ./run $BENCH/maps/da2/lt_gallowscourtyard_n.map grids/dragon_age_2.scen 1 8 IP 0146

The example with a free row on the map warehouse-20:

    ./run $BENCH/maps/mapf/warehouse-20-40-10-2-2.map grids/warehouse_20.scen 1 4 IP 0146

Replays of the runs in the paper with the second implementation:

    cd independent && python3 table_runs.py && python3 theorem_fail.py && python3 theorem_ratio.py

## Results of the paper

| Result | Programs | Data |
|---|---|---|
| Theorem 4.1, Tables 1 and 4, least L for each weight | `independent/theorem_fail.py`, `independent/table_runs.py` | `results/theorem_fail.log`, `results/table_runs.log` |
| Grid with the target in the freed cell (visibility test) | `independent/visibility_target.py` | `results/visibility_target.log` |
| Grids that differ from G_30 in one or two cells | `src/neighbours.cpp 30 2` | `results/neighbours_30_2.log` |
| Theorem 4.2 | `independent/theorem_ratio.py` | `results/theorem_ratio.log` |
| Theorems 5.4 and 6.1, Corollary 5.6, FLS and state-closing on random maps | `src/stress.cpp`, seeds 100-104 (without) and 200-204 (with visibility test) for generators 0-4, 10,000 maps each | `results/stress.log` |
| Proposition 5.5 | `src/late_bound.cpp 7 20000` | `results/late_bound.log` |
| Theorem 5.7 (stated for grids without corner cutting by T. Sui, arXiv:2612.36028) | `independent/homotopy_classes.cpp` with the arguments `11 20000 6 16`, `12 6000 9 16` and `13 1500 14 18`, followed by 0 or 1 (corner cutting) | `results/homotopy_classes.log` |
| Corollary 5.8 | random grids: `src/no_holes.cpp` with the arguments `1 200000 16` and `2 20000 60`, followed by 0 or 1; all grids of 5x5, 6x4 and 8x3 cells: `independent/no_holes_exhaustive.cpp`; benchmark maps: `src/holes_in_maps.cpp`, `scripts/tables.py no_holes` | `results/no_holes.log`, `results/no_holes_exhaustive.log`, `results/other_maps.tar.xz` |
| Proposition 5.9 | `src/unit_width.cpp 1 20000` | `results/unit_width.log` |
| Comparison of the two implementations | `independent/compare.py 2 400`, `independent/fig2.py` | `results/compare.log`, `results/fig2.log` |
| Failures, late arrivals, expansions (Tables 2, 3, 5) | `scripts/run_counts.sh`, `scripts/run_visibility_and_sister_maps.sh`, then `scripts/tables.py failures straight expansions` | `results/counts_*.tar.xz` |
| Failures on all instances of the scenario files | `scripts/run_all_instances.sh`, `scripts/run_other_maps.sh`, then `scripts/tables.py all_instances other_maps` | `results/all_instances.tar.xz`, `results/other_maps.tar.xz` |
| Influence of the tie-breaking rule | `src/ties.cpp` | `results/ties.log` |
| Values of K, WA* with re-expansions | `scripts/run_values_of_K.sh`, then `scripts/tables.py expansions` | `results/values_of_K.tar.xz` |
| Running times (Tables 3 and 5) | `scripts/run_timing.sh`, then `scripts/tables.py cost` | `results/timing.tar.xz` |
| HOG2, warthog | `thirdparty/`, `scripts/tables.py hog2 warthog`; runs with ties: `scripts/library_ties.py` | `results/thirdparty.tar.xz`, `results/dragon_age_2.tar.xz`, `results/warthog_dragon_age_2.log`, `results/library_ties.log` |

The scripts expect the raw results in `out/`:

    for f in results/*.tar.xz; do tar xJf $f; done

The benchmark maps are those of https://movingai.com/benchmarks/ in the layout of the repository `nathansttt/grid_benchmarks`
(commit a76fa90, folders `maps/` and `scenarios/`). Set the variable `BENCH` to the absolute path of that directory. `scripts/tables.py cost` needs numpy; the other
scripts need only Python 3.10 or later, and the programs need a C++17 compiler (the published runs used g++ 13.3).
