from pathlib import Path
s=Path('sparse-risk.cpp').read_text()
hdr=Path('tree-portfolio.hpp').read_text().replace('#pragma once\n','',1)
def sub(a,b):
    global s
    assert s.count(a)==1,(a,s.count(a))
    s=s.replace(a,b)
a='#include <numeric>'
sub(a,a+'\n#include <queue>\n#include <functional>\n'+hdr)
a='    int choose(int turn,'
sub(a,Path('portfolio-plan.inc').read_text()+'    std::vector<std::pair<double,int>> probe_ranked;\n'+a)
a='        if(mode>0)return ledger(ranked,probs,turn,deadline);'
sub(a,'        if(mode==-9){probe_ranked=ranked;return ranked.front().second;}\n'+a)
Path('portfolio-solver.cpp').write_text(s)
