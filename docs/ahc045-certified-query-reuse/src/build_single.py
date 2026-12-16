from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
h=(p.parent/'proposal/activation_quota_matching.hpp').read_text().replace('#pragma once\n','')
def once(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b,1)
a='#pragma GCC optimize("O3")'
once(a,a+'\n'+h)
s='''// Independently tested terminal planning for AHC045.
// Frozen base: https://github.com/tokotoko7777/ahc-workspace/blob/d43541d4ae00e9ceda07aabbc6be33318bdc8f11/docs/ahc045-certified-leaf-allocation/src/frozen.cpp
#ifndef D2_QUOTA
#define D2_QUOTA 1
#endif
#ifndef D2_FORCE_FLOW
#define D2_FORCE_FLOW 0
#endif
#ifndef D2_EXTEND
#define D2_EXTEND 0
#endif
#ifndef D2_MORE
#define D2_MORE 0
#endif
#ifndef D2_MAX_EXTEND
#define D2_MAX_EXTEND 8
#endif
#ifndef D2_SHADOW_TAPE
#define D2_SHADOW_TAPE 0
#endif
'''+s
a='        for(int i=0;i<std::min(pair?5:8,int(near.size()));++i)ask.push_back(near[i]);'
once(a,'        for(int i=0;i<std::min(pair?(D2_MORE?7:5):(D2_MORE?11:8),int(near.size()));++i)ask.push_back(near[i]);')
a='    while(m.used<end_query&&!ask.empty()&&C::now()<stop){'
b=(p/'late_functions.inc').read_text()+'''
    int extension=0,free_queries=0,paid_before=-1,flow_runs=0;
    int current_charge=-1,plan_generation=-1;
    while(!ask.empty()&&C::now()<stop){
        if(m.used>=end_query){
            if constexpr(D2_EXTEND==0)break;
            if(m.used>=end_total||extension>=D2_MAX_EXTEND)break;
            if constexpr(D2_EXTEND==1) {
                // Prefer the frozen tape. Beyond its fixed stop, spend only a question
                // not used by the current best feasible allocation. If the tape did
                // not change, the previously found optimum is still feasible at q-1.
                if(plan_generation!=(int)moves.size()){
                    auto candidates=exact_plans(end_total-m.used,true);
                    ++flow_runs;
                    current_charge=0;
                    for(int i:candidates)current_charge+=g[moves[i].B].size()>2;
                    plan_generation=moves.size();
                }
                if(paid_before<0)paid_before=current_charge;
                if(current_charge>=end_total-m.used)break;
                ++free_queries;
            } else if(m.used-end_query>=2)break;
            ++extension;
        }
'''
once(a,b)
a='''    std::sort(moves.begin(),moves.end(),[](const auto& x,const auto& y){
        return std::tuple{-x.score,x.A,x.B,x.in_pair}<std::tuple{-y.score,y.A,y.B,y.in_pair};
    });'''
once(a,'    std::sort(moves.begin(),moves.end(),[&](const auto& x,const auto& y){return offer_key(x)<offer_key(y);});')
a='''    const std::vector<int>& chosen=SB_LATE==3?greedy:exact;
    int applied=0,certs=0;'''
b='''    auto chosen=SB_LATE==3?greedy:exact;
    const int quota=end_total-m.used;
    int unlimited_charge=0;
    for(int i:exact)unlimited_charge+=g[moves[i].B].size()>2;
    if constexpr(D2_QUOTA>0) if(SB_LATE!=3&&(unlimited_charge>quota||D2_FORCE_FLOW))
        chosen=exact_plans(quota,true);
    auto paid_value=[&](const auto &r){
        int used=0;int64_t total=0;
        for(int i:r) {
            if(g[moves[i].B].size()>2){if(used>=quota)continue;++used;}
            total+=edges[i].w;
        }
        return total;
    };
    const auto base_value=paid_value(exact),selected_value=paid_value(chosen);
    if constexpr(D2_QUOTA) if(SB_LATE!=3)assert(selected_value>=base_value);
    int applied=0,certs=0;'''
once(a,b)
a='''    std::cerr<<"LATEPAIR "<<prior<<' '<<m.used-initial<<' '<<left_abs<<' '<<greedy.size()<<' '''
once(a,'''    std::cerr<<"D2CTRL "<<quota<<' '<<unlimited_charge<<' '<<extension<<' '<<free_queries<<' '
      <<paid_before<<' '<<flow_runs<<' '<<base_value<<' '<<selected_value<<' '<<applied<<' '<<certs<<'\\n';
'''+a)
(p/'arms.cpp').write_text(s)
