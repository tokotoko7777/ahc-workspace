"""Produce exact mono-file variants from the fixed 64-equivalent base, no Git effects."""
import argparse,hashlib,sys
from pathlib import Path
root=Path(__file__).resolve().parent
S=(root/'incumbent.cpp').read_text()
assert hashlib.sha256(S.encode()).hexdigest()=='82168da440d31b60f784c30980e011766f89a11beb83d918a20c95ecf3ab606d'
p=argparse.ArgumentParser();p.add_argument('name');p.add_argument('defines',nargs='*');a=p.parse_args()
def patch(x,y):
    global S
    assert S.count(x)==1,x
    S=S.replace(x,y)
head=''.join(f'#define {v.split("=")[0]} {v.split("=")[1]}\n' for v in a.defines)
for name in ('PACK','TAIL','HOLD','MOVE','EARLY','CORE','TAPE','PAIR_RECEIPT'):
    head+=f'#ifndef QF_{name}\n#define QF_{name} 0\n#endif\n'
if a.name=='base':
    assert not a.defines
else:
    patch('#pragma GCC optimize("O3")\n','#pragma GCC optimize("O3")\n'+head)
    patch('    std::vector<MemorizedCut> cut_tape;','''    std::vector<MemorizedCut> cut_tape,qf_tape;
    int qf_small_end=0;''')
    patch('        return answer;','''        if constexpr(QF_PACK||QF_TAIL||QF_CORE||QF_TAPE) if(l>=3)qf_tape.push_back({used,part,answer});
        return answer;''')
    patch('    void initial(){\n        for(int g=0;g<m.m;++g){','''    void initial(){
        if constexpr(!QF_PACK){
            m.qf_small_end=m.used;
            for(int g=0;g<m.m;++g)m.qf_small_end+=known[g].empty()&&3<=group[g].size()&&int(group[g].size())<=m.limit;
            assert(m.qf_small_end<=m.budget);
        }
        for(int g=0;g<m.m;++g){''')
    patch('certified_mst::Clock::time_point cap=certified_mst::Clock::time_point::max()) {','''certified_mst::Clock::time_point cap=certified_mst::Clock::time_point::max(),
            std::vector<std::vector<std::array<int,2>>>* final_particles=nullptr) {''')
    patch('''        if(panel){
            std::vector<std::array<int,2>> one(n);''','''        if(panel||final_particles){
            std::vector<std::array<int,2>> one(n);''')
    patch('            panel->push_back(std::move(one));','''            (panel?panel:final_particles)->push_back(std::move(one));''')
    patch('    const int cap=iq045::budget(m);','''    const int standard_cap=iq045::budget(m);
    const int big=std::accumulate(m.sizes.begin(),m.sizes.end(),0,[&](int tot,int x){return tot+(x>m.limit?x-1:0);});
    const int moved=std::min({int(QF_MOVE),std::max(0,big/(m.limit-1)),standard_cap});
    const int cap=standard_cap-moved;''')
    patch('#ifndef AHC045_UNIT\nint main() {',(root/'qflow.inc').read_text()+'\n#ifndef AHC045_UNIT\nint main() {')
    patch('    std::vector<float> prior_costs;','''    qflow045::Flow f;
    f.early=model.used;
    std::vector<float> prior_costs;''')
    patch('    const int strict_q=model.budget;\n    if constexpr(SB_REDIRECT>0) {','''    const int strict_q=model.budget;
    f.boundary=model.used;
    int big=0;
    for(int h=0;h<model.m;++h){
        int s=group[h].size();
        f.mandatory+=known[h].empty()&&s>=3&&s<=model.limit;
        if(s>model.limit)big+=s-1;
    }
    f.target0=f.boundary+f.mandatory;
    assert(f.target0<=strict_q);
    if constexpr(QF_PACK)qflow045::small(model,group,known,f);
    f.free_before=f.mandatory+f.boundary-model.used;
    if constexpr(!QF_PACK)f.free_before=0;
    if constexpr(QF_TAIL||QF_HOLD||QF_CORE){
        constexpr int min_l=3;
        if(model.limit>=min_l && big>0){
            int lend=QF_HOLD>0?int(QF_HOLD):std::max(0,f.free_before);
            lend+=int(QF_MOVE);
            int exact=QF_PACK?0:f.mandatory;
            f.reserve=std::min({lend,36,std::max(0,big/(model.limit-1)),std::max(0,strict_q-model.used-exact)});
            model.budget-=f.reserve;
        }
    }
    if constexpr(SB_REDIRECT>0) {''')
    patch('        const int transfer=std::min({SB_REDIRECT,singles,eligible, std::max(0,strict_q-model.used-certify)});','''        const int transfer=std::min({SB_REDIRECT,singles,eligible, std::max(0,model.budget-model.used-certify)});''')
    patch('    model.budget=strict_q;\n    if constexpr(LATENT_ENABLE)latent(model);','''    f.adapt=model.used;
    if constexpr(!QF_PACK) f.small=model.qf_small_end;
    assert(f.small<=f.adapt);
    model.budget=strict_q-f.reserve;
    qflow045::P final_particles;
    if constexpr(LATENT_ENABLE)latent(model,nullptr,certified_mst::Clock::time_point::max(),
              (QF_TAIL||QF_CORE) && model.used<strict_q && big?&final_particles:nullptr);''')
    patch('    std::cout<<"!\\n";','''    f.late=model.used;
    model.budget=strict_q;
    if constexpr(QF_TAIL)qflow045::treelets(model,group,known,f,final_particles);
    f.tree=model.used;
    std::cout<<"!\\n";''')
    patch('    std::cout<<std::flush;\n#ifdef IQ_AUDIT','''    std::cout<<std::flush;
#ifdef QFLOW_AUDIT
    std::cerr<<"QFLOW "<<f.early<<' '<<f.boundary<<' '<<f.small<<' '<<f.adapt<<' '<<f.late<<' '<<f.tree
      <<' '<<f.reserve<<' '<<f.mandatory<<' '<<f.passive<<' '<<f.far_queries<<' '<<f.packed_far
      <<' '<<f.near_q<<' '<<f.near_solved<<' '<<f.near_changes<<' '<<f.direct<<' '<<f.cat
      <<' '<<f.scored<<' '<<f.windows<<' '<<f.refuted<<' '<<f.changed<<' '<<f.prepared<<' '<<f.priced<<' '<<f.tree_us
      <<' '<<f.core_q<<' '<<f.core_changes<<'\\n';
#endif
#ifdef IQ_AUDIT''')
q=root/(a.name+'.cpp')
if q.exists():assert q.read_text()==S,(q.name,'experiment sources are immutable')
else:q.write_text(S)
print(hashlib.sha256(S.encode()).hexdigest(),q.name)
