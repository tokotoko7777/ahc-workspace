#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('base',type=Path)
p.add_argument('out',type=Path)
p.add_argument('--mode',type=int,choices=(0,1,2,3),default=2)
p.add_argument('--shadow',action='store_true')
p.add_argument('--test-trial',action='store_true')
p.add_argument('--fixed',action='store_true')
p.add_argument('--wide',action='store_true')
a=p.parse_args()
root=Path(__file__).resolve().parent
s=a.base.read_text()
def add(file):
    q=file.read_text().replace('#pragma once\n','',1)
    return q.replace('#include "reverse_harvest_masks.hpp"\n','',1)
x=s.index('namespace ahc_phase {')
s=s[:x]+add(root/'library/harvest_frontier.hpp')+'\n'+s[x:]
start=s.index('    BatchPlan chooseGraphBatch(')
stop=s.index('    void repairBatchCert(',start)
collect=s[start:stop].replace('    BatchPlan chooseGraphBatch(','    vector<BatchPlan> collectGraphFrontier(',1)
i=collect.index('        const auto result=ahc_reverse_harvest::solve')
collect=collect[:i]+'''        const auto answer=ahc_harvest_frontier::solve(script,possible,2,AF_CAP,
            AF_SLACK,[&](int h,unsigned m){
            const auto x=solve(h+2,m);
            return ahc_harvest_frontier::Visible{x.reach,x.ok};
        },[&]{return Clock::now()>=stop;});
        ++batchDp;batchTransitions+=answer.transitions;
        vector<BatchPlan> pool;
        for(auto& result:answer.options){
            BatchPlan best;
            best.value=result.value;best.sync=std::popcount(result.mask);best.wave=4;
            for(int d=0;d<K;++d){
                int j=0;
                for(unsigned b=result.now[d];b;b&=b-1)
                    best.jobs.emplace_back(cells[std::countr_zero(b)],Slot{ids[d][j++],p});
            }
            pool.push_back(move(best));
        }
        realMatched+=!pool.empty();
        return pool;
    }
'''
s=s[:stop]+collect+s[stop:]
i=s.index('    int harvestBatch(')
s=s[:i]+(root/'frontier_trial.part').read_text()+'\n'+s[i:]
needle='''        if(removed<2){rollback();return 0;}
        ++batchBuilt;
        int gain=0,sync=0,wave=0;'''
assert s.count(needle)==1
s=s.replace(needle,'''        if(removed<2){rollback();return 0;}
        ++batchBuilt;
        if constexpr(AF_MODE||AF_SHADOW){
            int p=lo;
            if(!saved[0].empty())
                for(auto z:saved[0])if(z.p>=lo&&z.p<=lo+3&&crops[z.id].end<=hi){p=z.p;break;}
            if constexpr(AF_MODE)return frontBatch(cells,saved,lo,hi,paid,door,p,rng,stop,false);
            else if(frontCompare<54 && frontN+frontNoGraph<130){
                frontNoGraph+=1;
                frontBatch(cells,saved,lo,hi,paid,door,p,rng,Clock::time_point::max(),true);
            }
        }
        int gain=0,sync=0,wave=0;''')
needle='<<" split_shadow_loss="<<real.splitShadowLosses<<" split_shadow_us="<<real.splitShadowUs<<" witness_pair="'
assert s.count(needle)==1,needle
s=s.replace(needle,'''<<" split_shadow_loss="<<real.splitShadowLosses<<" split_shadow_us="<<real.splitShadowUs
                <<" front_offers="<<real.frontOffers<<" front_valid="<<real.frontN<<" front_multi="<<real.frontMulti
                <<" front_try="<<real.frontTry<<" front_repack="<<real.frontRepack<<" front_kept="<<real.frontChosen
                <<" front_alt="<<real.frontNonPrimary<<" front_nograph="<<real.frontNoGraph
                <<" front_shadow="<<real.frontCompare<<" front_diff="<<real.frontDelta
                <<" front_win="<<real.frontWin<<" front_loss="<<real.frontLoss
                <<" front_first="<<real.frontBaseGain<<" front_same="<<real.frontSameGain<<" front_other="<<real.frontOtherGain
                <<" front_primary_gap="<<real.frontPrimaryGap<<" front_secondary="<<real.frontSecondary
                <<" front_try_cert="<<real.frontTrialCert<<" front_cancel="<<real.frontTrialCancel<<" front_check="<<real.frontCheck
                <<" front_plan_us="<<real.frontPoolUs<<" front_trial_us="<<real.frontTrialsUs
                <<" front_undo_us="<<real.frontRestoreUs<<" front_commit_us="<<real.frontInstallUs<<" witness_pair="''')
pre=f'#define AF_MODE {a.mode}\n#define AF_SHADOW {int(a.shadow)}\n#define AF_TEST_TRIAL {int(a.test_trial)}\n#define AF_CAP 3\n#define AF_SLACK {12 if a.wide else 6}\n'
if a.fixed:
    if '#define A23_FX_TREE 8500' not in s:
        pre+='#define A23_FX_TREE 8500\n#define A23_FX_GRAPH 170\n#define A23_FX_CHANGE 1800\n'
    s=s.replace('#define A23_BATCH_CHECK 0','#define A23_BATCH_CHECK 1',1)
a.out.write_text(pre+s)
