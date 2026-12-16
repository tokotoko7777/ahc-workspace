#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('out',type=Path)
p.add_argument('--base',default='previous_index')
p.add_argument('--mode',type=int,default=-1,help='-1 control, 0 sequential, 1 exact batch, 2 greedy batch')
p.add_argument('--geom',type=int,default=2)
p.add_argument('--interval',type=int,default=10)
p.add_argument('--lanes',type=int,default=6)
p.add_argument('--window',type=int,default=18)
p.add_argument('--plants',type=int,default=2)
p.add_argument('--masks',type=int,default=2)
p.add_argument('--time',type=int)
p.add_argument('--change',type=int)
p.add_argument('--graph-time',type=int)
p.add_argument('--fixed',action='store_true')
p.add_argument('--fixed-check',action='store_true')
p.add_argument('--tail',type=int,default=0)
p.add_argument('--stagger-delta',type=int,default=3)
p.add_argument('--stagger-pattern',type=int,default=0)
p.add_argument('--early-ms',type=int,default=0)
p.add_argument('--early-adapt',action='store_true')
p.add_argument('--early-follow',type=int,default=0)
p.add_argument('--early-island-only',action='store_true')
p.add_argument('--bound',action='store_true')
p.add_argument('--compare',action='store_true')
p.add_argument('--gate-beam',type=int,default=0)
p.add_argument('--gate-window',type=int,default=24)
p.add_argument('--gate-lanes',type=int,default=7)
p.add_argument('--gate-interval',type=int,default=168)
p.add_argument('--gate-mode',type=int,default=2)
p.add_argument('--wit-index',action='store_true')
p.add_argument('--strict-island',action='store_true')
p.add_argument('--shared-rent',type=int,default=14)
p.add_argument('--graph-regraft',action='store_true')
a=p.parse_args()
here=Path(__file__).resolve().parent
s=(here/(a.base+'.cpp')).read_text()
import re
def change(k,v):
    global s
    m=r'(?m)^#define '+k+r' \d+$'
    if re.search(m,s):s=re.sub(m,f'#define {k} {v}',s,count=1)
    else:s=f'#define {k} {v}\n'+s
if a.time is not None:change('A23_TOTAL',a.time)
if a.change is not None:change('A23_CHANGE',a.change)
if a.graph_time is not None:change('GRAPH_MS',a.graph_time)
if a.fixed:
    # Must precede their #ifndef defaults.
    s='#define A23_FX_TREE 8500\n#define A23_FX_GRAPH 170\n#define A23_FX_CHANGE 1800\n'+s
