#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('base',type=Path);p.add_argument('out',type=Path)
p.add_argument('--verify',action='store_true')
a=p.parse_args();root=Path(__file__).resolve().parent;s=a.base.read_text()
i=s.index('namespace ahc_phase {')
h=(root/'library/calendar_upper.hpp').read_text().replace('#pragma once\n','',1)
s=s[:i]+h+'\n'+s[i:]
i=s.index('    struct FrontierTrial {')
s=s[:i]+(root/'frontier_bound.part').read_text()+'\n'+s[i:]
x='''            auto x=frontTrial(p,cells,lo,hi,seed,stop,j,checked);
            if(!x.complete)break;
            if(x.value>best){best=x.value;best_j=j;selected=std::move(x);}'''
assert s.count(x)==1
s=s.replace(x,'''            int upper=0;
            if(j>0||AF_BOUND_VERIFY)upper=frontUpper(cells,p,lo,hi);
            if(j>0&&upper<=best&&!AF_BOUND_VERIFY){++frontBoundSkipped;continue;}
            auto x=frontTrial(p,cells,lo,hi,seed,stop,j,checked);
            if constexpr(AF_BOUND_VERIFY){
                if(x.complete){assert(x.value<=upper);++frontBoundChecked;}
                if(j>0&&upper<=best)++frontBoundTight;
            }
            if(!x.complete)break;
            if(x.value>best){best=x.value;best_j=j;selected=std::move(x);}''')
x='<<" front_undo_us="<<real.frontRestoreUs<<" front_commit_us="<<real.frontInstallUs'
assert s.count(x)==1
s=s.replace(x,x+'''
                <<" front_bound_skip="<<real.frontBoundSkipped<<" front_bound_tight="<<real.frontBoundTight
                <<" front_bound_check="<<real.frontBoundChecked<<" front_bound_us="<<real.frontBoundUs
                <<" front_bound_build_us="<<real.frontBoundBuildUs''')
a.out.write_text('#define AF_BOUND_VERIFY '+str(int(a.verify))+'\n'+s)
