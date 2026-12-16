#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('base',type=Path);p.add_argument('out',type=Path)
p.add_argument('--mode',type=int,choices=(0,1,2,3),default=2)
p.add_argument('--reserve',type=int,default=58)
a=p.parse_args()
root=Path(__file__).resolve().parent
header=(root/'library/reverse_planting.hpp').read_text().replace('#pragma once\n','',1)
part=(root/'inventory_retime.part').read_text()
s=a.base.read_text()
at=s.index('#ifndef AHC023_GATE_TEST_ONLY\nint main() {')
x=f'#define INVENTORY_MODE {a.mode}\n#define INVENTORY_TIME {a.reserve if a.mode else 0}\n'
s=s[:at]+header+'\n'+part+'\n'+s[at:]
stop='    const auto stop=gate_lns::Clock::now()+std::chrono::milliseconds(A23_TOTAL);'
assert s.count(stop)==1
s=s.replace(stop,'''    const auto hard=gate_lns::Clock::now()+std::chrono::milliseconds(A23_TOTAL);
    const auto stop=hard-std::chrono::milliseconds(INVENTORY_TIME);''')
out='    std::cerr<<"area="<<diag.raw<<\'\\n\';'
assert s.count(out)==1
s=s.replace(out,'''    const auto extra=inventory_retime::improve(root,t,crops,adj,result,
        hard-std::chrono::milliseconds(6),INVENTORY_MODE);
    std::cerr<<" inv_gain="<<extra.gain<<" inv_match="<<extra.matched<<" inv_swaps="<<extra.swaps
        <<" inv_tries="<<extra.tries<<" inv_oracle="<<extra.oracle<<" inv_new="<<extra.retimed
        <<" inv_surprise="<<extra.surprise<<" inv_raw="<<extra.rawGain
        <<" inv_shifted="<<extra.lateMoved<<" inv_options="<<extra.options<<" inv_us="<<extra.us<<' ';
    diag.raw+=extra.gain;
'''+out)
a.out.write_text(x+s)
