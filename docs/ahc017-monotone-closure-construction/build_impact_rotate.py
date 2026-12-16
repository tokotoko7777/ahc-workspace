#!/usr/bin/env python3
"""Choose replacement roots inside locally worsened areas visible from the first root cohort."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-root-rotate.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
put('''    const std::vector<std::pair<int,int>>& xy,const Graph& g,int mode){''','''    const std::vector<std::pair<int,int>>& xy,const Graph& g,int mode,
    const std::vector<std::vector<I64>>* impact=nullptr){''')
put('''    if(mode==2){
        std::sort(order.begin(),order.end(),[&](int a,int b){return std::pair(change[a],a)<std::pair(change[b],b);});''','''    if(mode==2||mode==4){
        std::sort(order.begin(),order.end(),[&](int a,int b){return std::pair(change[a],a)<std::pair(change[b],b);});
    }else if(mode==5&&impact){
        std::vector<I64> hurt(old.count);
        for(int j=0;j<old.count;++j){
            for(int v:region[j])hurt[j]+=std::max<I64>(0,(*impact)[j][v]);
            hurt[j]/=std::max(1,int(region[j].size()));
        }
        std::sort(order.begin(),order.end(),[&](int a,int b){return std::pair(hurt[a],-change[a])>std::pair(hurt[b],-change[b]);});''')
put('''        std::vector<std::pair<int,int>> score;''','''        std::vector<std::pair<I64,int>> score;''')
put('''            score.emplace_back(to,v);''','''            I64 priority=to;
            if(mode>=4&&impact){
                // Every value comes from cached *exact* shortest distance
                // labels, evaluated under the start and current schedule.
                // It detects a region whose access to this representative
                // has deteriorated, without claiming its true all-pairs sign.
                I64 sum=3*(*impact)[j][v];int seen=3;
                for(int i=g.off[v];i<g.off[v+1];++i){
                    int q=g.adj[i].to;
                    if(square(xy[q],xy[curr])>square(xy[v],xy[curr])*3+4000)continue;
                    sum+=(*impact)[j][q];++seen;
                }
                priority=3*sum/seen+to/2;
            }
            score.emplace_back(priority,v);''')
put('''        const auto at=(score.size()*2)/3;''','''        const auto at=mode>=4?(score.size()*5)/6:(score.size()*2)/3;''')
lo=s.index('namespace floor17 {\nstruct Floor')
hi=s.index('#ifndef AHC017_NO_MAIN',lo)
t=s[lo:hi]
def part(a,b):
 global t
 assert t.count(a)==1,(a,t.count(a))
 t=t.replace(a,b)
part('''    std::vector<I64> initial(n),diff(n);''','''    std::vector<I64> initial(n),diff(n);
    std::vector<std::vector<I64>> impact;
    if constexpr(AHC017_ROTATE>=4)impact.assign(n,std::vector<I64>(g.n));''')
part('''        if constexpr(AHC017_ROTATE)initial[i]+=cache[d*n+i].sum;''','''        if constexpr(AHC017_ROTATE)initial[i]+=cache[d*n+i].sum;
        if constexpr(AHC017_ROTATE>=4)for(int v=0;v<g.n;++v)impact[i][v]-=cache[d*n+i].dist[v];''')
part('''            if constexpr(AHC017_ROTATE>=2)next=rot17::alternate(sites,diff,xy,g,AHC017_ROTATE);''','''            if constexpr(AHC017_ROTATE>=2){
                if constexpr(AHC017_ROTATE>=4)for(int d=0;d<r.d;++d)for(int i=0;i<n;++i)
                    for(int v=0;v<g.n;++v)impact[i][v]+=cache[d*n+i].dist[v];
                next=rot17::alternate(sites,diff,xy,g,AHC017_ROTATE,AHC017_ROTATE>=4?&impact:nullptr);
            }''')
s=s[:lo]+t+s[hi:]
(p/'engine-impact-rotate.cpp').write_text(s)