if a.mode>=0:
    header=(here/'harvest_subset.hpp').read_text().replace('#pragma once\n','',1)
    if a.mode in (3,4):
        header+='\n'+(here/'harvest_stagger.hpp').read_text().replace('#pragma once\n','',1).replace('#include "harvest_subset.hpp"\n','',1)
    if a.mode==7:
        assert not a.compare, 'ordinary counterfactual needs its own witness backup for graph batches'
        s=f'#define A23_GRAPH_REGRAFT {int(a.graph_regraft)}\n'+s
        header+='\n'+(here/'phase_boundary.hpp').read_text().replace('#pragma once\n','',1)
    key='#include <bits/stdc++.h>'
    assert s.count(key)>=1
    s=s.replace(key,key+'\n'+header,1)
    key='    void suggestWitness(Clock::time_point stop,int style,int level,int fixed=0,int rent=0) {'
    assert s.count(key)==1
    part=(here/'sync_batch.part').read_text()
    if a.mode in (3,4):
        marker='    int harvestBatch('
        part=part.replace(marker,(here/'stagger_batch.part').read_text()+'\n'+marker,1)
    if a.mode in (5,6):
        marker='    int harvestBatch('
        part=part.replace(marker,(here/'shared_end.part').read_text()+'\n'+marker,1)
    if a.mode==7:
        marker='    int harvestBatch('
        part=part.replace(marker,(here/'graph_batch.part').read_text()+'\n'+marker,1)
    s=s.replace(key,part+'\n'+key+'\n        inventoryIslands();',1)
    key='            int y='
    fri=s.index(key,s.index('    void suggestWitness('))
    g='&&!islands.empty()' if a.strict_island else ''
    s=s[:fri]+s[fri:].replace(key,key+
      f'i%{a.interval}=={a.interval-1}{g}?harvestBatch(v,batchRng,fixed?Clock::time_point::max():stop):',1)
    key='        inventoryIslands();'
    s=s.replace(key,key+'\n        Rng batchRng;',1)
    key='<<" witness_pair="'
    assert s.count(key)==1
    s=s.replace(key,'''<<" batch_try="<<real.batchTrials<<" batch_built="<<real.batchBuilt<<" batch_dp="<<real.batchDp
        <<" batch_kept="<<real.batchWin<<" batch_gain="<<real.batchValue<<" batch_jobs="<<real.batchJobs
        <<" batch_island="<<real.batchIsland<<" batch_gate="<<real.batchGate<<" batch_sync="<<real.batchSizes
        <<" batch_states="<<real.batchStates<<" batch_steps="<<real.batchTransitions<<" batch_paid="<<real.batchPaid
        <<" batch_skips="<<real.batchBoundSkips<<" batch_counterfactual="<<real.batchCompared
        <<" batch_counter_win="<<real.batchCompWins<<" batch_counter_loss="<<real.batchCompLosses
        <<" batch_counter_delta="<<real.batchCompDelta '''+key,1)
    if a.mode in (3,4):
        key='<<" witness_pair="'
        s=s.replace(key,'<<" batch_double="<<real.doubleSelected<<" batch_double_kept="<<real.doubleKept '+key,1)
    if a.mode in (5,6):
        key='<<" witness_pair="'
        s=s.replace(key,'<<" end_built="<<real.endBuilt<<" end_matched="<<real.endMatched<<" end_selected="<<real.endSelected'
                        '<<" end_kept="<<real.endKept<<" end_gain="<<real.endValue '+key,1)
    if a.mode==7:
        key='<<" witness_pair="'
        s=s.replace(key,'''<<" q_stage="<<real.realStages<<" q_masks="<<real.realMaskTests<<" q_matched="<<real.realMatched
                <<" q_kept="<<real.realKept<<" q_gain="<<real.realValue<<" q_cert="<<real.realCerts '''+key,1)
    s=f'#define A23_SHARED_RENT {a.shared_rent}\n'+s
    s=(f'#define A23_BATCH_BOUND {int(a.bound)}\n#define A23_BATCH_COMPARE {int(a.compare)}\n'
       f'#define A23_STAG_DELTA {a.stagger_delta}\n#define A23_STAG_PATTERN {a.stagger_pattern}\n'
       f'#define A23_BATCH_GEOM {a.geom}\n#define A23_BATCH_WINDOW {a.window}\n#define A23_BATCH_LANES {a.lanes}\n'
       f'#define A23_BATCH_PLANTS {a.plants}\n#define A23_BATCH_MASKS {a.masks}\n#define A23_BATCH_MODE {a.mode}\n'
       f'#define A23_BATCH_CHECK {int(a.fixed_check)}\n')+s
if a.early_ms:
    s=f'#define A23_EARLY_ADAPT {int(a.early_adapt)}\n#define A23_EARLY_FOLLOW {a.early_follow}\n#define A23_EARLY_ISLAND_ONLY {int(a.early_island_only)}\n'+s
    assert a.mode>=0
    marker='    void suggestWitness(Clock::time_point stop,int style,int level,int fixed=0,int rent=0) {'
    s=s.replace(marker,(here/'early_batch.part').read_text()+'\n'+marker,1)
    key='        auto [gain,tries]=real.append(candidate,opt,A23_FINISH_PASS?stop:opt);'
    assert s.count(key)==1
    mix=f"""        const auto earlyStop=min(opt,Clock::now()+chrono::milliseconds({a.early_ms}));
        plan.diag.raw+=real.earlyHarvest(earlyStop,A23_FX_GRAPH!=0);
        candidate=real.tasks();
        cerr<<" early_batch_n="<<real.earlyBatchTries<<" early_batch_kept="<<real.earlyBatchKept
            <<" early_batch_points="<<real.earlyBatchValue<<" early_batch_sync="<<real.earlyBatchSync
            <<" early_follow_n="<<real.earlyFollowN<<" early_follow_kept="<<real.earlyFollowKept<<" early_follow_gain="<<real.earlyFollowGain<<" early_batch_stop="<<real.earlyBatchStop<<" early_batch_us="<<real.earlyBatchUs<<' ';
"""
    s=s.replace(key,mix+key,1)
