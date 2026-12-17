from pathlib import Path
r=Path(__file__).resolve().parent.parent
p=r/'src'
original=(p/'incumbent.cpp').read_text()
a=original.index('void latent(')
b=original.index('\n#include <algorithm>',a)
core=original[a:b].strip().replace('void latent(','void latent_reduced(',1)
core=core.replace('std::vector<std::vector<std::array<int,2>>>* final_particles=nullptr) {',
'''std::vector<std::vector<std::array<int,2>>>* final_particles=nullptr,
        const std::vector<std::pair<int,int>>* active=nullptr) {''')
core=core.replace('        compare.emplace_back(u,v);','        if(!active||std::binary_search(active->begin(),active->end(),std::pair{a,b}))compare.emplace_back(u,v);')
o=(p/'ordinal-short-probe.cpp').read_text()
a=o.index('namespace wire045 {')
head=o[:o.index('void latent_probe(')]+'''#include "../library/ordinal-transitive-reduction.hpp"
'''
b=o.index('int main(int argc,char** argv)',a)
harness=o[b:o.index('    ahc045_axis::AxisModel check(',b)]
harness=harness+r'''
    ahc045_axis::AxisModel check(boxes,m.inequalities);
    auto dag=ordinal_reduction::reduce(m.n*m.n,m.inequalities);
    assert(dag.acyclic);
    auto draw=m.inequalities;
    std::mt19937 gen(3125874034u);
    std::shuffle(draw.begin(),draw.end(),gen);
    draw.resize(dag.keep.size());
    std::sort(draw.begin(),draw.end());
    const auto base_groups=m.groups();
    for(int policy=0;policy<3;++policy){
        const auto* filter=policy==0?nullptr:policy==1?&draw:&dag.keep;
        auto inquiry=early;
        latent_reduced(m,&inquiry.panel,certified_mst::Clock::time_point::max(),nullptr,filter);
        assert(inquiry.panel.size()==8);
        std::uint64_t violations=0,errors=0;
        for(const auto& x:inquiry.panel){
            auto [a,b]=check.loss(x);violations+=a;errors+=b;
        }
        auto g=base_groups;
        PriorRegroup ref(m);
        ref.refine(g,&inquiry);
        std::cout<<"ARM "<<policy<<' '<<violations<<' '<<errors<<' '<<m.inequalities.size()<<' '<<dag.keep.size()<<'\n';
        for(auto& c:g){
            for(const int u:c)std::cout<<u<<' ';std::cout<<'\n';
            auto u=ref.mst(c);
            for(auto e:u.edges)std::cout<<e.a<<' '<<e.b<<'\n';
        }
    }
}
'''
head='#define IR_MODE 1\n#define IR_FIXED 1\n#define IR_REGIONS 280\n#define IR_WARM_MOVES 2800\n'+head
(p/'dag-quality.cpp').write_text(head+core+'\n'+o[a:b]+harness)
s=(p/'probe_short.py').read_text().replace("R/'build/ordinal-short-probe'","R/'build/dag-quality'")
s=s.replace("h.index('def scores(')","h.index('rows=[]')")
a=s.index("    text=subprocess.check_output")
b=s.index("    print(k,s",a)
s=s[:a]+'''    res=subprocess.check_output([exe],input=tape)
    it=iter(res.splitlines());sizes=list(map(int,rows[1].split()))
    for arm in range(3):
        tag,got,bad,error,n_orders,kept=next(it).split()
        assert tag==b'ARM' and int(got)==arm
        g,cost,small,mst=scores(xy,sizes,it,L)
        rec.append(r|dict(arm=arm,queries=s,cost=cost,post_small=small,ideal_mst=mst,
            bad=int(bad),violation_sum=int(error),original_orders=int(n_orders),retained_orders=int(kept),
            tape_sha=hashlib.sha256(tape).hexdigest(),out_sha=hashlib.sha256(res).hexdigest()))
    assert next(it,None) is None
''' +s[b:]
(p/'dag_quality.py').write_text(s)
