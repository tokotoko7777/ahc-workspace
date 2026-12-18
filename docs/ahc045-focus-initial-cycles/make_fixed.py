#!/usr/bin/env python3
"""Time surrogate used only to distinguish logic from wall-clock perturbation."""
from pathlib import Path
from hashlib import sha256
import argparse
p=argparse.ArgumentParser()
p.add_argument('code',type=Path);p.add_argument('out',type=Path)
p.add_argument('--tick',type=int,default=89)
p.add_argument('--extract',action='store_true')
a=p.parse_args()
assert 1<=a.tick<=1000
s=a.code.read_text()
def patch(x,y):
    global s
    assert s.count(x)==1,x
    s=s.replace(x,y)
patch('using Clock = std::chrono::steady_clock;', r'''struct Clock {
  using time_point=std::chrono::steady_clock::time_point;
  inline static int64_t ticks=0;
  static time_point now() { ticks+=FIXED_TICK_US;return time_point(std::chrono::microseconds(ticks)); }
};'''.replace('FIXED_TICK_US',str(a.tick)))
if 'EARLY_RECUT_MODE' in s:
    patch('    const int reuse_ms=early_recut045::run(model,group,known);',
          '    const auto prefix_tick=certified_mst::Clock::ticks;\n'
          '    early_recut045::run(model,group,known);\n'
          '    certified_mst::Clock::ticks=prefix_tick;\n'
          '    const int reuse_ms=0;')
if a.extract:
    patch('    const int strict_q=model.budget;',
          '    for(auto& a:group){for(int x:a)std::cout<<x<<\' \';std::cout<<\'\\n\';}\n'
          '    return 0;\n    const int strict_q=model.budget;')
a.out.write_text(s)

