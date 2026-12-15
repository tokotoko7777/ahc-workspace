#!/usr/bin/env python3
"""Make the single-file study from the frozen own incumbent and a small extension."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parent
cpp=(root/"incumbent.cpp").read_text()
ext=(root/"window.hpp").read_text().replace("#pragma once\n","")
add=r'''
#ifndef AHC050_WINDOW_ARM
#define AHC050_WINDOW_ARM 4
#endif
#ifndef AHC050_WINDOW_MAX_PASSES
#define AHC050_WINDOW_MAX_PASSES 1024
#endif
#ifndef AHC050_WINDOW_LIBRARY_ONLY
int main() {
'''
assert cpp.count("int main() {")==1
cpp=cpp.replace("int main() {",ext+"\n"+add,1)
insert=r'''
#if AHC050_WINDOW_ARM==2 || AHC050_WINDOW_ARM==4
    const double reference=answer.expected;
    const auto hash=[](const std::vector<int>& s) {
        uint64_t h=0xcbf29ce484222325ULL;
        for(uint64_t v:s) h=(h^v)*0x100000001b3ULL;
        return h;
    };
    const auto ref_signature=hash(answer.placements);
    exact_window::Meter met;
    int i2=0,i4=0,stale=0;
    constexpr std::array<int,4> offsets{0,2,1,3};
    for(int pass=0;pass<AHC050_WINDOW_MAX_PASSES && Clock::now()<deadline && stale<(AHC050_WINDOW_ARM==4?6:2);++pass) {
        const bool four=AHC050_WINDOW_ARM==4 && pass%3!=2;
        auto fed=exact_window::sweep(n,wall,answer.placements,four?4:2,
                              four?offsets[i4++%4]:i2++%2,deadline,met);
        ++met.sweeps;
        if(fed.expected>answer.expected+exact_window::eps) {
            answer={fed.expected,std::move(fed.path)};stale=0;
        } else ++stale;
        if(met.cut)break;
    }
#ifdef AHC050_WINDOW_DIAG
    std::cerr << "Window " << std::llround(reference*1e6/(n*n-m-1)) << ' ' << ref_signature
              << ' ' << met.sweeps << ' ' << met.cut << ' ' << met.w2 << ' ' << met.w4
              << ' ' << met.p2 << ' ' << met.p4 << ' ' << met.accept2 << ' ' << met.accept4
              << ' ' << met.escape4 << ' ' << met.moved34 << ' ' << met.gain
              << ' ' << met.gain4 << ' ' << met.gain_escape << '\n';
#endif
#endif
'''
key="    for(int v:answer.placements) std::cout"
assert cpp.count(key)==1
cpp=cpp.replace(key,insert+"\n"+key,1)+"\n#endif\n"
Path(sys.argv[1]).write_text(cpp)
