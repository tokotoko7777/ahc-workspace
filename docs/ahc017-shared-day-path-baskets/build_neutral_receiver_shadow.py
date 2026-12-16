#!/usr/bin/env python3
"""Measure exact zero-inflation receivers for restored-path bundles, without changing a move."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-path-aggregate.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('#ifndef AHC017_PATH_AGGREGATE', '''#ifndef AHC017_NEUTRAL_SHADOW
#define AHC017_NEUTRAL_SHADOW 1
#endif
namespace neutral17 {
struct Stat{int checks=0,local=0,global=0,outside=0,triples=0,three=0,mask_nonzero=0,days=0;I64 extra_excess=0;} stat;
struct Choice{unsigned bits=0;int room=0;};
template<std::size_t N>
bool fits(const std::array<Choice,N>& dest,unsigned menu,int num){
    unsigned dp=1;
    for(int i=0;i<num;++i){
        const unsigned can=dest[i].bits;
        if(!can||!dest[i].room)continue;
        const unsigned before=dp;
        for(unsigned b=can;b;b=(b-1)&can)if(__builtin_popcount(b)<=dest[i].room)
            for(unsigned z=before;z;z&=z-1){
                const unsigned m=__builtin_ctz(z);
                if(!(m&b))dp|=1u<<(m|b);
            }
        if(dp>>menu&1u)return true;
    }
    return false;
}
}
#ifndef AHC017_PATH_AGGREGATE''')
put('''        if(w.q<2){w.q=0;return w;}
        // Include a potential victim''','''        if constexpr(AHC017_NEUTRAL_SHADOW){
            std::array<neutral17::Choice,32> all{};
            int incl=0;
            std::array<neutral17::Choice,2> local{};
            for(int d=0;d<r.d;++d)if(d!=src&&load[d]<r.k){
                unsigned available=(1u<<selected)-1;int room=r.k-load[d];
                for(int i=0;i<s.count&&available;++i){
                    const auto& tree=current[d*s.count+i];
                    for(unsigned z=available;z;z&=z-1){
                        int bit=__builtin_ctz(z);int e=w.edge[bit];
                        const auto ed=g.e[e];
                        if(tree.parent[ed.a]==e||tree.parent[ed.b]==e)available^=1u<<bit;
                    }
                }
                auto row=neutral17::Choice{available,room};
                all[incl++]=row;
                if(d==day[0])local[0]=row;
                if(d==day[1])local[1]=row;
                neutral17::stat.mask_nonzero+=available!=0;
                ++neutral17::stat.days;
            }
            const unsigned full=(1u<<selected)-1;
            auto &st=neutral17::stat;
            ++st.checks;st.triples+=selected==3;
            const bool near=neutral17::fits(local,full,2);
            const bool far=neutral17::fits(all,full,incl);
            assert(!near||far);
            st.local+=near;st.global+=far;st.outside+=far&&!near;st.three+=far&&!near&&selected==3;
            if(far&&!near)st.extra_excess+=best;
        }
        if(w.q<2){w.q=0;return w;}
        // Include a potential victim''')
put('''    const auto& sh=share17::profile;''','''    const auto& nr=neutral17::stat;
    std::cerr<<"neutral_checks="<<nr.checks<<" neutral_local="<<nr.local
             <<" neutral_global="<<nr.global<<" neutral_outside="<<nr.outside
             <<" neutral_triples="<<nr.triples<<" neutral_outside_three="<<nr.three
             <<" neutral_destinations="<<nr.days<<" neutral_usable="<<nr.mask_nonzero
             <<" neutral_excess="<<nr.extra_excess<<' ';
    const auto& sh=share17::profile;''')
(p/'engine-neutral-receiver-shadow.cpp').write_text(s)
