#!/usr/bin/env python3
"""Sample optimal all-day destination assignments after fixing a path release bundle."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-receiver-upper-shadow.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('namespace recvupper17 {','''#ifndef AHC017_RECEIVER_EXACT
#define AHC017_RECEIVER_EXACT 1
#endif
namespace recvaudit17 {
struct Stat{int opportunities=0,hits=0,subsets=0,roots=0,global=0,local=0,outside=0,lower=0,triples=0;I64 gain=0;} stat;
}
namespace recvupper17 {''')
put('    std::array<int,20> sampled{};\n    std::vector<Tree> unrestricted;', '''    std::array<int,20> sampled{};
    int released_count=0,release_src=-1;
    std::array<int,2> release_local{};
    std::array<int,4> release_edges{};
    std::vector<Tree> unrestricted;''')
put('''        int src=-1,selected=0;
        std::array<int,4> previous{};''','''        int src=-1,selected=0;
        released_count=0;
        std::array<int,4> previous{};''')
put('''        if(w.q<2){w.q=0;return w;}
        // Include a potential victim''','''        released_count=selected;release_src=src;
        release_edges=previous;release_local={day[0],day[1]};
        if(w.q<2){w.q=0;return w;}
        // Include a potential victim''')
put('struct Live {\n    std::vector<::Patch> saved;', '''void measure_receivers(const PathGuide& p,const Roads& r,const Sites& s,const std::vector<Tree>& t,
        Distances& sys,std::vector<int>& x,const std::vector<int>& load){
    using namespace recvaudit17;
    const int n=p.released_count;
    if(n<2||n>3)return;
    if(++stat.opportunities%7!=0)return;
    const int src=p.release_src;const int menu=(1<<n)-1;
    auto old=[&]{for(int k=0;k<n;++k)x[p.release_edges[k]]=src;};
    auto score=[&](int d,int mask,bool release,I64 cutoff){
        assert(mask&&mask<=menu);
        int e[3],len=0;
        for(unsigned z=mask;z;z&=z-1){
            int v=p.release_edges[__builtin_ctz(z)];
            e[len++]=v;assert(x[v]==src);x[v]=release?-1:d;
        }
        I64 value=0;
        ::Patch z;
        UpdateStats silent;
        ++stat.subsets;
        for(int i=0;i<s.count;++i){
            const auto& tree=t[d*s.count+i];
            ++stat.roots;
            bundle17::update(sys,tree,d,release?e:nullptr,release?len:0,release?nullptr:e,release?0:len,z,silent);
            if(!z.connected){value=recvupper17::bad;break;}
            value+=I64(s.weight[i])*(z.sum-tree.sum);
            if(!release&&value>=cutoff){value=recvupper17::bad;break;}
        }
        old();return value;
    };
    const auto source=-score(src,menu,true,0);
    assert(source>0);
    ++stat.hits;stat.triples+=n==3;
    I64 full[32][8]{},local[2][8]{};
    std::fill_n(local[0],8,recvupper17::bad);std::fill_n(local[1],8,recvupper17::bad);
    int num=0;
    for(int d=0;d<r.d;++d)if(d!=src&&load[d]<r.k){
        for(int mask=1;mask<=menu;++mask)
            full[num][mask]=__builtin_popcount(unsigned(mask))<=r.k-load[d]?score(d,mask,false,source):recvupper17::bad;
        if(d==p.release_local[0])std::copy_n(full[num],8,local[0]);
        if(d==p.release_local[1])std::copy_n(full[num],8,local[1]);
        ++num;
    }
    const I64 wide=recvupper17::min_assign(full,num,menu);
    const I64 narrow=recvupper17::min_assign(local,2,menu);
    assert(wide<=narrow);
    stat.global+=wide<source;stat.local+=narrow<source;
    stat.outside+=wide<source&&narrow>=source;stat.lower+=wide<narrow;
    if(wide<source)stat.gain+=source-wide;
}
struct Live {
    std::vector<::Patch> saved;''')
put('''            w=paths.offer(r,g,sites,tree,x,load,index,guide,p,rng);path=w.q!=0;''','''            w=paths.offer(r,g,sites,tree,x,load,index,guide,p,rng);path=w.q!=0;
            if constexpr(AHC017_RECEIVER_EXACT)measure_receivers(paths,r,sites,tree,sys,x,load);''')
put('''    const auto& ru=recvupper17::stat;''','''    const auto& re=recvaudit17::stat;
    std::cerr<<"receiver_exact_opportunities="<<re.opportunities<<" receiver_exact_scanned="<<re.hits
             <<" receiver_exact_local="<<re.local<<" receiver_exact_global="<<re.global
             <<" receiver_exact_outside="<<re.outside<<" receiver_exact_lower="<<re.lower
             <<" receiver_exact_triples="<<re.triples<<" receiver_exact_rootcalls="<<re.roots
             <<" receiver_exact_subsets="<<re.subsets<<" receiver_exact_gain="<<re.gain<<' ';
    const auto& ru=recvupper17::stat;''')
(p/'engine-receiver-exact-shadow.cpp').write_text(s)
