#!/usr/bin/env python3
"""Too-conservative scaffold schedules become optional exact-connected prefixes."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-scaffold-spanner.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('namespace scaffold17 {','''#ifndef AHC017_SCAFFOLD_FORCE
#define AHC017_SCAFFOLD_FORCE 0
#endif
#ifndef AHC017_SCAFFOLD_PREFIX
#define AHC017_SCAFFOLD_PREFIX 0
#endif
namespace scaffold17 {''')
put('''int builds=0,feasible=0,edges=0,opts=0,empty=0,bids=0,fail=0,limit=0,max_use=0,cycles=0;''',
    '''int builds=0,feasible=0,edges=0,opts=0,empty=0,bids=0,fail=0,limit=0,max_use=0,cycles=0,
       reserved=0,rebuilt=0,failed_prefix=0,chosen=0,kept=0;''')
put('''    return labels;
}
}

namespace restart17''','''    return labels;
}
std::vector<int> reserve_prefix(const Roads& r,const Graph& g,const Sites& sites,const std::vector<int>& hint){
    if(hint.empty())return {};
    const int n=AHC017_MONO_ROOTS;
    std::vector<int> open(g.m,-1),load(r.d),out(g.m,-1),degree(g.m);
    std::vector<char> used(g.m);
    Distances sys(g,open);
    Tree root;
    for(int i=0;i<n;++i){
        if(!sys.initialize(root,sites.source[(i*sites.count)/n],0))return {};
        for(int v=0;v<g.n;++v)if(root.parent[v]>=0)used[root.parent[v]]=1;
    }
    std::vector<int> order;
    for(int e=0;e<r.m;++e)if(!used[e]){
        const auto z=g.e[e];
        degree[e]=std::min(g.off[z.a+1]-g.off[z.a],g.off[z.b+1]-g.off[z.b]);
        order.push_back(e);
    }
    // None of these roads occurs in any original sampled shortest-path
    // tree. All trees remain on every day simultaneously even if we
    // close all the reserved roads in their scaffold-suggested slots.
    std::sort(order.begin(),order.end(),[&](int a,int b){
        return std::pair(degree[a],g.e[a].w)>std::pair(degree[b],g.e[b].w);});
    const int cap=std::min(r.k/3,1+int(order.size())/r.d);
    const int total_goal=AHC017_SCAFFOLD_PREFIX>=2?
        std::min(r.m/7,cap*r.d):cap*r.d;
    int have=0;
    for(int e:order){
        if(have>=total_goal)break;
        int day=hint[e];
        if(load[day]>=cap)continue;
        out[e]=day;++load[day];++have;
    }
    st.reserved+=have;
    if(!have)return {};
    return out;
}
}
namespace restart17''')
put('''std::vector<int> build(const Roads& r,const Graph& g,const Sites& samples,TP until,int attempt=0){''',
    '''std::vector<int> build(const Roads& r,const Graph& g,const Sites& samples,TP until,int attempt=0,
                      const std::vector<int>& reserved={}){''')
put('''    int limit=0;
    for(int pos=0;pos<r.m;){''','''    if(!reserved.empty()){
        assert(reserved.size()==colors.size());
        std::copy(reserved.begin(),reserved.end(),colors.begin());
        for(int d:colors)if(d>=0)++loads[d];
        for(int d=0;d<r.d;++d)if(loads[d]){
            if(loads[d]>soft)return {};
            for(int i=0;i<nr;++i){
                if(SearchClock::now()>=until||!work.initialize(table[d*nr+i],root[i],d))return {};
            }
        }
        order.erase(std::remove_if(order.begin(),order.end(),[&](int e){return colors[e]>=0;}),order.end());
    }
    const int pending=order.size();
    int limit=0;
    for(int pos=0;pos<pending;){''')
put('''    std::vector<int> order_pos(r.m);
    if constexpr(AHC017_MONO_BATCH)for(int i=0;i<r.m;++i)order_pos[order[i]]=i;''','''    std::vector<int> order_pos(r.m,r.m);
    if constexpr(AHC017_MONO_BATCH)for(int i=0;i<int(order.size());++i)order_pos[order[i]]=i;''')
put('''        order.erase(std::remove_if(order.begin(),order.end(),[&](int e){return colors[e]>=0;}),order.end());''','''        order.erase(std::remove_if(order.begin(),order.end(),[&](int e){return colors[e]>=0;}),order.end());
        if constexpr(AHC017_MONO_BATCH){
            std::fill(order_pos.begin(),order_pos.end(),int(order.size()));
            for(int i=0;i<int(order.size());++i)order_pos[order[i]]=i;
        }''')
put('''if(pos>=limit&&pos+1<r.m){''','''if(pos>=limit&&pos+1<pending){''')
put('''int size=std::min(nb,r.m-pos);''','''int size=std::min(nb,pending-pos);''')
# Within this exact monotone function, begin..end iterates the compressed order.
put('''                    int choice=r.m;
                    for(int z=g.off[endpoint];z<g.off[endpoint+1];++z){''','''                    int choice=pending;
                    for(int z=g.off[endpoint];z<g.off[endpoint+1];++z){''')
put('''                    if(choice<r.m&&choice>=pos+size){''','''                    if(choice<pending&&choice>=pos+size){''')
put('''                    if(!other.empty()){
                        if constexpr(AHC017_BUILD_ONLY)start=other;
                        else{''','''                    if(!other.empty()){
                        if constexpr(AHC017_SCAFFOLD_PREFIX) {
                            auto prefix=scaffold17::reserve_prefix(r,g,roots,other);
                            if(!prefix.empty()){
                                other=monotone17::build(r,g,roots,until-std::chrono::milliseconds(40),0,prefix);
                                if(!other.empty())++scaffold17::st.rebuilt;else ++scaffold17::st.failed_prefix;
                            }else other.clear();
                        }
                    }
                    if(!other.empty()){
                        if constexpr(AHC017_BUILD_ONLY||AHC017_SCAFFOLD_FORCE){
                            start=other;++scaffold17::st.chosen;
                        }else{''')
put('''                            start=monotone17::select(g,roots,start,other,until);
                            monotone17::stat=tmp;''','''                            start=monotone17::select(g,roots,start,other,until);
                            if(monotone17::stat.selected!=tmp.selected)++scaffold17::st.chosen;
                            else ++scaffold17::st.kept;
                            monotone17::stat=tmp;''')
put('''<<" scaffold_cost="<<shs.cost<<" scaffold_ns="<<shs.ns<<" scaffold_cycles="<<shs.cycles<<' ';''','''<<" scaffold_cost="<<shs.cost<<" scaffold_ns="<<shs.ns<<" scaffold_cycles="<<shs.cycles
             <<" scaffold_reserved="<<shs.reserved<<" scaffold_rebuilt="<<shs.rebuilt
             <<" scaffold_failed_prefix="<<shs.failed_prefix<<" scaffold_chosen="<<shs.chosen
             <<" scaffold_kept="<<shs.kept<<' ';''')
(p/'engine-deep-warm.cpp').write_text(s)
