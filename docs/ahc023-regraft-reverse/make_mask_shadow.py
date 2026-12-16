#!/usr/bin/env python3
from pathlib import Path
import argparse,subprocess,tempfile
p=argparse.ArgumentParser()
p.add_argument('base',type=Path);p.add_argument('out',type=Path)
a=p.parse_args()
root=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as q:
    q=Path(q);slow=q/'original.cpp';fast=q/'all.cpp'
    subprocess.run(['python3','-B',root/'make_graph_lazy.py',a.base,slow],check=True)
    subprocess.run(['python3','-B',root/'make_backward_masks.py',a.base,fast,'--lazy'],check=True)
    s=slow.read_text();r=fast.read_text()
    a0=s.index('    BatchPlan chooseGraphBatch(')
    a1=s.index('    void repairBatchCert(',a0)
    b0=r.index('    BatchPlan chooseGraphBatch(')
    b1=r.index('    void repairBatchCert(',b0)
    h0=r.index('namespace ahc_reverse_harvest {')
    h1=r.index('namespace ahc_phase {',h0)
    first=s[a0:a1].replace('chooseGraphBatch(', 'chooseGraphFour(')
    second=r[b0:b1].replace('chooseGraphBatch(', 'chooseGraphAll(')
    wrapper='''    int maskShadowCount=0,maskShadowStrictlyBetter=0,maskShadowSums=0,maskShadowNew=0;
    long long maskShadowFourUs=0,maskShadowAllUs=0;
    BatchPlan chooseGraphBatch(const vector<int>& cells,int p,int hi,int door,Clock::time_point stop){
        const auto begin=Clock::now();
        auto v=chooseGraphFour(cells,p,hi,door,stop);
        if(maskShadowCount<60){
            const auto mid=Clock::now();
            auto a=chooseGraphAll(cells,p,hi,door,Clock::time_point::max());
            const auto end=Clock::now();
            assert(a.value>=v.value);
            maskShadowStrictlyBetter+=a.value>v.value;
            maskShadowNew+=v.value<0&&a.value>=0;
            maskShadowSums+=max(0,a.value)-max(0,v.value);
            ++maskShadowCount;
            maskShadowFourUs+=chrono::duration_cast<chrono::microseconds>(mid-begin).count();
            maskShadowAllUs+=chrono::duration_cast<chrono::microseconds>(end-mid).count();
        }
        return v;
    }
'''
    s=s[:a0]+first+second+wrapper+s[a1:]
    j=s.index('namespace ahc_phase {');s=s[:j]+r[h0:h1]+s[j:]
    x='<<" split_shadow_loss="<<real.splitShadowLosses<<" split_shadow_us="<<real.splitShadowUs<<" witness_pair="'
    assert s.count(x)==1
    s=s.replace(x,'''<<" split_shadow_loss="<<real.splitShadowLosses<<" split_shadow_us="<<real.splitShadowUs
                <<" mask_n="<<real.maskShadowCount<<" mask_win="<<real.maskShadowStrictlyBetter
                <<" mask_gain="<<real.maskShadowSums<<" mask_new="<<real.maskShadowNew
                <<" mask_four_us="<<real.maskShadowFourUs<<" mask_all_us="<<real.maskShadowAllUs<<" witness_pair="''')
    a.out.write_text(s)
