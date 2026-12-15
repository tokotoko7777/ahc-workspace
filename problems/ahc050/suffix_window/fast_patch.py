#!/usr/bin/env python3
"""Apply an arithmetic-order-preserving hot-loop change to both arms."""
import pathlib
import re
import sys

base=pathlib.Path(__file__).resolve().parent
before=pathlib.Path(sys.argv[1]).read_text()
header=(base/"fast_slide_grid.hpp").read_text().replace("#pragma once\n","")
cpp,n=re.subn(r"class OrthogonalSlideGrid \{.*?^\};",lambda m:header.rstrip(),before,flags=re.S|re.M)
assert n==2

def replace(a,b,num=1):
    global cpp
    assert cpp.count(a)==num,(a,cpp.count(a))
    cpp=cpp.replace(a,b)
replace("""        for(int u=0;u<m;++u) if(!board.blocked(u)) {
            double sum=0;
            for(int v:board.destinations(u)) if(v!=rock) sum+=1.+after[v];
            value[u]=sum*.25;
        }""","""        const auto* block=board.wall_data();const auto* stop=board.stop_data();
        const auto* rhs=after.data();auto* lhs=value.data();
        for(int u=0;u<m;++u) if(!block[u]) {
            double sum=0.;
            for(int v:stop[u].p) if(v!=rock) sum+=1.+rhs[v];
            lhs[u]=sum*.25;
        }""")
replace("""        for(int v:free) if(v!=absent && (best<0 || dist[v]<dist[best]))
            best=v;""","""        const auto* dat=dist.data();const auto* v=free.data();const auto* end=v+free.size();
        for(;v<end;++v)if(*v!=absent && (best<0 || dat[*v]<dat[best]))best=*v;""")
replace("""                return std::pair(q[a],ordering(a,free.size()))<
                       std::pair(q[b],ordering(b,free.size()));""","""                if(qdata[a]!=qdata[b])return qdata[a]<qdata[b];
                return ordering(a,count)<ordering(b,count);""")
replace("""            auto compare=[&](int a,int b) {""","""            const auto* qdata=q.data();const int count=free.size();
            auto compare=[&](int a,int b) {""")
replace("""                for(int c:free) if(c!=a && c!=b) {
                    c_risk=std::min(c_risk,second[c]);
                    concentration+=second[c]*second[c];
                }""","""                const auto* p2=second.data();const auto* v=free.data();const auto* end=v+free.size();
                for(;v<end;++v)if(*v!=a && *v!=b) {
                    c_risk=std::min(c_risk,p2[*v]);
                    concentration+=p2[*v]*p2[*v];
                }""")
# The std::inner_product calls below have a zero initial accumulator and default
# + and *; substituting a pointer loop preserves the reduction direction.
cpp=re.sub(r"std::inner_product\((\w+)\.begin\(\),\1\.end\(\),(\w+)\.begin\(\),0\.\)",r"pointer_dot(\1,\2)",cpp)
key="namespace suffix_swap {"
pointer="""static double pointer_dot(const std::vector<double>& a,const std::vector<double>& b) {
    const auto* x=a.data();const auto* y=b.data();double sum=0.;
    const int n=a.size();
    for(int i=0;i<n;++i)sum+=x[i]*y[i];
    return sum;
}

"""
replace(key,pointer+key)
if "namespace exact_window {" in cpp:
    replace("    return std::inner_product(x.begin(),x.end(),y.begin(),0.0);","    return pointer_dot(x,y);")
    replace("""        for(int v=0;v<n;++v)cache[v]=1.+future[v];
        cache[kill]=0.;
        for(int u=0;u<n;++u) {
            auto [a,b,c,d]=board.destinations(u);
            now[u]=board.blocked(u)?0.:.25*(cache[a]+cache[b]+cache[c]+cache[d]);
        }""","""        auto* buf=cache.data();const auto* f=future.data();auto* w=now.data();
        const auto* walls=board.wall_data();const auto* stops=board.stop_data();
        for(int v=0;v<n;++v)buf[v]=1.+f[v];
        buf[kill]=0.;
        for(int u=0;u<n;++u) {
            const auto& d=stops[u].p;
            w[u]=walls[u]?0.:.25*(buf[d[0]]+buf[d[1]]+buf[d[2]]+buf[d[3]]);
        }""")
pathlib.Path(sys.argv[2]).write_text(cpp)
