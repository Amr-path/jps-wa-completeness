# Runs of public libraries

**HOG2** (https://github.com/nathansttt/hog2, commit af9d42d). `hog2_driver.cpp` calls the unchanged JPS class
(`grids/JPS.cpp`) on every instance of the given scenario files; the weight is set with `SetWeight`. Compile it together
with the HOG2 sources that it includes. One row per run: file, instance, weight, path found, cost, expansions.

**warthog** (https://github.com/ShortestPathLab/warthog-jps, version 0.6.2, commit eb3ee23). `warthog_weight.patch` adds one
line to `apps/jps.cpp`, which passes the weight in the environment variable `JPS_WEIGHT` to the library. The option
`--alg jps` is the version TP and `--alg jpsP` the version IP, both with the visibility test described in Section 4 of the paper.
