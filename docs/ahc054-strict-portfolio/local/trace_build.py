#!/usr/bin/env python3
from pathlib import Path
here=Path(__file__).resolve().parent
old=(here/'replay.cpp').read_text()
needle='      bool wall=false;'
old=old.replace(needle,needle+'\n      vector<pair<int,int>> changed;')
old=old.replace('if(!seen[u]){seen[u]=1;wall|=grid[u]!=0;}',
                'if(!seen[u]){seen[u]=1;wall|=grid[u]!=0;if(protocol)changed.push_back({u,grid[u]!=0?2:1});}')
needle='      if(seen[T]){'
old=old.replace(needle,
'''      if(protocol) {
        auto dump=[&](int v){return (v/W-1)*n+v%W-1;};
        cerr<<"P "<<moves<<' '<<dump(pos);
        for(auto [u,k]:changed)cerr<<' '<<dump(u)<<':'<<k;
        cerr<<'\\n';
      }
'''+needle)
old=old.replace('    int spine_distance=-1,flow_changes=0;','    const bool protocol=bool(getenv("AHC054_REPLAY_PROTOCOL"));\n    int spine_distance=-1,flow_changes=0;')
(here/'replay-trace.cpp').write_text(old)