if a.gate_beam:
    key="    int slabTried="
    assert s.count(key)==1
    s=s.replace(key,(here/'gate_window.part').read_text()+'\n'+key,1)
    key="    Planner plan(root,t,crop,parent,child,order,ans);"
    s=s.replace(key,key+'\n    plan.initGateKinds(); Rng gateRng;',1)
    key="        ++passes;"
    s=s.replace(key,key+
        f'\n        if(!internals.empty()&&passes%{a.gate_interval}==0){{'
        'plan.windowGate(internals[gateRng.index(internals.size())],gateRng,A23_FX_TREE?Clock::time_point::max():treeStop);continue;}',1)
    key="if(lane[v].empty() || subLeaves[v].empty())return false;"
    s=s.replace(key,"if(children[v].empty() || lane[v].empty() || subLeaves[v].empty())return false;",1)
    key="        const auto gm=Clock::now();"
    s=s.replace(key,"""        if(!exact_valid(root,t,crop,adj,candidate)){
            plan.diag.fallback=1;plan.diag.raw=plan.diag.initial;
            cerr<<" gate_first_fallback=1 ";
            return plan.diag;
        }
"""+key,1)
    key="    auto candidate=plan.tasks();"
    s=s.replace(key,key+"""
    cerr<<" gate_win_n="<<plan.windowN<<" gate_win_built="<<plan.windowBuilt<<" gate_win_plans="<<plan.windowPlans
        <<" gate_win_kept="<<plan.windowWin<<" gate_win_gain="<<plan.windowGain<<" gate_win_paid="<<plan.windowOld
        <<" gate_win_anchors="<<plan.windowAnchors<<" gate_win_fits="<<plan.windowFit<<' ';
""",1)
    s=(f'#define A23_GATE_WINDOW {a.gate_window}\n#define A23_GATE_LANES {a.gate_lanes}\n#define A23_GATE_TESTMODE {a.gate_mode}\n'
       f'#define A23_GATE_BEAM {a.gate_beam}\n')+s
if a.wit_index:
    cls=s.index("class PhaseAccess")
    marker="    vector<vector<pair<int,vector<int>>>> types;"
    j=s.index(marker,cls)
    s=s[:j]+s[j:].replace(marker,marker+"\n    uint8_t firstWitType[LAST+2][LAST+2]{};",1)
    marker="            types[e].emplace_back(s,move(groups[e][s]));"
    j=s.index(marker,s.index("    void initializeTypeIndex()",cls))
    s=s[:j]+s[j:].replace(marker,marker+"""
        for(int e=1;e<=t;++e){
            int k=0;
            for(int s=1;s<=t+1;++s){
                while(k<int(types[e].size())&&types[e][k].first<s)++k;
                firstWitType[e][s]=k;
            }
        }
""",1)
    for name in ("witnessProposal(int v", "virtualSingle(int v"):
        p=s.index(name)
        m="        for(int e=1;e<=high;++e){"
        j=s.index(m,p)
        extra="""
        int firstActual[LAST+2];
        firstActual[high+1]=high+1;
        for(int d=high;d>=1;--d)firstActual[d]=anchor[d]==d?d:firstActual[d+1];
"""
        s=s[:j]+extra+s[j:]
        p=s.index(name)
        marker="            for(auto& [s,g]:types[e]){"
        j=s.index(marker,p)
        replace="""            const auto& row=types[e];
            for(int k=firstWitType[e][firstActual[lo]];k<int(row.size());++k){
                const auto& [s,g]=row[k];"""
        s=s[:j]+s[j:].replace(marker,replace,1)
a.out.write_text(s)
