#!/usr/bin/env python3
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'frozen14.cpp').read_text()
x='namespace monotone17 {\nstruct Stats'
assert s.count(x)==1
s=s.replace(x,(p/'warm_route_reserve.inc').read_text()+'\n'+x)
a=s.index('std::vector<int> build(');b=s.index('std::vector<int> select(',a);t=s[a:b]
def put(x,y):
 global t
 assert t.count(x)==1,(x,t.count(x))
 t=t.replace(x,y)
put('    auto choose=[&](int e) {','''    std::vector<warmreserve17::Pair> reserve;
    std::vector<I64> backed(r.d,0);
    if constexpr(AHC017_WARM_RESERVE) reserve=warmreserve17::make(
        g,table,nr,order,std::min(until-std::chrono::milliseconds(860),SearchClock::now()+std::chrono::milliseconds(85)));
    auto choose=[&](int e) {
        unsigned blocked[2]{};
        if constexpr(AHC017_WARM_RESERVE){
            for(int j=0;j<2;++j)for(int id:reserve[e][j].ids)
                if(colors[id]>=0)blocked[j]|=1u<<colors[id];
        }''')
put('            risk[d]=damage(e,d,false);','''            risk[d]=damage(e,d,false);
            backed[d]=risk[d];
            if constexpr(AHC017_WARM_RESERVE){
                ++warmreserve17::stats.visits;
                const int gap0=(blocked[0]>>d&1u)?INF_D:reserve[e][0].length;
                const int gap1=(blocked[1]>>d&1u)?INF_D:reserve[e][1].length;
                const int length=std::min(gap0,gap1);
                if(length<INF_D){
                    ++warmreserve17::stats.known;
                    I64 bound=0;
                    const auto ed=g.e[e];
                    for(int i=0;i<nr;++i){
                        const auto& tr=table[d*nr+i];
                        int v=tr.parent[ed.a]==e?ed.a:tr.parent[ed.b]==e?ed.b:-1;
                        if(v>=0)bound+=I64(tr.tout[v]-tr.tin[v])*weight[i];
                    }
                    bound*=I64(std::max(0,length-ed.w)+1);
                    backed[d]=std::min(risk[d],bound);
                    warmreserve17::stats.floor+=bound<risk[d];
                }
            }''')
put('            return std::tuple(risk[a],loads[a],a)<std::tuple(risk[b],loads[b],b);','''            if constexpr(AHC017_WARM_RESERVE)
                return std::tuple(backed[a],risk[a],loads[a],a)<std::tuple(backed[b],risk[b],loads[b],b);
            else return std::tuple(risk[a],loads[a],a)<std::tuple(risk[b],loads[b],b);''')
s=s[:a]+t+s[b:]
x='    std::cerr<<'
i=s.index(x,s.index('int main()'))
s=s[:i]+'''    const auto& wr=warmreserve17::stats;
    std::cerr<<"warm_route_first="<<wr.first<<" warm_route_second="<<wr.second
             <<" warm_route_visits="<<wr.visits<<" warm_route_known="<<wr.known
             <<" warm_route_tight="<<wr.floor<<" warm_route_ms="<<wr.elapsed<<' ';
'''+s[i:]
(p/'engine-route-reserve.cpp').write_text(s)
