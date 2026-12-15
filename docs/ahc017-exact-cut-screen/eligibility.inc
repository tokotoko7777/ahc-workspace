#ifndef AHC017_ELIG_LAZY
#define AHC017_ELIG_LAZY 1
#endif
#ifndef AHC017_JOINT_PRICE
#define AHC017_JOINT_PRICE 0
#endif
#ifndef AHC017_ELIGIBILITY_PLAN
#define AHC017_ELIGIBILITY_PLAN 0
#endif
namespace eligibility17 {
struct More {std::uint64_t mask=0, credit=0;int hit=0,miss=0,props=0;};
struct OpenSet {
    unsigned tag=0,mask=0;
    I64 sum=0;
    I64 lower[20]{};
};
struct Eligibility {
    const Graph& g;
    const Sites& sources;
    const std::vector<Tree>& trees;
    const int n;
    std::vector<unsigned> users,epochs;
    std::vector<OpenSet> opening;
    More& stats;
    Eligibility(const Graph& g,const Sites& s,const std::vector<Tree>& cache,More& out)
        :g(g),sources(s),trees(cache),n(s.count),users(std::size_t(g.d)*g.m),epochs(g.d,1),opening(g.m),stats(out) {
        for(int d=0;d<g.d;++d)for(int i=0;i<n;++i){
            const auto& t=trees[d*n+i];
            auto* row=users.data()+d*g.m;
            const unsigned key=1u<<i;
            for(int v=0;v<g.n;++v)if(t.parent[v]>=0)row[t.parent[v]]|=key;
        }
    }
    const OpenSet& prepare(int d,int e) {
        static const OpenSet zero{};
        if(e<0)return zero;
        auto& item=opening[e];
        const unsigned tag=(epochs[d]<<5)|unsigned(d);
        if(item.tag==tag){++stats.hit;return item;}
        ++stats.miss;
        item.tag=tag;item.mask=0;item.sum=0;
        const auto a=g.e[e];
        for(int i=0;i<n;++i){
            auto& t=trees[d*n+i];
            const int b=std::max(0,std::abs(t.dist[a.a]-t.dist[a.b])-a.w);
            if(b>0)item.mask|=1u<<i;
            if(AHC017_ELIG_LAZY){
                item.lower[i]=-I64(sources.weight[i])*g.n*b;
                item.sum+=item.lower[i];
            }
        }
        return item;
    }
    unsigned closing(int day,int e)const{return e<0?0:users[day*g.m+e];}
    void patch(int d,int i,const Tree& old,const ::Patch& p){
        if(!p.changed)return;
        auto* row=users.data()+d*g.m;
        const unsigned bit=1u<<i;
        for(int v=0;v<g.n;++v){
            const int a=old.parent[v], b=p.parent[v];
            if(a==b)continue;
            if(a>=0)row[a]^=bit;
            if(b>=0)row[b]^=bit;
        }
    }
};
static Proposal joint_proposal(const sparse17::Price& base,SearchRng& rng,int span){
    const auto& r=base.r;
    int a=-1;
    I64 g=-1;
    for(int i=0;i<span;++i){
        int e=rng.next()%r.m;
        I64 q=base.open_gain(base.x[e],e);
        if(q>g){g=q;a=e;}
    }
    assert(a>=0);
    const int da=base.x[a];
    Proposal result{a,a,da,da,false};
    I64 best=std::numeric_limits<I64>::min();
    unsigned used=1u<<da;
    for(int j=0;j<3&&__builtin_popcount(used)<r.d;++j){
        int db=rng.next()%r.d;
        while((used>>db)&1)db=(db+1)%r.d;
        used|=1u<<db;
        const I64 closing=base.close_risk(db,a)*11000LL;
        auto advance=[&](int b,I64 val){
            if(val>best){best=val;result={a,b,da,db,a!=b};}
        };
        if(base.load[db]<r.k)advance(a,-closing);
        // Price closing both edges as well as opening them, so a day with
        // a bad single shift may still offer a good counterpart.
        for(int u=0;u<3;++u){
            int b=base.index.random(db,rng);
            if(b<0)continue;
            const I64 val=base.open_gain(db,b)-base.close_risk(da,b)*11000LL-closing;
            advance(b,val);
        }
    }
    return result;
}
static std::vector<int> search(Roads& r,const Graph& g,const Sites& sites,const std::vector<int>& start,
    TP stop,SearchStats& stats,sparse17::Profile& price,cut_screen17::Profile& pstats,More& extra){
    std::vector<int> x=start,best=start;
    std::vector<int> load(r.d);for(int v:x)++load[v];
    bundle17::Bucket index(r.d,x);
    const int n=sites.count;
    std::vector<Tree> cache(r.d*n);
    std::vector<::Patch> updates(2*n);
    Distances sys(g,x);
    for(int d=0;d<r.d;++d)for(int i=0;i<n;++i){
        if(SearchClock::now()>=stop||!sys.initialize(cache[d*n+i],sites.source[i],d))return start;
        stats.sampled_before+=I64(sites.weight[i])*cache[d*n+i].sum;
    }
    Eligibility m(g,sites,cache,extra);
    sparse17::Price guide{r,g,sites,cache,x,load,index,n};
    SearchRng rng{0x7889eb8f20d16ec3ULL},selection{0x98006a7afc19bb21ULL};
    I64 cost=stats.sampled_before;
    for(;AHC017_FIXED_PROPOSALS?stats.proposals<AHC017_FIXED_PROPOSALS:SearchClock::now()<stop;){
        const bool guided=AHC017_GUIDE&&selection.next()%100<AHC017_GUIDE;
        int span=5;
        if(AHC017_PRIORITY_MIX){
            unsigned k=selection.next()%11;
            span=k<3?3:k<8?5:9;
        }
        const bool joint=guided&&AHC017_JOINT_PRICE&&selection.next()%100<AHC017_JOINT_PRICE;
        const Proposal p=joint?joint_proposal(guide,selection,span):guided?guide.propose_by_price(selection,span):propose(x,load,r,rng);
        extra.props+=joint;
        ++stats.proposals;
        if(p.da==p.db)continue;
        ++stats.checked;price.guided+=guided;
        int date[2]{p.da,p.db},opens[2]{p.a,p.swap?p.b:-1},closes[2]{p.swap?p.b:-1,p.a};
        const OpenSet* opt[2]{&m.prepare(date[0],opens[0]),&m.prepare(date[1],opens[1])};
        const unsigned masks[2]{opt[0]->mask|m.closing(date[0],closes[0]),opt[1]->mask|m.closing(date[1],closes[1])};
        unsigned todo=masks[0]|masks[1];
        I64 delta=0,lower=AHC017_ELIG_LAZY?opt[0]->sum+opt[1]->sum:0;
        bool ok=true,abort=false;
        apply_move(x,p);
        while(todo&&ok&&!abort){
            const unsigned i=__builtin_ctz(todo),bit=1u<<i;
            todo&=todo-1;
            for(int j=0;j<2;++j)if(masks[j]&bit){
                auto& t=cache[date[j]*n+i];auto& next=updates[i*2+j];
                sparse17::ledger(sys,t,date[j],opens[j],closes[j],next,stats.update);
                ++pstats.plain_parts;
                assert(next.changed);
                if(!next.connected){ok=false;break;}
                const I64 d=I64(sites.weight[i])*(next.sum-t.sum);
                delta+=d;
                if(AHC017_ELIG_LAZY){
                    assert(d>=opt[j]->lower[i]);
                    lower+=d-opt[j]->lower[i];
                    if(lower>0){abort=true;break;}
                }
            }
        }
        if(abort)++pstats.exact_prefix;
        else ++pstats.complete;
        if(!ok||abort||delta>0||(delta==0&&(rng.next()&3)!=0)){
            if(!ok)++stats.bad;undo_move(x,p);continue;
        }
        change_load(load,p);++stats.accepted;cost+=delta;price.delta_guided+=guided?-delta:0;
        bundle17::Set edits;edits.add(p.a,p.da,p.db);
        if(p.swap)edits.add(p.b,p.db,p.da);
        index.move(edits);
        for(int j=0;j<2;++j){
            ++m.epochs[date[j]];
            for(unsigned bits=masks[j];bits;bits&=bits-1){
                const unsigned i=__builtin_ctz(bits);
                auto& t=cache[date[j]*n+i];auto& next=updates[i*2+j];
                m.patch(date[j],i,t,next);
                sys.commit(t,next);
            }
        }
        if(delta<0)best=x;
    }
    stats.sampled_after=cost;
    return best;
}
}
