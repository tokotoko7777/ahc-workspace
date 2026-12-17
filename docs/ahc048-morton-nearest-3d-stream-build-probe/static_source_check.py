#!/usr/bin/env python3
"""Only source text/provenance checks. No C++/process/clock/official paths."""
from hashlib import sha256
from pathlib import Path
import ast
import json

d=Path(__file__).resolve().parent
v=(d/'pinned/unchanged-morton-nearest-3d.hpp').read_text()
n=(d/'morton-feed-probe.hpp').read_text()
cpp=(d/'feed_probe_fixed.cpp').read_text()
for p in sorted(d.glob('*.py')): ast.parse(p.read_text())
assert sha256(v.encode()).hexdigest()=='dbff92fc6d54c3975f267f1e4d58db57158cffdaa38908ff3d99a383df96d88d'

def segment(s,a,b): return s[s.index(a):s.index(b,s.index(a))]
geometry=segment(v,'  static bool point_in_range','\n public:\n  MortonNearest3D()')
assert geometry==segment(n,'  static bool point_in_range','\n public:\n  MortonNearest3D()')
tail=segment(v,'      m.boundary(Morton3DPhase::tiles);','}  // namespace ahc')
assert tail==segment(n,'      m.boundary(Morton3DPhase::tiles);','}  // namespace ahc_feed_probe')
assert 'namespace ahc_feed_probe' in n and 'namespace ahc_feed_probe' not in v
assert '#include "pinned/unchanged-morton-nearest-3d.hpp"' in cpp
assert 'std::chrono' not in n+cpp and 'clock_gettime' not in n+cpp
assert n.count('if constexpr (fused) count(i,x);')==1
assert n.count('for (Id i=0;i<seen;++i) count(i,rows[i]);')==1
assert n.count('return Status::shadow_bounds_mismatch;')==1
assert n.index('if (!point_in_range(x.p))') < n.index('if constexpr (fused) count')
assert n.index('if (observed_lo!=lo') < n.index('m.boundary(Morton3DPhase::prefix);')
assert '#pragma GCC optimize("O3")' in cpp
assert '--fixed-qa-only' in cpp and 'system(' not in cpp
print(json.dumps({'status':'static source checks only, not compiled/run',
                  'geometry_search_unchanged':True,'tile_merge_publish_search_segment_unchanged':True,
                  'old_header_byte_identical':True,'clock_implementation':False},sort_keys=True,indent=2))
