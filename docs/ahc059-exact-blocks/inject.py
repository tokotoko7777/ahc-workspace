"""Produce a single-file variant from the frozen single-file baseline."""
from pathlib import Path
import sys

base, polish = (Path(x).read_text() for x in sys.argv[1:])
assert base.count("\nint main() {")==1 and base.count("    problem.emit(route);")==1
base=base.replace("\nint main() {","\n"+polish+"\nint main() {")
base=base.replace("    auto route=problem.improve",'''#ifndef AHC059_POLISH_MODE
#define AHC059_POLISH_MODE 0
#endif
    if constexpr(AHC059_POLISH_MODE!=0) {
        std::vector<int> frozen{problem.start};
        std::vector<bool> seen(problem.c);
        for(int i=0;i<problem.c;++i) {
            int x;
            if(!(std::cin>>x)||x<0||x>=problem.c||seen[x]) return 2;
            seen[x]=true;frozen.push_back(x);
        }
        frozen.push_back(problem.finish);
        polish(problem,frozen,deadline,AHC059_POLISH_MODE==2);
        problem.emit(frozen);
        return 0;
    }
    auto route=problem.improve''',1)
print(base,end="")
