#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-plateau.cpp').read_text()
start=s.index('        for(int i=0;i<13;++i){',s.index('struct PathGuide {'))
end=s.index('        if(src<0)return w;',start)
old=s[start:end]
s=s[:start]+'''        if constexpr(AHC017_PATH_AGGREGATE) {
            // On a rooted reference tree, all descendants for which b is
            // the LAST blocked vertex require exactly the same release set.
            // Group them by b in a single Euler-order scan, not target votes.
            // Positive mass is always an exact sum of measured root labels
            // on those targets, but is only a proposal heuristic.
            std::array<int,MAXV> last{},count{};
            std::array<std::array<int,3>,MAXV> cert{};
            std::array<I64,MAXV> mass{};
            for(int i=0;i<AHC017_PATH_AGGREGATE;++i){
                const int day=i==0?p.da:int(rng.next()%r.d);
                const int k=rng.next()%s.count;
                const auto& ref=unrestricted[k];const auto& now=current[day*s.count+k];
                last[ref.source]=-1;std::fill_n(mass.begin(),g.n,0);
                for(int at=1;at<g.n;++at){
                    const int v=ref.order[at],e=ref.parent[v];
                    const auto ed=g.e[e];const int u=ed.a^ed.b^v;
                    int key=last[u];
                    if(x[e]==day){
                        count[v]=key<0?1:count[key]+1;
                        if(count[v]<=3){
                            if(key>=0)cert[v]=cert[key];
                            cert[v][count[v]-1]=e;
                        }
                        key=v;
                    }
                    last[v]=key;
                    if(key<0||count[key]<2||count[key]>3)continue;
                    const auto extra=now.dist[v]-ref.dist[v];
                    assert(extra>=0);
                    mass[key]+=extra;
                }
                for(int key=0;key<g.n;++key)if(mass[key]>0){
                    const I64 merit=mass[key]*s.weight[k]*(count[key]==2?3:2);
                    if(merit>best){
                        src=day;selected=count[key];best=merit;
                        std::copy_n(cert[key].begin(),selected,previous.begin());
                    }
                }
            }
        }else{
'''+old+'''        }
'''+s[end:]
key='#ifndef AHC017_SHARE_PATH\n'
assert s.count(key)==1
s=s.replace(key,'''#ifndef AHC017_PATH_AGGREGATE
#define AHC017_PATH_AGGREGATE 2
#endif
'''+key)
(p/'engine-path-aggregate.cpp').write_text(s)
