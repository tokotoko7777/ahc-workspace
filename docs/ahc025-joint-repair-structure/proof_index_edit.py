def add(s,r):
    at=s.index('struct Book {')
    s=s[:at]+(r/'proof_index.inc').read_text()+'\n'+s[at:]
    x='    unordered_map<Edge,int,EdgeHash> exact;'
    assert s.count(x)==1
    s=s.replace(x,x+'''
    LowProofIndex proofIndex;
    void enableProofIndex(){
        proofIndex.init(exact.size());
        for(const auto& [k,v]:exact)proofIndex.mark(k,v);
    }''')
    x='        assert(it->second==(x<y?s:-s));'
    assert s.count(x)==1
    s=s.replace(x,x+'''
        if(added)proofIndex.mark(it->first,it->second);''')
    x='''        const auto it=exact.find(forward?Edge{x,y}:Edge{y,x});
        if(it!=exact.end()){++cacheHits;return forward?it->second:-it->second;}'''
    y='''        const Edge k=forward?Edge{x,y}:Edge{y,x};
        int sign=unknown;
        if(J25_PROOFINDEX==4&&proofIndex.active)sign=proofIndex.direct(k);
        else if(proofIndex.maybe(k,forward?nx:ny,forward?ny:nx)){
            const auto it=exact.find(k);
            if(it!=exact.end())sign=it->second;
        }
#if J25_PROOFINDEX_CHECK
        const auto z=exact.find(k);assert(sign==(z==exact.end()?unknown:z->second));
#endif
        if(sign!=unknown){++cacheHits;return forward?sign:-sign;}'''
    assert s.count(x)==1;s=s.replace(x,y)
    x='        book.rankDag=&graph->reach;'
    if s.count(x)==0:x='        book.bindRankDag(graph->reach,n);'
    assert s.count(x)==1;s=s.replace(x,x+'\n        book.enableProofIndex();')
    return s
