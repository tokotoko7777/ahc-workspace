#ifndef AHC017_USE_FLOOR
#define AHC017_USE_FLOOR 0
#endif
#ifndef AHC017_FLOOR_ORDER
#define AHC017_FLOOR_ORDER 1
#endif
namespace floor17 {
struct Floor {
    unsigned tag=0,improves=0;
    I64 term[20]{},sum=0;
};
static std::vector<int> search(Roads& r,const Graph& g,const Sites& sites,const std::vector<int>& start,
    TP stop,SearchStats& stats,sparse17::Profile& price,cut_screen17::Profile& proof,eligibility17::More& extra){
    std::vector<int> x=start,best=start;
    std::vector<int> load(r.d);for(int v:x)++load[v];
    bundle17::Bucket index(r.d,x);
    const int n=sites.count;
    const unsigned full=(1u<<n)-1;
    std::vector<Tree> cache(r.d*n);
    std::vector<::Patch> patch(2*n);
    std::vector<unsigned> timestamp(r.d,1);
    std::vector<Floor> aux(r.m);
    Floor none{};
    Distances sys(g,x);
    for(int d=0;d<r.d;++d)for(int i=0;i<n;++i){
        if(SearchClock::now()>=stop||!sys.initialize(cache[d*n+i],sites.source[i],d))return start;
        stats.sampled_before+=I64(sites.weight[i])*cache[d*n+i].sum;
    }
    auto open=[&](int day,int e)->const Floor&{
        if(e<0)return none;
        Floor& o=aux[e];
        const unsigned code=(timestamp[day]<<5)|unsigned(day);
        if(code==o.tag){++extra.hit;return o;}
        ++extra.miss;
        o.tag=code;o.sum=0;o.improves=0;
        const auto z=g.e[e];
        const Tree* tree=cache.data()+day*n;
        for(int i=0;i<n;++i){
            const int b=std::max(0,std::abs(tree[i].dist[z.a]-tree[i].dist[z.b])-z.w);
            o.term[i]=-I64(g.n)*sites.weight[i]*b;o.sum+=o.term[i];if(b>0)o.improves|=1u<<i;
        }
        return o;
    };
    sparse17::Price guide{r,g,sites,cache,x,load,index,n};
    SearchRng rng{0x7889eb8f20d16ec3ULL},selection{0x98006a7afc19bb21ULL};
    I64 cost=stats.sampled_before;
    for(;AHC017_FIXED_PROPOSALS?stats.proposals<AHC017_FIXED_PROPOSALS:SearchClock::now()<stop;){
        const bool guided=AHC017_GUIDE&&selection.next()%100<AHC017_GUIDE;
        const bool joint=guided&&AHC017_JOINT_PRICE&&selection.next()%100<AHC017_JOINT_PRICE;
        const Proposal p=joint?eligibility17::joint_proposal(guide,selection,5):
            guided?guide.propose_by_price(selection,5):propose(x,load,r,rng);
        extra.props+=joint;
        ++stats.proposals;
        if(p.da==p.db)continue;
        ++stats.checked;price.guided+=guided;
        int date[2]{p.da,p.db},opens[2]{p.a,p.swap?p.b:-1},closes[2]{p.swap?p.b:-1,p.a};
        const Floor* lower[2]{&open(date[0],opens[0]),&open(date[1],opens[1])};
        I64 current_lower=lower[0]->sum+lower[1]->sum, delta=0;
        bool ok=true,abort=false;
        auto term=[&](int i,int j){
            const auto& old=cache[date[j]*n+i];
            auto& z=patch[2*i+j];
            sparse17::ledger(sys,old,date[j],opens[j],closes[j],z,stats.update);
            ++proof.plain_parts;
            if(!z.connected){ok=false;return;}
            const I64 v=I64(sites.weight[i])*(z.sum-old.sum);
            assert(v>=lower[j]->term[i]);
            delta+=v;
            current_lower+=v-lower[j]->term[i];
            if(current_lower>0)abort=true;
        };
        apply_move(x,p);
        if(AHC017_FLOOR_ORDER){
            // Terms that cannot gain from the newly opened edge can raise the
            // lower bound before the more expensive improving components.
            for(int t=0;t<2&&ok&&!abort;++t){
                const unsigned a=t?lower[0]->improves:(full^lower[0]->improves);
                const unsigned b=t?lower[1]->improves:(full^lower[1]->improves);
                for(unsigned mask=a|b;mask&&ok&&!abort;mask&=mask-1){
                    const int i=__builtin_ctz(mask);const unsigned b0=1u<<i;
                    if(a&b0)term(i,0);
                    if((b&b0)&&ok&&!abort)term(i,1);
                }
            }
        }else{
            for(int j=0;j<2*n&&ok&&!abort;++j)term(j>>1,j&1);
        }
        if(abort)++proof.exact_prefix;
        else ++proof.complete;
        if(!ok||abort||delta>0||(delta==0&&(rng.next()&3)!=0)){
            if(!ok)++stats.bad;undo_move(x,p);continue;
        }
        change_load(load,p);++stats.accepted;cost+=delta;price.delta_guided+=guided?-delta:0;
        bundle17::Set edits;edits.add(p.a,p.da,p.db);
        if(p.swap)edits.add(p.b,p.db,p.da);
        index.move(edits);
        for(int j=0;j<2;++j){
            // Invalidate whenever labels may have changed. No parent masks.
            ++timestamp[date[j]];
            for(int i=0;i<n;++i)sys.commit(cache[date[j]*n+i],patch[2*i+j]);
        }
        if(delta<0)best=x;
    }
    stats.sampled_after=cost;
    return best;
}
}
