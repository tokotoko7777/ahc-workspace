from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'incumbent.cpp').read_text()
h='\n'.join((p.parent/'proposal'/k).read_text().replace('#pragma once\n','') for k in ('activation_quota_matching.hpp','size_preserving_mst_cut.hpp','size_preserving_mst_cut_flat.hpp'))
def once(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b,1)
a='#pragma GCC optimize("O3")'
once(a,a+'\n'+h)
once('    Edges query(const std::vector<int>& part,bool train,bool safe=true) {','''    struct MemorizedCut {int id;std::vector<int> cities;Edges tree;};
    std::vector<MemorizedCut> cut_tape;
    Edges query(const std::vector<int>& part,bool train,bool safe=true) {''')
once('        return answer;', '''        if constexpr(D2_REUSE>0)
            if(part.size()>=4)cut_tape.push_back({used,part,answer});
        return answer;''')

s='''// Independently tested terminal planning for AHC045.
// Frozen base: https://github.com/tokotoko7777/ahc-workspace/blob/d43541d4ae00e9ceda07aabbc6be33318bdc8f11/docs/ahc045-certified-leaf-allocation/src/frozen.cpp
#ifndef D2_DEDUP
#define D2_DEDUP 0
#endif
#ifndef D2_UNION
#define D2_UNION 0
#endif
#ifndef D2_UNION_REQUERY
#define D2_UNION_REQUERY 0
#endif
#ifndef D2_UNION_AUDIT_ASSERT
#define D2_UNION_AUDIT_ASSERT 0
#endif
#ifndef D2_RANK
#define D2_RANK 0
#endif
#ifndef D2_BICUT
#define D2_BICUT 0
#endif
#ifndef D2_REUSE
#define D2_REUSE 0
#endif
#ifndef D2_CUT_FAST
#define D2_CUT_FAST 0
#endif
#ifndef D2_CUT_GEN
#define D2_CUT_GEN 0
#endif
#ifndef D2_CUT_BOUNDCAP
#define D2_CUT_BOUNDCAP 240
#endif
#ifndef D2_CUT_FIXED
#define D2_CUT_FIXED 0
#endif
#ifndef D2_CUT_AFTER
#define D2_CUT_AFTER 0
#endif
#ifndef D2_CUT_CAP
#define D2_CUT_CAP 12
#endif
#ifndef D2_CUT_MS
#define D2_CUT_MS 13
#endif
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
once(a,'''        int taken=0;
        const int cap=pair?(D2_MORE?7:5):(D2_MORE?11:8);
        int local_seen[11];
        for(int i=0;i<(int)near.size()&&taken<cap;++i) {
            const int u=near[i].u;
            if constexpr(D2_DEDUP&&D2_UNION>0)if(!pair&&g[B].size()+1<=size_t(m.limit)&&
                std::find(local_seen,local_seen+taken,u)!=local_seen+taken)continue;
            local_seen[taken++]=u;
            ask.push_back(near[i]);
        }''')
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
a='struct Offer{int A,B,city,in_pair,why;float score;};'
once(a,a.replace('score;','score;int cached=-1;')+'''
    struct UnionProof{int A,B,city,in_pair,A2,city2,in_pair2,query_id;Edges tree;float score;};
    std::vector<UnionProof> full_cache;
    std::vector<int> combo;
    int full_questions=0,full_two=0,free_applied=0,duals_applied=0;
    auto requery=[&](const Offer& z){return g[z.B].size()>2&&(z.cached<0||D2_UNION_REQUERY);};''')
a='        const auto t=pack.front();'
once(a,a+'\n'+(p/'full_probe.inc').read_text())
a='    int applied=0,certs=0;'
once(a,(p/'union_combo.inc').read_text()+'\n'+a)
a='''        const bool pair=g[z.B].size()==2;
        Edges replacement;
        if(!pair){
            if(m.used>=end_total||C::now()+std::chrono::milliseconds(2)>=m.stop)continue;'''
b='''        Edges replacement;
        if(!requery(z)&&z.cached>=0)replacement=full_cache[z.cached].tree;
        if(requery(z)){
            if(m.used>=end_total||C::now()+std::chrono::milliseconds(2)>=m.stop)continue;'''
once(a,b)
a='            std::cerr<<"LATEACTION "<<z.A'
assert s.count(a)==1
s=s.replace(a,'''            if(!requery(z)&&z.cached>=0)
                std::cerr<<"D2INDUCED "<<z.B<<' '<<full_cache[z.cached].query_id<<'\\n';
'''+a,1)
a='            std::swap(g[z.A][0],g[z.B][j]);'
once(a,'            free_applied+=!requery(z)&&z.cached>=0;\n'+a)
a='    if(moves.empty()){'
once(a,'    if(moves.empty()&&combo.empty()){')
a='''#if defined(AHC045_DIAGNOSTIC) || defined(AHC045_LATE_AUDIT)
    std::cerr<<"D2CTRL '''
once(a,(p/'full_commit.inc').read_text()+'\n'+a)
a='    std::cerr<<"D2CTRL "'
once(a,'''    std::cerr<<"D2UNION "<<full_questions<<' '<<full_two<<' '<<full_cache.size()<<' '<<combo.size()<<' '
      <<free_applied<<' '<<duals_applied<<'\\n';
'''+a)
s=s.replace('used+=g[moves[i].B].size()>2','used+=requery(moves[i])')
s=s.replace('current_charge+=g[moves[i].B].size()>2','current_charge+=requery(moves[i])')
s=s.replace('unlimited_charge+=g[moves[i].B].size()>2','unlimited_charge+=requery(moves[i])')
s=s.replace('if(g[moves[i].B].size()>2){if(used>=quota)','if(requery(moves[i])){if(used>=quota)')
a='        for(int h:b)tier[h]=g[h].size()>2;'
once(a,'        for(const auto& z:moves)if(requery(z))tier[z.B]=1;')
a='if constexpr(D2_QUOTA) if(SB_LATE!=3)assert(selected_value>=base_value);'
once(a,'''if constexpr(D2_QUOTA) if(SB_LATE!=3&&selected_value<base_value) {
        // A mixed free/paid target is conservatively charged at the group node.
        // In that case the simple feasible filtered uncapped plan may be better.
        assert(D2_UNION);
        chosen=exact;
    }''')
a='    int extension=0,free_queries=0,paid_before=-1,flow_runs=0;'
once(a,(p/'star_rank.inc').read_text()+'\n'+a)
a='''        std::vector<Triangle> pack;
        auto take=[&](int i){'''
b='''        if constexpr(D2_RANK!=0&&D2_UNION>0){
            const int B=ask[choice].B;
            if(g[B].size()>=3&&g[B].size()+1<=size_t(m.limit)){
                int rank=choice;float best=evaluate_probe(B,ask[choice].u,-1);
                std::array<int,16> seen{};int nSeen=1;seen[0]=ask[choice].u;
                for(int i=0;i<(int)ask.size();++i)if(ask[i].B==B){
                    if(std::find(seen.begin(),seen.begin()+nSeen,ask[i].u)!=seen.begin()+nSeen)continue;
                    if(nSeen==(int)seen.size()||C::now()>=stop)break;
                    seen[nSeen++]=ask[i].u;
                    const float score=evaluate_probe(B,ask[i].u,-1);
                    if(std::tuple{score,value(ask[i]),-i}>std::tuple{best,value(ask[rank]),-rank})rank=i,best=score;
                }
                if constexpr(D2_RANK!=3)choice=rank;
                else if(rank==choice)++rank_shadow_agree;
            }
        }
        std::vector<Triangle> pack;
        auto take=[&](int i){'''
once(a,b)
once('int extension=0,free_queries=0,paid_before=-1,flow_runs=0;',
     'int extension=0,free_queries=0,paid_before=-1,flow_runs=0,rank_shadow_agree=0;')
a='    std::cerr<<"D2CTRL "'
once(a,'''    if constexpr(D2_RANK==3)std::cerr<<"D2RSHADOW "<<rank_shadow_agree<<'\\n';
'''+a)
a='static void late_pair_rescue(Model& m,std::vector<std::vector<int>>& g,std::vector<Edges>& known){'
once(a,(p/'bicut.inc').read_text()+'\n'+a.replace('Edges>& known)', 'Edges>& known,const std::vector<unsigned char>& blocked={},std::vector<unsigned char>* applied_group=nullptr)'))
a='    for(int h=0;h<m.m;++h)if(g[h].size()==1)a.push_back(h);'
once(a,a.replace('++h)if','++h)if(!blocked.empty()&&blocked[h])continue;else if'))
a='    if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);'
once(a,'''    if constexpr(D2_BICUT>0){
        const int save=model.budget;
        model.budget=std::min(save,model.used+SB_LATE_Q);
        if constexpr(D2_CUT_AFTER){
            std::vector<unsigned char> done(model.m);
            if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known,{},&done);
            terminal_mst_cut(model,group,known,done);
        }else{
            auto blocked=terminal_mst_cut(model,group,known);
            if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known,blocked);
        }
        model.budget=save;
    }else if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);''')
a='            std::swap(g[z.A][0],g[z.B][j]);'
once(a,'            if(applied_group)(*applied_group)[z.A]=(*applied_group)[z.B]=1;\n'+a)
s=s.replace('            std::swap(g[z.A][0],g[z.B][x]);std::swap(g[z.A2][0],g[z.B][y]);',
'''            if(applied_group)(*applied_group)[z.A]=(*applied_group)[z.A2]=(*applied_group)[z.B]=1;
            std::swap(g[z.A][0],g[z.B][x]);std::swap(g[z.A2][0],g[z.B][y]);''')
once('static std::vector<unsigned char> terminal_mst_cut', (p/'reuse.inc').read_text()+'\nstatic std::vector<unsigned char> terminal_mst_cut')
once('    }else if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);','''    }else if constexpr(D2_REUSE==1||D2_REUSE==2){
        std::vector<unsigned char> done(model.m);
        if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known,{},&done);
        terminal_reuse_cuts(model,group,known,done);
    }else if constexpr(SB_LATE!=0)late_pair_rescue(model,group,known);''')
(p/'arms.cpp').write_text(s)
