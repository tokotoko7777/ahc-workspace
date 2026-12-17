from pathlib import Path
r=Path(__file__).resolve().parent.parent
o=(r/'src/incumbent.cpp').read_text()
a=o.index('void latent(')
b=o.index('\n#include <algorithm>',a)
core=o[a:b].strip()
core=core.replace('void latent(', 'void latent_clear_compare(',1)
core=core.replace('std::vector<std::vector<std::array<int,2>>>* final_particles=nullptr) {',
'''std::vector<std::vector<std::array<int,2>>>* final_particles=nullptr,
                           bool prune=false,std::array<int,4>* count=nullptr,
                           std::vector<std::array<std::uint32_t,2>>* raw=nullptr) {''')
old='''        ++deg[ends[u].a];++deg[ends[u].b];++deg[ends[v].a];++deg[ends[v].b];
        compare.emplace_back(u,v);
    }
    std::vector<float> dist_mem'''
new='''        ++deg[ends[u].a];++deg[ends[u].b];++deg[ends[v].a];++deg[ends[v].b];
        // These matrices contain floor(real bound). A gap of two gives >1
        // original length unit left after undoing flooring (and ample margin
        // over the normalized float-coordinate and sqrt error). Such a
        // predicate never enters the old strictly-positive hinge anyway.
        if(!prune || model.upper[b]+2>model.lower[a])compare.emplace_back(u,v);
    }
    const int edges_before=ends.size();
    if(prune){
        std::vector<int> remap(ends.size(),-1);
        for(auto [a,b]:compare)remap[a]=remap[b]=0;
        int k=0;
        // Stable relative order is necessary for identical per-city float adds.
        for(int i=0;i<int(ends.size());++i)if(remap[i]==0){
            ends[k]=ends[i];remap[i]=k++;
        }
        ends.resize(k);
        for(auto& [a,b]:compare){a=remap[a];b=remap[b];}
    }
    if(count)*count={int(model.inequalities.size()),int(compare.size()),edges_before,int(ends.size())};
    std::vector<float> dist_mem'''
assert core.count(old)==1
core=core.replace(old,new)
q='''        if(frame<12)break;
        if(panel||final_particles){'''
new='''        if(frame<12)break;
        if(raw)for(int i=0;i<n;++i)
            raw->push_back({std::bit_cast<std::uint32_t>(x[i][0]),std::bit_cast<std::uint32_t>(x[i][1])});
        if(panel||final_particles){'''
assert core.count(q)==1
core=core.replace(q,new)
p=(r/'src/ordinal-short-probe.cpp').read_text()
a=p.index('namespace wire045 {')
b=p.index('int main(int argc,char** argv)',a)
c=p.index('    ahc045_axis::AxisModel check(',b)
base=p[b:c]
b=p.index('    assert(early.used>=3);',b)+len('    assert(early.used>=3);')
base=base[:base.index('    assert(early.used>=3);')+len('    assert(early.used>=3);')]
body=r'''
    std::vector<std::vector<std::array<int,2>>> gold;
    std::vector<std::array<std::uint32_t,2>> gold_raw;
    for(int repeat=0;repeat<2;++repeat)for(int i=0;i<2;++i){
        const bool fast=i!=repeat;
        auto t=std::clock();
        std::vector<std::vector<std::array<int,2>>> next;
        std::array<int,4> stats{};
        std::vector<std::array<std::uint32_t,2>> bits;
        latent_clear_compare(m,&next,certified_mst::Clock::time_point::max(),nullptr,fast,&stats,&bits);
        auto u=std::clock();
        assert(next.size()==8&&bits.size()==size_t(8*m.n));
        if(gold.empty()){gold=next;gold_raw=bits;}
        else assert(gold==next&&gold_raw==bits);
        std::cout<<repeat<<' '<<fast<<' '<<early.used<<' '<<stats[0]<<' '<<stats[1]<<' '
                 <<stats[2]<<' '<<stats[3]<<' '<<(u-t)*1000000LL/CLOCKS_PER_SEC<<' '<<bits.size()<<'\n';
    }
}
'''
(r/'src/pruned-gradient-probe.cpp').write_text('''#define AHC045_UNIT
#include <ctime>
#include "incumbent.cpp"
#include "../directedlibrary/conditional-ordinal-coordinate.hpp"
'''+core+'\n'+p[a:p.index('int main(int argc,char** argv)',a)]+base+body)
py=(r/'src/probe_short.py').read_text().replace("R/'build/ordinal-short-probe'","R/'build/pruned-gradient-probe'")
py=py.replace('assert len(text)==6','assert len(text)==4')
py=py.replace('repeat arm queries ranks grad_cpu_us fit_cpu_us ordinal_violations ordinal_gaps selected visited samples bounds lengths checks accepted',
              'repeat arm queries all_ranks kept_ranks all_edges kept_edges cpu_us coords_equal')
(r/'src/pruned_gradient_probe.py').write_text(py)
