#!/usr/bin/env python3
"""Build the fixed cost comparator from the public 3cbfb52d baseline source."""
from pathlib import Path
import sys
base=Path(sys.argv[1]).read_text()
old='const int samples=26*min(6,T-1-t)/h;'
assert base.count(old)==1
code=base.replace(old,'const int samples=40*min(6,T-1-t)/h;')
code=code.replace('struct Rng {','int measured_samples=0,measured_placements=0;\nstruct Rng {')
code=code.replace('array<int,horizon> ranks{};','++measured_samples;measured_placements+=4*h;\n        array<int,horizon> ranks{};')
old_tail='    cout<<D[d]<<endl;\n  }\n}\n#endif'
assert code.count(old_tail)==1
code=code.replace(old_tail,'    cout<<D[d]<<endl;\n  }\n  cerr<<"sampled="<<measured_samples<<" placements="<<measured_placements<<\'\\n\';\n}\n#endif')
Path(sys.argv[2]).write_text(code)

