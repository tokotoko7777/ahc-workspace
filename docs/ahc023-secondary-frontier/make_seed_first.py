#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('base',type=Path);p.add_argument('out',type=Path)
p.add_argument('--mode',type=int,default=2,choices=[1,2])
a=p.parse_args();root=Path(__file__).resolve().parent;s=a.base.read_text()
i=s.index('    int frontBatch(')
s=s[:i]+(root/'seed_first.part').read_text()+'\n'+s[i:]
x='''        vector<BatchPlan> options;
        if(plant<hi-2)options=collectGraphFrontier(cells,plant,hi,door,stop);
        for(auto& x:options)if(x.value+36<=paid)x.value=-1;'''
y='''        vector<BatchPlan> options;
        int anch=-1,anchReward=0;Slot seedSlot{};
        if(!observations&&(AF_SEED_MODE==1||batchTrials%2==0)){
            const auto clock=Clock::now();
            ++seedFirstN;
            auto [v,q]=findSeedFirst(cells,lo,hi,plant,stop);
            if(v>=0){
                anch=v;seedSlot=q;anchReward=reward(q.id);
                frontAdd(anch,seedSlot);++seedFirstFound;seedFirstRaw+=anchReward;
            }
            seedFirstUs+=chrono::duration_cast<chrono::microseconds>(Clock::now()-clock).count();
        }
        if(plant<hi-2)options=collectGraphFrontier(cells,plant,hi,door,stop);
        if(anch>=0){
            frontUndo(anch,seedSlot);
            if(options.empty()){
                options.push_back(BatchPlan{});options.back().value=0;options.back().wave=4;
                ++seedFirstOnly;
            }
            for(auto& q:options){
                q.jobs.insert(q.jobs.begin(),{anch,seedSlot});
                q.value+=anchReward;
            }
        }
        for(auto& x:options)if(x.value+36<=paid)x.value=-1;'''
assert s.count(x)==1;s=s.replace(x,y)
x='''        ++frontChosen;
        frontNonPrimary+='''
assert s.count(x)==1;s=s.replace(x,'''        ++frontChosen;
        seedFirstKept+=anch>=0;
        frontNonPrimary+=''')
x='<<" front_commit_us="<<real.frontInstallUs'
assert s.count(x)==1;s=s.replace(x,x+'''
                <<" seed_first_trials="<<real.seedFirstN<<" seed_first_found="<<real.seedFirstFound
                <<" seed_first_only="<<real.seedFirstOnly<<" seed_first_kept="<<real.seedFirstKept
                <<" seed_first_raw="<<real.seedFirstRaw<<" seed_first_us="<<real.seedFirstUs''')
a.out.write_text(f'#define AF_SEED_MODE {a.mode}\n'+s)
