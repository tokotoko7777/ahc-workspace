#!/usr/bin/env python3
"""A distinct protected sparse subgraph, allowing real cycles in each day scaffold."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-scaffold-parent.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('namespace scaffold17 {','''#ifndef AHC017_SCAFFOLD_SPANNER
#define AHC017_SCAFFOLD_SPANNER 0
#endif
namespace scaffold17 {''')
put('''int builds=0,feasible=0,edges=0,opts=0,empty=0,bids=0,fail=0,limit=0,max_use=0;''',
    '''int builds=0,feasible=0,edges=0,opts=0,empty=0,bids=0,fail=0,limit=0,max_use=0,cycles=0;''')
put('''    int depth[MAXV],dist[MAXV],que[MAXV];''','''    int depth[MAXV],dist[MAXV],que[MAXV];
    std::vector<std::array<int,MAXV>> alternative;
    if constexpr(AHC017_SCAFFOLD_SPANNER)alternative.resize(64);
    std::vector<char> in_tree(AHC017_SCAFFOLD_SPANNER?r.m:0);''')
put('''        // The final graph always contains this scaffold.''','''        int extra=0;
        const int physical_room=std::max(0,r.m-(r.n-1)-r.k);
        if constexpr(AHC017_SCAFFOLD_SPANNER){
            const int quota=std::min({32,physical_room,std::max(3,r.k/3)});
            std::fill(in_tree.begin(),in_tree.end(),0);
            for(int i:picked)in_tree[i]=1;
            int proposed=0;
            for(int e=0;e<r.m;++e)if(!in_tree[e]&&use[e]<r.d-2){
                const auto q=g.e[e];
                I64 deflection=std::max(0,length(q.a,q.b)-q.w);
                rank[e]=(mass[e]+1)*deflection;
                if constexpr(AHC017_SCAFFOLD_SPANNER==2)
                    rank[e]=rank[e]/(1+use[e]);
                order[proposed++]=e;
            }
            extra=std::min(quota,proposed);
            std::partial_sort(order.begin(),order.begin()+extra,order.begin()+proposed,[&](int a,int b){
                return std::pair(rank[a],a)>std::pair(rank[b],b);
            });
            auto propagate=[&](int v,int p,int d,auto self,int* out)->void {
                out[v]=d;
                for(auto [u,w]:tree[v])if(u!=p)self(u,v,d+w,self,out);
            };
            for(int j=0;j<extra;++j){
                int e=order[j];auto a=g.e[e];++use[e];++st.cycles;
                propagate(a.a,-1,0,propagate,alternative[2*j].data());
                propagate(a.b,-1,0,propagate,alternative[2*j+1].data());
            }
        }
        // The final graph always contains this scaffold.''')
put('''            const auto q=g.e[e];const int delta=std::max(0,length(q.a,q.b)-q.w);
            cost[e*r.d+d]=(mass[e]+1)*delta;''','''            const auto q=g.e[e];int len=length(q.a,q.b);
            if constexpr(AHC017_SCAFFOLD_SPANNER){
                for(int j=0;j<extra;++j){
                    const auto& a=alternative[2*j];
                    const auto& b=alternative[2*j+1];
                    len=std::min(len,g.e[order[j]].w+std::min(a[q.a]+b[q.b],b[q.a]+a[q.b]));
                }
            }
            const int delta=std::max(0,len-q.w);
            cost[e*r.d+d]=(mass[e]+1)*delta;''')
put('''        for(int e:picked)cost[e*r.d+d]=bad;''','''        for(int e:picked)cost[e*r.d+d]=bad;
        if constexpr(AHC017_SCAFFOLD_SPANNER){
            for(int j=0;j<extra;++j)cost[order[j]*r.d+d]=bad;
            std::iota(order.begin(),order.end(),0);
        }''')
put('''<<" scaffold_cost="<<shs.cost<<" scaffold_ns="<<shs.ns<<' ';''',
    '''<<" scaffold_cost="<<shs.cost<<" scaffold_ns="<<shs.ns<<" scaffold_cycles="<<shs.cycles<<' ';''')
(p/'engine-scaffold-spanner.cpp').write_text(s)
