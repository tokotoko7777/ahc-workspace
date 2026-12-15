#!/usr/bin/env python3
from pathlib import Path
import sys
p=Path(__file__).resolve().parent
s=Path(sys.argv[1]).read_text()
assert s.count('  struct Window {')==1
s=s.replace('  struct Window {',(p/'anchor.inc').read_text()+'  struct Window {')
s=s.replace('  if(a.size()<best.size())best=a;','''  Problem::AnchorStats anchor;
  if(a.size()<best.size())best=a;
  if(Clock::now()<stop){
     auto end=Clock::now()+chrono::milliseconds(95);
     auto v=p.anchor_lending(a,min(stop,end),anchor);
     if(v.size()<a.size())a=move(v);
     if(a.size()<best.size())best=a;
  }''',1)
s=s.replace('      <<" forest_solved=', '''      <<" valuable_arcs="<<anchor.valued<<" anchor_tried="<<anchor.tried<<" anchor_kept="<<anchor.wins<<" anchor_gain="<<anchor.gain
      <<" forest_solved=''')
Path(sys.argv[2]).write_text(s)
