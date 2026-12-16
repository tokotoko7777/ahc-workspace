from pathlib import Path
def add(s,r):
    h='\n'.join(z for z in (r/'library/two_rank_matching.hpp').read_text().splitlines() if not z.startswith('#pragma once'))
    x=s.index('namespace cert {')
    s=s[:x]+h+'\n'+s[x:]
    x='    const array<Set,100>* rankDag=nullptr;'
    assert s.count(x)==1;s=s.replace(x,x+'''
    ahc_two_rank::Index<Set,100> fastRank;
    void bindRankDag(const array<Set,100>& r,int n){rankDag=&r;fastRank.build(r,n);}''')
    p=s.index('        if(rankDag&&nx<=2&&ny<=2){')
    q=s.index('        const bool forward=x<y;',p)
    old=s[p:q]
    s=s[:p]+'''        if(rankDag&&nx<=2&&ny<=2){
            const int v=fastRank.infer(x,y,nx,ny);
#if J25_RANKFAST_CHECK
'''+old+'''#endif
            if(v!=unknown){++rankHits;return v;}
        }
'''+s[q:]
    # Debug arm compares against the preexisting exact implementation without
    # doubling counters or taking the old early return.
    i=s.index('#if J25_RANKFAST_CHECK')
    j=s.index('#endif',i)
    s=s[:i]+'''#if J25_RANKFAST_CHECK
            auto old=[&]()->int{
'''+old.replace('++rankHits;','')+'''                return unknown;
            };
            assert(v==old());
'''+s[j:]
    assert s.count('book.rankDag=&graph->reach;')==1
    s=s.replace('book.rankDag=&graph->reach;','book.bindRankDag(graph->reach,n);')
    return s
