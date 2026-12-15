#!/usr/bin/env python3
from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text()
def r(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
r('     int picked=0;vector<Move> prefix;','''     bitset<V> corridor;
     for(auto m:b.ops){corridor[m.p]=true;corridor[ar[m.p][m.d][m.z-1]]=true;}
     int picked=0;vector<Move> prefix;
''')
r('''        const int p=ar[m.p][m.d][m.z-1];
        if(picked<2||picked+g[p]>=8||p==ha||p==hb||member[p])continue;
        if(i%2!=0&&a.ops.size()>=14)continue;
        // B may borrow this higher tower, but must leave it untouched.''','''
        const int at0=ar[m.p][m.d][m.z-1];
        if(picked<2||at0==ha)continue;
        if(i%2!=0&&a.ops.size()>=14)continue;
        vector<pair<int,optional<Move>>> places{{at0,{}}};
        if(at0>=0)for(int d=0;d<4&&places.size()<3;++d)for(int l=0;l<=g[at0]&&places.size()<3;++l){
           const int u=ar[at0][d][l];
           if(u>=0&&u!=ha&&u!=hb&&!member[u]&&corridor[u])
              places.emplace_back(u,Move{short(at0),g[at0],uint8_t(d),uint8_t(l+1)});
        }
        for(auto [p,step]:places){
        if(Clock::now()>=end)break;
        if(picked+g[p]>=8||p==ha||p==hb||member[p])continue;
        // B may borrow this higher tower, but must leave it untouched.''')
r('''        auto z=prefix;z.insert(z.end(),q.begin(),q.end());''','''        auto z=prefix;
        if(step)z.push_back(*step);
        z.insert(z.end(),q.begin(),q.end());''')
r('''        best={move(whole),old-sum,0,4};
     }
     return best;''','''        best={move(whole),old-sum,0,4};
        }
     }
     return best;''')
Path(sys.argv[2]).write_text(s)
