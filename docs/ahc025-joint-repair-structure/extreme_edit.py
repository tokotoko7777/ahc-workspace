def add(s):
    x='template<bool SaveComparisons=false>\nvoid valueExchange('
    assert s.count(x)==1
    s=s.replace(x,'''struct ExtremeStat{int cases=0,rounds=0,offered=0,changed=0,known=0,pairAdded=0;};
inline ExtremeStat extremeStat;
static pair<unsigned,unsigned> activeExtreme(const GroupOrder& ord){
    unsigned lo=(1u<<ord.n)-1u,hi=lo;
    for(int i=0;i<ord.n;++i){
        if(ord.strict[i])lo&=~(1u<<i);
        hi&=~ord.strict[i];
        for(int j=0;j<i;++j)if(ord.infer(i,j)==0){
            lo&=~(1u<<i);hi&=~(1u<<i);break;
        }
    }
    assert(lo&&hi);
    return {lo,hi};
}
'''+x)
    x='''        add(rankg.front(),rankg.back());
        if(b.d>2){add(rankg[1],rankg.back());add(rankg.front(),rankg[b.d-2]);}'''
    y=x+'''
        if constexpr(J25_EXTREME>=2)if(3<=b.d&&b.d<=7){
            const auto [lo,hi]=activeExtreme(orient);
            if(popcount(lo)==1&&popcount(hi)==1){
                const auto n=pairs.size();add(countr_zero(lo),countr_zero(hi));extremeStat.pairAdded+=pairs.size()>n;
            }
        }'''
    assert s.count(x)==1;s=s.replace(x,y)
    x='''        if(orientation.a>=0&&pendingA<0&&best.cost>0){
            const int a=orientation.a,c=orientation.b;'''
    y='''        if(orientation.a>=0&&pendingA<0&&best.cost>0){
            if(3<=b.d&&b.d<=7){
                ++extremeStat.rounds;
                const int oldA=orientation.a,oldB=orientation.b;
                if constexpr(J25_EXTREME>=3)for(int i=0;i<b.d;++i)for(int j=i+1;j<b.d;++j){
                    if(orient.infer(i,j)!=cert::unknown)continue;
                    const int known=book.infer(group[i],group[j]);
                    if(known!=cert::unknown)orient.learn(i,j,known);
                }
                // Only actual facts are carried between rounds. Each hypothetical
                // edge is evaluated on a separate copy of the ordinal graph.
                const auto [lo,hi]=activeExtreme(orient);
                const int before=popcount(lo)+popcount(hi);
                double champion=0.;
                if(before==2)++extremeStat.known;
                if(before>2)for(int i=0;i<b.d;++i)for(int j=i+1;j<b.d;++j){
                    if(orient.infer(i,j)!=cert::unknown)continue;
                    double cov=0.;group[i].each([&](int k){cov+=adj[j][k];});
                    const double sd=sqrt(max(1.e-7,vv[i]+vv[j]-2*cov));
                    const double chance=JointGain::Phi((m[i]-m[j])/sd);
                    double info=0.;
                    for(int sign:{-1,1}){
                        if((sign>0?orient.known[j]>>i:orient.known[i]>>j)&1u)continue;
                        GroupOrder next=orient;next.learn(i,j,sign);
                        const auto [l,h]=activeExtreme(next);
                        const int count=popcount(l)+popcount(h);
                        assert(count<=before);
                        info+=(sign>0?chance:1.-chance)*(before-count);
                    }
                    if constexpr(J25_EXTREME>=2)info*=sd;
                    if(info>champion+1.e-12){champion=info;orientation.a=i;orientation.b=j;}
                }
                if(champion>0){
                    ++extremeStat.offered;
                    extremeStat.changed+=oldA!=orientation.a||oldB!=orientation.b;
                }
            }
            const int a=orientation.a,c=orientation.b;
            if constexpr(J25_EXTREME>=3){
                const int known=orient.infer(a,c);
                if(known!=cert::unknown){
                    if(known){pendingA=a;pendingB=c;}else pendingA=pendingB=-1;
                    continue;
                }
            }'''
    assert s.count(x)==1;s=s.replace(x,y)
    x='    cert::stats.used=cert::stats.remaining-scale.queries;'
    assert s.count(x)==1
    s=s.replace(x,'''#if J25_TRACE
    if(low) {
        auto z=forest025::extremeStat;
        std::cerr<<"J25EX "<<z.rounds<<' '<<z.offered<<' '<<z.changed<<' '<<z.known<<' '<<z.pairAdded<<'\\n';
    }
#endif
'''+x)
    return s
