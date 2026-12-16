#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('slow',type=Path);p.add_argument('out',type=Path)
p.add_argument('--lazy',action='store_true')
a=p.parse_args()
root=Path(__file__).resolve().parent
s=a.slow.read_text()
if a.lazy:
    import subprocess
    tmp=a.out.with_suffix('.original-lazy.tmp')
    subprocess.run(['python3','-B',root/'make_graph_lazy.py',a.slow,tmp],check=True)
    s=tmp.read_text();tmp.unlink()
i=s.index('        const unsigned includeDoor=')
j=s.index('    void repairBatchCert(',i)
detail='solve(h+2,m)' if a.lazy else 'table[h+2][m]'
s=s[:i]+'''        vector<ahc_reverse_harvest::Day> script(K);
        for(int d=0;d<K;++d){
            script[d].eligible=eligible[d];script[d].cap=size[d];
            for(int i=0;i<=size[d];++i)script[d].payoff[i]=totals[d][i];
        }
        const auto result=ahc_reverse_harvest::solve(script,possible,2,[&](int h,unsigned m){
            if(h<0)h=-1; // index 1 is the first post-planting calendar phase.
            const auto x='''+detail+''';
            return ahc_reverse_harvest::Visible{x.reach,x.ok};
        },[&]{return Clock::now()>=stop;});
        ++batchDp;batchTransitions+=result.transitions;
        if(result.value<0)return {};
        BatchPlan best;
        best.value=result.value;best.sync=std::popcount(result.mask);best.wave=4;
        for(int d=0;d<K;++d){
            int j=0;
            for(unsigned b=result.now[d];b;b&=b-1)
                best.jobs.emplace_back(cells[std::countr_zero(b)],Slot{ids[d][j++],p});
        }
        ++realMatched;
        return best;
    }
'''+s[j:]
i=s.index('namespace ahc_phase {')
header=(root/'library/reverse_harvest_masks.hpp').read_text().replace('#pragma once\n','',1)
s=s[:i]+header+'\n'+s[i:]
a.out.write_text(s)
