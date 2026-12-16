#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('base',type=Path)
p.add_argument('out',type=Path)
p.add_argument('--mode',type=int,choices=(1,2,3),default=2)
p.add_argument('--reserve',type=int,default=90)
p.add_argument('--trace-only',action='store_true')
p.add_argument('--cut',action='store_true')
a=p.parse_args()
root=Path(__file__).resolve().parent
header=(root/'library/reverse_planting.hpp').read_text().replace('#pragma once\n','',1)
header+=(root/'library/harvest_cut_bound.hpp').read_text().replace('#pragma once\n','',1)
part=(root/'reverse_rescue.part').read_text()
s=a.base.read_text()
at=s.index('#ifndef AHC023_GATE_TEST_ONLY\nint main() {')
x=f'#define RESEARCH_REVERSE_MODE {a.mode}\n#define RESEARCH_REVERSE_RESERVE {a.reserve}\n#define RESEARCH_REVERSE_CUT {int(a.cut)}\n'
if a.trace_only:
    s='#define AHC023_GATE_TEST_ONLY\n'+s+'\n'+header+'\n'+part+'''
int main(){
    using namespace std;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    int T,H,W,R,k,Q;cin>>T>>H>>W>>R;
    vector<vector<int>> g(H*W);string line;
    auto edge=[&](int u,int v){g[u].push_back(v);g[v].push_back(u);};
    for(int i=0;i<H-1;++i){cin>>line;for(int j=0;j<W;++j)if(line[j]=='0')edge(i*W+j,(i+1)*W+j);}
    for(int i=0;i<H;++i){cin>>line;for(int j=0;j<W-1;++j)if(line[j]=='0')edge(i*W+j,i*W+j+1);}
    cin>>k;vector<Crop> c(k);
    for(auto& x:c)cin>>x.start>>x.end;
    cin>>Q;vector<Task> a(Q);
    for(auto& u:a){int r,s;cin>>u.crop>>r>>s>>u.start;--u.crop;u.cell=r*W+s;}
    assert(gate_lns::exact_valid(R*W,T,c,g,a));
    auto z=planting_research::improve(R*W,T,c,g,a,gate_lns::Clock::time_point::max(),3,true,120);
    planting_research::report(z);cerr<<'\\n';
}
'''
else:
    s=s[:at]+header+'\n'+part+'\n'+s[at:]
    stop='    const auto stop=gate_lns::Clock::now()+std::chrono::milliseconds(A23_TOTAL);'
    assert s.count(stop)==1
    s=s.replace(stop,'''    const auto hard=gate_lns::Clock::now()+std::chrono::milliseconds(A23_TOTAL);
    const auto stop=hard-std::chrono::milliseconds(RESEARCH_REVERSE_RESERVE);''')
    out='    std::cerr<<"area="<<diag.raw<<\'\\n\';'
    assert s.count(out)==1
    s=s.replace(out,'''    const auto secondary=planting_research::improve(root,t,crops,adj,result,
        hard-std::chrono::milliseconds(6),RESEARCH_REVERSE_MODE,false);
    planting_research::report(secondary);
    diag.raw+=secondary.gain;
'''+out)
a.out.write_text(x+s)
