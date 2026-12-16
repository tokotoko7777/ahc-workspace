from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
pro='\n'.join((p.parent/'proposal'/f).read_text() for f in ('optional_weight_matching.hpp','fixed_pair_count.hpp'))
s=s.replace('#pragma GCC optimize("O3")','#pragma GCC optimize("O3")\n'+pro.replace('#pragma once\n',''),1)
s='''// Frozen prior: https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/docs/ahc045-boundary-swap/candidate.cpp
#ifndef SB_POLICY
#define SB_POLICY 1
#endif
#ifndef SB_COMPONENT
#define SB_COMPONENT 1
#endif
#ifndef SB_TRACE
#define SB_TRACE 0
#endif
#ifndef SB_GROUP_TRIALS
#define SB_GROUP_TRIALS 22000
#endif
#ifndef SB_GROUP_STALE
#define SB_GROUP_STALE 2600
#endif
#ifndef SB_REGION
#define SB_REGION 0
#endif
#ifndef SB_REGION_MS
#define SB_REGION_MS 24
#endif
#ifndef SB_CACHED
#define SB_CACHED 0
#endif
#ifndef SB_CERT_CAND
#define SB_CERT_CAND 0
#endif
#ifndef SB_LATE
#define SB_LATE 0
#endif
#ifndef SB_LATE_BIG
#define SB_LATE_BIG 0
#endif
#ifndef SB_LATE_LEAVES
#define SB_LATE_LEAVES 0
#endif
#ifndef SB_LATE_PACK
#define SB_LATE_PACK 1
#endif
#ifndef SB_LATE_Q
#define SB_LATE_Q 56
#endif
#ifndef SB_LATE_MS
#define SB_LATE_MS 34
#endif
#ifndef SB_NEIGHBORS
#define SB_NEIGHBORS 28
#endif
#ifndef SB_CATALOG
#define SB_CATALOG 3400
#endif
'''+s
s=s.replace('iter<22000&&','iter<SB_GROUP_TRIALS&&').replace('++stable>=2600&&','++stable>=SB_GROUP_STALE&&')
s=s.replace('const int take=std::min(28,int(b.size()));','const int take=std::min(SB_NEIGHBORS,int(b.size()));')
s=s.replace('if(ret.size()>3400)ret.resize(3400);','if(ret.size()>SB_CATALOG)ret.resize(SB_CATALOG);')
a='    void run(){\n        if(m.m<2||weight.empty())return;'
assert s.count(a)==1
s=s.replace(a,(p/'selector.inc').read_text()+'\n'+(p/'region.inc').read_text()+'\n'+(p/'dominance.inc').read_text()+'\n'+a)
a='''        std::vector<unsigned char> changed(m.m);
        for(auto& c:scored){
            if(c.score<=0.013f*m.width+2)break;
            auto x=c.x;'''
b='''        std::vector<unsigned char> changed(m.m);
        std::vector<int> chosen;
        if constexpr(SB_POLICY==0){
            for(int i=0;i<(int)scored.size();++i){
                const auto& c=scored[i];
                if(c.score<=0.013f*m.width+2)break;
                auto x=c.x;
                if(changed[x.A]||changed[x.B])continue;
                changed[x.A]=changed[x.B]=1;chosen.push_back(i);
            }
            std::fill(changed.begin(),changed.end(),0);
        }else chosen=select(scored);
        for(int k:chosen){
            const auto& c=scored[k];auto x=c.x;'''
assert s.count(a)==1
s=s.replace(a,b)
old='''            ++kept;doubled+=x.a2>=0;expected+=c.model;prior_delta+=c.lo;
        }'''
assert s.count(old)==1
s=s.replace(old,old+'\n        if constexpr(SB_REGION!=0)region(qbank,pbank);')
a='    auto baseCosts(Batch& s){'
assert s.count(a)==1
s=s.replace(a,(p/'prior_memo.inc').read_text()+'\n'+a)
s=s.replace('auto x1=s.mst(a),x2=s.mst(b);','auto [x1,x2]=priorSide<SB_CACHED>(s,a,b,x);',1)
s=s.replace('Batch pbank(m.n,p);','Batch pbank(m.n,p);cached_bank=&pbank;',1)
s=s.replace("<<int(prior_delta)<<' '<<work<<'\\n';","<<int(prior_delta)<<' '<<work<<' '<<prior_memo.hit<<' '<<prior_memo.miss<<'\\n';",1)
a='    std::sort(scored.begin(),scored.end(),[](const Choice& a,const Choice& b){'
assert s.count(a)==1
s=s.replace(a,'    if constexpr(SB_CERT_CAND!=0)pair_certificates(scored,qbank);\n'+a)
a='#ifndef AHC045_UNIT\nint main()'
assert s.count(a)==1
s=s.replace(a,(p/'late_pair.inc').read_text()+'\n'+a)
a='    std::cout<<"!\\n";'
assert s.count(a)==1
s=s.replace(a,'    if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);\n'+a)
(p/'match.cpp').write_text(s)
