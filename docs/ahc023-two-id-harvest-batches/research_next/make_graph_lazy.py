#!/usr/bin/env python3
"""Make a separate graph-regraft experiment; no frozen contest binary changes."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('prior',type=Path)
p.add_argument('out',type=Path)
a=p.parse_args()
s=a.prior.read_text()
i=s.index('        vector<array<ahc_phase::Boundary::Answer,MAXMASK>> table(K+2);')
j=s.index('        array<int,LANES> limits{},counts{};',i)
assert '        for(int d=p-1;d<=hi;++d){' in s[i:j]
new='''        struct LazyBoundary {
            std::optional<ahc_phase::Boundary> state;
            std::array<ahc_phase::Boundary::Answer,MAXMASK> answers;
            std::bitset<MAXMASK> seen;
        };
        vector<LazyBoundary> lazy(K+2);
        auto solve=[&](int k,unsigned q){
            auto& row=lazy[k];
            if(!row.state){
                const int d=p-1+k;
                auto A=d<t?&demand[0][d+1]:&none;
                auto B=d>0?&demand[1][d]:&none;
                row.state.emplace(graph,root,cells,blocked[1][d],*A,*B);
                ++realStages;
            }
            if(!row.seen.test(q)){
                row.answers[q]=row.state->solve(q);
                row.seen.set(q);++realMaskTests;
            }
            return row.answers[q];
        };
        if(!solve(0,0).ok)return {};
        const unsigned visible=solve(0,0).reach&full;
'''
s=s[:i]+new+s[j:]
changes=[
 ('table[x+2][0].reach','solve(x+2,0).reach'),
 ('table[1][k].ok','solve(1,k).ok'),
 ('                const auto& state=table[h+2];\n',''),
 ('if(state[rest].ok)','if(solve(h+2,rest).ok)'),
 ('const auto q=state[rest^a];','const auto q=solve(h+2,rest^a);')
]
for x,y in changes:
    assert s.count(x)==1,x
    s=s.replace(x,y)
a.out.write_text(s)
