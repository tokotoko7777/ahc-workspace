"""Generate a standalone C++23 experiment from the bundled public AHC019 incumbent."""
from pathlib import Path
import sys

base,inc,out=(Path(p) for p in sys.argv[1:])
s=base.read_text()
def inject(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b,1)
inject('#pragma GCC optimize("O3")\n#include <algorithm>', '''#pragma GCC optimize("O3")
#include <cassert>
#include <cmath>
#include <cstdint>
#include <algorithm>''')
inject("using cube_rotations::Point;", """#ifndef AHC019_ARM
#define AHC019_ARM 2
#endif
using cube_rotations::Point;""")
inject("#ifdef AHC019_REBUILD_BLOCKS\nvoid retain_blocks",
       inc.read_text()+"\n#ifdef AHC019_REBUILD_BLOCKS\nvoid retain_blocks")
inject("Answer solve_blocks(const Puzzle& p,const Answer& upper) {",
       "Answer solve_blocks(const Puzzle& p,const Answer& upper,Counters& stats) {")
inject("        if(restart==15) stop=std::chrono::steady_clock::now()+std::chrono::milliseconds(200);",
       """        if(restart==15) {
            stats.warm=fingerprint(best);
            stop=std::chrono::steady_clock::now()+std::chrono::milliseconds(AHC019_ARM==0?200:1000);
        }""")
inject("""        Answer now(p.n);Fill need(p);
#ifdef AHC019_REBUILD_BLOCKS
        if(restart>=15 && restart%7!=0) retain_blocks(p,best,now,need,rng,restart);
#endif""",
       """        Answer now(p.n);Fill need(p);
        ++stats.trials;
        bool grew=false;
#ifdef AHC019_REBUILD_BLOCKS
        if(restart>=15 && restart%7!=0) {
            ++stats.anchored;
            retain_blocks(p,best,now,need,rng,restart);
            if constexpr(AHC019_ARM==2) if(restart%3==1 && now.used>0)
                grew=absorb(p,now,need,stop,stats);
        }
#endif""")
inject("""        if(now.cost<best.cost) best=std::move(now);""",
       """        if(now.cost<best.cost) {
            best=std::move(now);
            stats.grew_bests+=grew;
        }""")
inject("""    return best;
}
#endif

int main()""","""    if(stats.warm==0) stats.warm=fingerprint(best);
    return best;
}
#endif

#ifndef AHC019_NO_MAIN
int main()""")
inject("""    Answer ans(p.n);
    finish(p,Fill(p),ans);""","""    Answer ans(p.n);
    Counters stats;
    finish(p,Fill(p),ans);""")
inject("""    ans=solve_blocks(p,ans);
#endif
    std::cout<<ans.used""","""    ans=solve_blocks(p,ans,stats);
#endif
    balance_output(p,ans,stats,AHC019_ARM!=0);
#ifdef AHC019_STATS
    std::cerr<<stats.warm<<' '<<stats.trials<<' '<<stats.anchored<<' '<<stats.growth_arms<<' '
             <<stats.frame_matches<<' '<<stats.prefixes<<' '<<stats.blocked<<' '<<stats.commits<<' '
             <<stats.voxels<<' '<<stats.grew_bests<<' '<<stats.original_unmatched<<' '
             <<stats.final_unmatched<<'\\n';
#endif
    std::cout<<ans.used""")
s+="#endif  // AHC019_NO_MAIN\n"
out.write_text(s)
