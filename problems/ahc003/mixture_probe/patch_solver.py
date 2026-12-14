#!/usr/bin/env python3
"""Inject the probe into public frozen 0d42..., preserving previous defaults."""
import pathlib, sys
base=pathlib.Path(sys.argv[1]).read_text()
def add_before(find, add):
    global base
    if base.count(find)!=1:
        raise ValueError(f"wrong source anchor {find!r}: {base.count(find)}")
    base=base.replace(find,add+find)
base='#pragma GCC optimize("O3")\n'+base
add_before('    for (int turn = 0; turn < 1000; ++turn) {',
'''#ifdef AHC003_PROBE_ARM
    route_probe::Counters probe_stat;
#endif
''')
add_before('        if (turn < straight_start) {',
'''#ifdef AHC003_PROBE_ARM
        if (turn < 140 && turn % 2 == 0 && turn >= straight_start && mixture && !locked &&
            std::chrono::steady_clock::now() - start < std::chrono::milliseconds(500)) {
            const auto probe_start=std::chrono::steady_clock::now();
            route_probe::Path pth{std::move(moves),std::move(edges)};
            route_probe::choose(sr*SIDE+sc,tr*SIDE+tc,turn,grid,model,*split_model,
                         1./(1.+std::exp(-model_log_odds)),pth,probe_stat);
            std::tie(moves,edges)=std::move(pth);
            probe_stat.extra_sec+=std::chrono::duration<double>(
                std::chrono::steady_clock::now()-probe_start).count();
        }
#endif
''')
add_before('int main(int argc, char **argv) {',
'''#ifdef AHC003_PROBE_ARM
#include "route_probe.hpp"
#endif
''')
add_before('              << ",\\"cpu_seconds\\":"',
'''#ifdef AHC003_PROBE_ARM
              << ",\\"scheduled\\":" << probe_stat.scheduled
              << ",\\"uncertain\\":" << probe_stat.uncertain
              << ",\\"opposed\\":" << probe_stat.opposed
              << ",\\"eligible\\":" << probe_stat.eligible
              << ",\\"would_fixed\\":" << probe_stat.would_fixed
              << ",\\"would_tempered\\":" << probe_stat.would_tempered
              << ",\\"objectives_disagree\\":" << probe_stat.objectives_disagree
              << ",\\"override_path\\":" << probe_stat.override_path
              << ",\\"first_divergent_turn\\":" << probe_stat.first_divergent_turn
              << ",\\"extra_sec\\":" << probe_stat.extra_sec
              << ",\\"modified_predicted_cost\\":" << probe_stat.modified_predicted_cost
#endif
''')
sys.stdout.write(base)
