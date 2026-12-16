#!/usr/bin/env python3
"""Reuse a known exact opening-only tree for descendant masks within a window."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-share-bounds.cpp').read_text()
def put(a,b):
 global s
 assert s.count(a)==1,(s.count(a),a)
 s=s.replace(a,b)
put('namespace share17 {\nstatic constexpr I64 INF','''#ifndef AHC017_SHARE_RETAIN_PREFIX
#define AHC017_SHARE_RETAIN_PREFIX 1
#endif
namespace share17 {
static constexpr I64 INF''')
put('prefix_eval=0,endpoint_raised=0,endpoint_infinite=0;',
    'prefix_eval=0,endpoint_raised=0,endpoint_infinite=0,prefix_meet=0,prefix_roots=0,prefix_changed=0;')
put('    bool live_stats=true;\n    // Starting','''    bool live_stats=true;
    Tree* retained=nullptr;
    std::array<int,AHC017_SHARE_D> retained_mask{};
    std::array<unsigned,AHC017_SHARE_D> retained_changed{};
    // Starting''')
put('        if(live_stats)++profile.actual_day_costs;', '''        if(live_stats)++profile.actual_day_costs;
        unsigned changed_roots=0;
        const unsigned relax=mask&prev;
        const bool able=AHC017_SHARE_RETAIN_PREFIX&&retained&&t;
        const bool use=able&&nc>0&&no>0&&retained_mask[j]==int(relax)+1;
        if(use&&live_stats)++profile.prefix_meet;''')
put('''            if(no<=1&&nc<=1)
                sparse17::ledger(system,sr,d,no?opens[0]:-1,nc?closes[0]:-1,z,stats);
            else bundle17::update(system,sr,d,opens,no,closes,nc,z,stats);
            if(!z.connected){if(live_stats)++profile.closed;return INF;}
            gain+=I64(sites.weight[i])*(z.sum-sr.sum);''','''            if(use){
                const auto& mid=(retained_changed[j]>>i&1)?retained[j*sites.count+i]:sr;
                if(nc==1)sparse17::ledger(system,mid,d,-1,closes[0],z,stats);
                else bundle17::update(system,mid,d,nullptr,0,closes,nc,z,stats);
                if(live_stats)++profile.prefix_roots;
            }else if(no<=1&&nc<=1)
                sparse17::ledger(system,sr,d,no?opens[0]:-1,nc?closes[0]:-1,z,stats);
            else bundle17::update(system,sr,d,opens,no,closes,nc,z,stats);
            if(!z.connected){if(live_stats)++profile.closed;return INF;}
            gain+=I64(sites.weight[i])*(z.sum-sr.sum);
            if(able&&do_bound&&z.changed){
                auto& save=retained[j*sites.count+i];save.source=sr.source;
                system.commit(save,z);changed_roots|=1u<<i;
                if(live_stats)++profile.prefix_changed;
            }''')
put('''        if constexpr(AHC017_SHARE_ENDPOINTS)if(do_bound)deepen(*t,j,mask,endpoint,gain);''','''        if constexpr(AHC017_SHARE_ENDPOINTS)if(do_bound){
            deepen(*t,j,mask,endpoint,gain);
            if(able){retained_mask[j]=int(mask)+1;retained_changed[j]=changed_roots;}
        }''')
put('    std::vector<::Patch> saved;\n    SearchRng rng{0x714a8b2ce8175f4bull};','''    std::vector<::Patch> saved;
    std::unique_ptr<Tree[]> retained;
    SearchRng rng{0x714a8b2ce8175f4bull};''')
put('explicit Live(int n):saved(AHC017_SHARE?AHC017_SHARE_D*n:0) {}','''explicit Live(int n):saved(AHC017_SHARE?AHC017_SHARE_D*n:0),
        retained(AHC017_SHARE&&AHC017_SHARE_RETAIN_PREFIX?new Tree[AHC017_SHARE_D*n]:nullptr) {}''')
put('LocalCost local{sys,sites,w,tree,tx,stats.update,stop,!AHC017_FIXED_PROPOSALS,true};',
    'LocalCost local{sys,sites,w,tree,tx,stats.update,stop,!AHC017_FIXED_PROPOSALS,true,retained.get()};')
put('''<<" share_endpoint_bad="<<sh.endpoint_infinite<<' ';''','''<<" share_endpoint_bad="<<sh.endpoint_infinite
             <<" prefix_reused="<<sh.prefix_meet<<" prefix_reused_roots="<<sh.prefix_roots
             <<" prefix_saved_roots="<<sh.prefix_changed<<' ';''')
(p/'engine-prefix-stash.cpp').write_text(s)
