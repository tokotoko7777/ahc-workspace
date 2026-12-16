def add(s,r):
    x='#ifndef AHC025_CERT_TEST\nint main()'
    assert s.count(x)==1
    s=s.replace(x,(r/'difference.inc').read_text()+'\n'+x)
    x='    std::unique_ptr<forest025::RankGraph> graph;'
    y='''    int diffTail=0;
    const bool diffActive=J25_DIFF&&low&&d==2;
    std::unique_ptr<forest025::RankGraph> graph;'''
    assert s.count(x)==1;s=s.replace(x,y)
    x='        reserve+=(q-reserve-n+1)/2;'
    y='''        reserve+=(q-reserve-n+1)/2;
        if(diffActive){
            diffTail=std::min(q-(2*n-3),std::max(8,q/7));
            reserve=std::max(reserve,n-1+diffTail);
            reserve=std::min(reserve,q-(n-2));
        }'''
    assert s.count(x)==1;s=s.replace(x,y)
    x='''if constexpr(J25_START==7){
            forest025::posteriorStart(b,*calibrated,rng,stop,J25_START_ITERS);'''
    y='''if(diffActive&&J25_DIFF!=3){
            scale.model=calibrated.get();
            jdiff25::run(b,scale,book,*calibrated,diffTail,stop);
            scale.model=nullptr;
        }else if constexpr(J25_START==7){
            forest025::posteriorStart(b,*calibrated,rng,stop,J25_START_ITERS);'''
    assert s.count(x)==1;s=s.replace(x,y)
    x='    cert::stats.ranks=q-scale.queries;'
    y='''#if J25_TRACE
    if(diffActive){
        auto z=jdiff25::obs;
        std::cerr<<"J25DIFF "<<z.q<<' '<<z.choices<<' '<<z.merges<<' '<<z.exactReuse<<' '<<z.remaining<<' '<<z.estimate<<'\\n';
    }
#endif
'''+x
    assert s.count(x)==1;s=s.replace(x,y)
    return s
