#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('base',type=Path);p.add_argument('out',type=Path)
p.add_argument('--mode',type=int,choices=(1,2),default=2)
a=p.parse_args();root=Path(__file__).resolve().parent;s=a.base.read_text()
def put(x,y):
    global s
    assert s.count(x)==1,x
    s=s.replace(x,y)
h=(root/'library/grouped_conflict.hpp').read_text().replace('#pragma once\n','',1)
i=s.index('namespace ahc_phase {');s=s[:i]+h+'\n'+s[i:]
put('    Plan witnessProposal(int v,int low=1,int high=LAST,int rent=0) {',
    '    Plan witnessProposal(int v,int low=1,int high=LAST,int rent=0,int forbidden=-1) {')
i=s.index('    Plan witnessProposal(')
j=s.index('    int annealed=',i)
u=s[i:j];assert u.count('int q=bestUnused(g);')==1;u=u.replace('int q=bestUnused(g);','int q=bestUnused(g,forbidden);')
s=s[:i]+u+s[j:]
i=s.index('    FrontierTrial frontTrial(');s=s[:i]+(root/'joint_secondary.part').read_text()+'\n'+s[i:]
put('        const int N=cells.size();\n        for(int i=0;i<N;++i){\n            if(Clock::now()>=stop){tr.complete=false;break;}',
'''        const int N=cells.size();
        if constexpr(AF_JOINT_MODE>0){
            int examined=0;
            auto [value,jobs]=chooseSecondaryJoint(cells,lo,hi,stop,examined);
            tr.lanesExamined+=examined;
            if(Clock::now()>=stop)tr.complete=false;
            tr.value+=value;tr.secondary=std::move(jobs);
            for(auto [v,q]:tr.secondary)frontAdd(v,q);
            if(verify){
                assert(exact_valid(root,t,crops,graph,tasks()));
                ++jointVerified;
            }
        } else for(int i=0;i<N;++i){
            if(Clock::now()>=stop){tr.complete=false;break;}''')
put('<<" front_undo_us="<<real.frontRestoreUs<<" front_commit_us="<<real.frontInstallUs<<" witness_pair="',
'''<<" front_undo_us="<<real.frontRestoreUs<<" front_commit_us="<<real.frontInstallUs
                <<" joint_n="<<real.jointN<<" joint_conflict="<<real.jointConflict<<" joint_fast="<<real.jointFast
                <<" joint_options="<<real.jointChoices<<" joint_states="<<real.jointStates<<" joint_val="<<real.jointValue
                <<" joint_empty="<<real.jointEmpty<<" joint_alt="<<real.jointAlt<<" joint_verified="<<real.jointVerified
                <<" joint_us="<<real.jointUs<<" witness_pair="''')
a.out.write_text(f'#define AF_JOINT_MODE {a.mode}\n'+s)
