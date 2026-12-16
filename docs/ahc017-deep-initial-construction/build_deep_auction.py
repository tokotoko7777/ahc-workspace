#!/usr/bin/env python3
"""Expose identical masked-capacity allocation separately for Hall-failure testing."""
from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'engine-deep-warm.cpp').read_text()
anchor='std::vector<int> build(const Roads& r,const Graph& g,const Sites& roots,TP until){'
a=s.index('    std::vector<int> options(r.m);',s.index(anchor))
b=s.index('    I64 score=0;\n    for(int i=0;i<r.m;++i){',a)
piece=s[a:b]
decl='''std::vector<int> allocate(int m,int days,int capacity,const std::vector<I64>& cost,TP until) {
    constexpr I64 bad=I64(1ll)<<59;
    assert(days>0&&days<=32&&capacity>0&&cost.size()==std::size_t(m*days));
    std::vector<int> labels(m,-1),order(m);
'''
body=piece.replace('r.m','m').replace('r.d','days').replace('r.k','capacity')
body+='    return labels;\n}\n'
s=s[:a]+'''    labels=allocate(r.m,r.d,r.k,cost,until);
    if(labels.empty())return {};
'''+s[b:]
x=s.index(anchor)
s=s[:x]+decl+body+s[x:]
(p/'engine-deep-auction.cpp').write_text(s)
