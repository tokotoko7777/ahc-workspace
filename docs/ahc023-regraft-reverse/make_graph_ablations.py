#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('parent',type=Path)
p.add_argument('out',type=Path)
p.add_argument('--mode',type=int,choices=(1,2,3),default=3)
p.add_argument('--shadow',action='store_true')
p.add_argument('--lazy-generator',type=Path)
a=p.parse_args()
s=a.parent.read_text()
def rn(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
rn('    int realStages=0,realMaskTests=0,realMatched=0,realKept=0,realValue=0,realCerts=0;',
'''    int realStages=0,realMaskTests=0,realMatched=0,realKept=0,realValue=0,realCerts=0;
    int splitPrimaryKept=0,splitWithNewPath=0,splitPrimaryNet=0,splitSecondaryNet=0,splitRecovered=0;
    int splitOffered=0,splitOfferedPrimary=0,splitShadowN=0,splitShadowWins=0,splitShadowLosses=0;
    int splitShadowDirect=0,splitShadowGains=0;
    long long splitShadowUs=0;''')
rn('        int installedGraph=0;', '''        int installedGraph=0;
        int primaryValue=0;
        bool newPath=false;
        int shadowOrdinary=-1;''')
rn('            if(best.value+36<=paid)best.value=-1;',
'''            if(best.value>0){++splitOffered;splitOfferedPrimary+=(best.value>paid);}
            if constexpr(A23_SPLIT_MODE==3){if(best.value+36<=paid)best.value=-1;}
            else if(best.value<=paid)best.value=-1;''')
rn('                for(auto [v,z]:best.jobs)install(v,z);',
'''#if A23_BATCH_MODE==7 && A23_GRAPH_REGRAFT
                primaryValue=best.value;
                if constexpr(A23_SPLIT_SHADOW)if(splitShadowN<42){
                    const auto clock=Clock::now();
                    shadowOrdinary=0;
                    JobList ordinary;
                    for(int v:cells){
                        auto [val,extra]=witnessProposal(v,lo,hi,0);
                        shadowOrdinary+=val;
                        for(auto q:extra){
                            witnessPaint(v,q,1);lanes[v].push_back(q);ordinary.emplace_back(v,q);
                        }
                    }
                    for(auto it=ordinary.rbegin();it!=ordinary.rend();++it){
                        const auto [v,q]=*it;
                        assert(lanes[v].back().id==q.id);
                        lanes[v].pop_back();witnessPaint(v,q,-1);
                    }
                    ++splitShadowN;
                    splitShadowDirect+=max(paid,primaryValue)-max(paid,shadowOrdinary);
                    splitShadowUs+=chrono::duration_cast<chrono::microseconds>(Clock::now()-clock).count();
                }
#endif
                for(auto [v,z]:best.jobs)install(v,z);''')
rn('                repairBatchCert(a,b,rng,&oldTrees);',
'''                repairBatchCert(a,b,rng,&oldTrees);
                newPath=!oldTrees.empty();''')
rn('''        for(int v:cells){
            if(Clock::now()>=stop)break;
            auto [w,jobs]=witnessProposal(v,lo,hi,0);
            gain+=w;for(auto z:jobs)install(v,z);
        }''','''        if(A23_SPLIT_MODE!=1||wave!=4)for(int v:cells){
            if(Clock::now()>=stop)break;
            auto [w,jobs]=witnessProposal(v,lo,hi,0);
            gain+=w;for(auto z:jobs)install(v,z);
        }
#if A23_BATCH_MODE==7 && A23_GRAPH_REGRAFT
        if(shadowOrdinary>=0){
            const int delta=max(paid,gain)-max(paid,shadowOrdinary);
            splitShadowGains+=delta;splitShadowWins+=delta>0;splitShadowLosses+=delta<0;
        }
#endif''')
rn('        if(wave==4){++realKept;realValue+=gain-paid;}',
'''        if(wave==4){
            ++realKept;realValue+=gain-paid;
            splitPrimaryKept+=primaryValue>paid;
            splitRecovered+=primaryValue<=paid;
            splitWithNewPath+=newPath;
            splitPrimaryNet+=primaryValue-paid;
            splitSecondaryNet+=gain-primaryValue;
        }''')
rn('                <<" q_kept="<<real.realKept<<" q_gain="<<real.realValue<<" q_cert="<<real.realCerts <<" witness_pair="',
'''                <<" q_kept="<<real.realKept<<" q_gain="<<real.realValue<<" q_cert="<<real.realCerts
                <<" split_offered="<<real.splitOffered<<" split_raw_positive="<<real.splitOfferedPrimary
                <<" split_direct="<<real.splitPrimaryKept<<" split_recover="<<real.splitRecovered<<" split_new_route="<<real.splitWithNewPath
                <<" split_primary_net="<<real.splitPrimaryNet<<" split_secondary="<<real.splitSecondaryNet
                <<" split_shadow="<<real.splitShadowN<<" split_primary_delta="<<real.splitShadowDirect
                <<" split_combined_delta="<<real.splitShadowGains<<" split_shadow_win="<<real.splitShadowWins
                <<" split_shadow_loss="<<real.splitShadowLosses<<" split_shadow_us="<<real.splitShadowUs<<" witness_pair="''')
s=f'#define A23_SPLIT_MODE {a.mode}\n#define A23_SPLIT_SHADOW {int(a.shadow)}\n'+s
a.out.write_text(s)
if a.lazy_generator:
    import subprocess
    tmp=a.out.with_name(a.out.name+'.next')
    subprocess.run(['python3','-B',a.lazy_generator,a.out,tmp],check=True)
    tmp.replace(a.out)
