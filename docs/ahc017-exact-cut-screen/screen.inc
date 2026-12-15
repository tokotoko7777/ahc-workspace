#ifndef AHC017_SCREEN
#define AHC017_SCREEN 2
#endif
#ifndef AHC017_FIXED_PROPOSALS
#define AHC017_FIXED_PROPOSALS 0
#endif
#ifndef AHC017_MARGIN_LIMIT
#define AHC017_MARGIN_LIMIT 3
#endif
#ifndef AHC017_VERIFY_PRUNE
#define AHC017_VERIFY_PRUNE 0
#endif
#ifndef AHC017_PRIORITY_MIX
#define AHC017_PRIORITY_MIX 0
#endif
#ifndef AHC017_TOTAL_MS
#define AHC017_TOTAL_MS 3700
#endif
namespace cut_screen17 {
struct Profile{
    int early=0,exact_prefix=0,effective=0,bound_parts=0,hits=0,misses=0,bridge=0;
    int verified=0,plain_parts=0,used_shortcut=0,complete=0;
    I64 gain=0,build_ns=0,bound_ns=0,cheap_ns=0,refit_ns=0;
};
struct Hist{
    static constexpr int BINS=96;
    static constexpr int SHIFT=15;
    unsigned short suffix[BINS]{};
    void build(const Tree& t,int n){
        std::fill_n(suffix,BINS,0);
        for(int i=0;i<n;++i)++suffix[std::min(BINS-1,t.dist[i]>>SHIFT)];
        for(int i=BINS-1;i>0;--i)suffix[i-1]+=suffix[i];
    }
    int maybe_improved(int far,int b)const{
        // Any improved target has 2*d[target] > 2*d[far]-b by triangle inequality.
        const int bin=std::max(0,far-(b>>1))>>SHIFT;
        return suffix[std::min(BINS-1,bin)];
    }
};
struct Term {
    I64 lower=0;
    int root=-1,priority=0,bonus=0;
    I64 add_bound=0;
    bool exact_zero=false;
};
struct Screen {
    const Graph& g;
    const int n;
    const Sites& sources;
    const std::vector<int>& x;
    std::vector<int> generation,code,margin;
    std::vector<Hist> hist;
    Profile& log;
    static constexpr int NO_OTHER=2*INF_D;
    explicit Screen(const Graph& g,const Sites& s,const std::vector<int>& x,Profile& out):
      g(g),n(s.count),sources(s),x(x),generation(g.d,1),log(out){
      if(AHC017_SCREEN>=2){
        code.assign(std::size_t(g.d)*n*g.n,0);
        margin.resize(code.size());
      }
      if(AHC017_SCREEN==3)hist.resize(g.d*n);
    }
    static Term cheap(const Graph& g,const Tree& t,int open,int close,int weight,const Hist* h){
        Term o;
        if(close>=0){
            const auto a=g.e[close];
            if(t.parent[a.a]==close)o.root=a.a;
            else if(t.parent[a.b]==close)o.root=a.b;
        }
        int b=0;I64 upper=0;
        if(open>=0){
            const auto a=g.e[open];
            const int du=t.dist[a.a],dv=t.dist[a.b];
            b=std::max(0,std::abs(du-dv)-a.w);
            if(b)upper=I64(b)*(h?h->maybe_improved(std::max(du,dv),b):g.n);
        }
        o.bonus=b;
        o.add_bound=upper;
        o.lower=-I64(weight)*upper;
        o.exact_zero=(o.root<0&&!b);
        if(o.root>=0)o.priority=weight*(t.tout[o.root]-t.tin[o.root]);
        return o;
    }
    int get(int d,int source,int root,int close,const Tree& t){
        const int idx=(d*n+source)*g.n+root;
        if(code[idx]==generation[d]){++log.hits;return margin[idx];}
        ++log.misses;
        const int lo=t.tin[root],hi=t.tout[root];
        int m=NO_OTHER;
        for(int i=lo;i<hi&&m;++i){
            const int v=t.order[i],dv=t.dist[v];
            for(int j=g.off[v];j<g.off[v+1];++j){
                const auto a=g.adj[j];
                const int z=t.tin[a.to];
                if(a.id==close||x[a.id]==d||(z>=lo&&z<hi))continue;
                const int r=t.dist[a.to]+a.w-dv;
                assert(r>=0);
                m=std::min(m,r);
            }
        }
        code[idx]=generation[d];margin[idx]=m;
        return m;
    }
    int ingress(const Tree& t,int root,int open)const{
        if(open<0)return NO_OTHER;
        const auto a=g.e[open];
        const int lo=t.tin[root],hi=t.tout[root],u=t.tin[a.a],v=t.tin[a.b];
        const bool au=lo<=u&&u<hi,av=lo<=v&&v<hi;
        if(au==av)return NO_OTHER;
        return au?t.dist[a.b]+a.w-t.dist[a.a]:t.dist[a.a]+a.w-t.dist[a.b];
    }
    // Conditional on a connected final graph, this is a lower bound for
    // the sum over *all* vertices, not just the old child component.
    static I64 refine(const Term& before,int m,int ingress,int sub,int count,int weight) {
        const I64 b=before.bonus;
        const I64 cut=std::min<I64>(I64(m)-b,ingress);
        const I64 full=std::max(I64(-count)*b+sub*(cut+b),
                               -I64(before.add_bound)+sub*std::max<I64>(0,cut));
        return I64(weight)*full;
    }
    void reset(int d){
        // Even an unchanged source tree can have a new non-tree boundary edge.
        ++generation[d];
    }
    void build(int d,int i,const Tree& t){if(AHC017_SCREEN==3)hist[d*n+i].build(t,g.n);}
    const Hist* get_hist(int d,int i)const{return AHC017_SCREEN==3?&hist[d*n+i]:nullptr;}
};
static std::vector<int> search(Roads& r,const Graph& g,const Sites& sites,const std::vector<int>& start,
    TP stop,SearchStats& stats,sparse17::Profile& price,Profile& count) {
    std::vector<int> x=start,best=start;
    std::vector<int> load(r.d);for(int v:x)++load[v];
    bundle17::Bucket index(r.d,x);
    const int n=sites.count;
    std::vector<Tree> cache(r.d*n);
    std::vector<::Patch> dense(2*n);
    Distances sys(g,x);
#ifdef AHC017_BOUND_PROFILE
    auto building=SearchClock::now();
#endif
    Screen screening(g,sites,x,count);
    for(int d=0;d<r.d;++d)for(int i=0;i<n;++i){
        if(SearchClock::now()>=stop||!sys.initialize(cache[d*n+i],sites.source[i],d))return start;
        stats.sampled_before+=I64(sites.weight[i])*cache[d*n+i].sum;
        screening.build(d,i,cache[d*n+i]);
    }
#ifdef AHC017_BOUND_PROFILE
    count.build_ns=std::chrono::duration_cast<std::chrono::nanoseconds>(SearchClock::now()-building).count();
#endif
    sparse17::Price guide{r,g,sites,cache,x,load,index,n};
    I64 cost=stats.sampled_before;
    SearchRng rng{0x7889eb8f20d16ec3ULL},selection{0x98006a7afc19bb21ULL};
    auto begin=SearchClock::now();
    auto objective=[&](int dates[2],int openings[2],int closings[2],I64 delta_lower,
                       Term term[40],bool enable,I64& delta,const Proposal& p,bool& stopped) {
        apply_move(x,p);
        delta=0;bool ok=true;
        for(int j=0;j<2*n;++j){
            const int i=j>>1,s=j&1;
            const auto& t=cache[dates[s]*n+i];auto& q=dense[j];
            if(enable&&term[j].exact_zero){
                q.changed=false;q.connected=true;q.sum=t.sum;
                ++stats.update.calls;++stats.update.skips;++count.used_shortcut;
            }else sparse17::ledger(sys,t,dates[s],openings[s],closings[s],q,stats.update);
            ++count.plain_parts;
            if(!q.connected){ok=false;break;}
            const I64 patch=I64(sites.weight[i])*(q.sum-t.sum);
            delta+=patch;
            if(enable){
                assert(patch>=term[j].lower);
                delta_lower+=patch-term[j].lower;
                if(delta_lower>0&&j+1<2*n){stopped=true;break;}
            }
        }
        return ok;
    };
    for(;AHC017_FIXED_PROPOSALS?stats.proposals<AHC017_FIXED_PROPOSALS:SearchClock::now()<stop;){
        const bool guided=AHC017_GUIDE&&selection.next()%100<AHC017_GUIDE;
        int span=5;
        if(AHC017_PRIORITY_MIX){
            // This is a separate search treatment. Baseline and exact-work
            // kernel benchmarks leave the candidate sequence unchanged.
            const unsigned u=selection.next()%11;
            span=u<3?3:u<8?5:9;
        }
        const Proposal p=guided?guide.propose_by_price(selection,span):propose(x,load,r,rng);
        ++stats.proposals;
        if(p.da==p.db)continue;
        ++stats.checked;price.guided+=guided;
        int dates[2]{p.da,p.db},opens[2]{p.a,p.swap?p.b:-1},closes[2]{p.swap?p.b:-1,p.a};
        Term term[40]{};
        I64 lower=0;
        bool bridge_abort=false;
        if(AHC017_SCREEN){
#ifdef AHC017_BOUND_PROFILE
            auto t0=SearchClock::now();
#endif
            for(int j=0;j<2*n;++j){
                const int i=j>>1,k=j&1;
                const auto& t=cache[dates[k]*n+i];
                term[j]=Screen::cheap(g,t,opens[k],closes[k],sites.weight[i],screening.get_hist(dates[k],i));
                lower+=term[j].lower;
            }
#ifdef AHC017_BOUND_PROFILE
            count.cheap_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(SearchClock::now()-t0).count();
            auto t1=SearchClock::now();
#endif
            if(AHC017_SCREEN>=2){
                for(int watch=0;watch<AHC017_MARGIN_LIMIT&&lower<=0;++watch){
                    int best=-1,priority=0;
                    for(int j=0;j<2*n;++j)if(term[j].priority>priority){
                        priority=term[j].priority;best=j;
                    }
                    if(best<0)break;
                    auto& u=term[best];
                    const int i=best>>1,k=best&1,root=u.root,d=dates[k];
                    const auto& t=cache[d*n+i];
                    const int m=screening.get(d,i,root,closes[k],t);
                    const int h=screening.ingress(t,root,opens[k]);
                    ++count.bound_parts;
                    if(m==Screen::NO_OTHER&&h==Screen::NO_OTHER){bridge_abort=true;++count.bridge;break;}
                    const I64 refined=Screen::refine(u,m,h,t.tout[root]-t.tin[root],g.n,sites.weight[i]);
                    assert(refined>=u.lower);
                    lower+=refined-u.lower;u.lower=refined;u.priority=0;
                }
            }
#ifdef AHC017_BOUND_PROFILE
            count.bound_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(SearchClock::now()-t1).count();
#endif
        }
        if(bridge_abort||lower>0){
            ++count.early;
            if(AHC017_VERIFY_PRUNE){
                I64 actual=0;bool impossible=false;bool ok=objective(dates,opens,closes,0,term,false,actual,p,impossible);
                assert(!ok||(!bridge_abort&&actual>=lower&&actual>0));
                undo_move(x,p);++count.verified;
            }
            continue;
        }
        I64 delta=0;bool stopped=false;
        const bool ok=objective(dates,opens,closes,lower,term,AHC017_SCREEN,delta,p,stopped);
        if(stopped){
            ++count.exact_prefix;
            undo_move(x,p);
            if(AHC017_VERIFY_PRUNE){
                I64 actual=0;bool impossible=false;bool ok2=objective(dates,opens,closes,0,term,false,actual,p,impossible);
                assert(!ok2||actual>0);
                undo_move(x,p);++count.verified;
            }
            continue;
        }
        ++count.complete;
        if(!ok||delta>0||(delta==0&&(rng.next()&3)!=0)){
            if(!ok)++stats.bad;
            undo_move(x,p);continue;
        }
        change_load(load,p);++stats.accepted;cost+=delta;price.delta_guided+=guided?-delta:0;
        bundle17::Set edits;edits.add(p.a,p.da,p.db);
        if(p.swap)edits.add(p.b,p.db,p.da);
        index.move(edits);
#ifdef AHC017_BOUND_PROFILE
        auto rr=SearchClock::now();
#endif
        screening.reset(p.da);screening.reset(p.db);
        for(int j=0;j<2*n;++j){
            int i=j>>1,s=j&1;
            auto& t=cache[dates[s]*n+i];
            sys.commit(t,dense[j]);
            if(dense[j].changed)screening.build(dates[s],i,t);
        }
#ifdef AHC017_BOUND_PROFILE
        count.refit_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(SearchClock::now()-rr).count();
#endif
        if(delta<0)best=x;
    }
    stats.sampled_after=cost;
    return best;
}
}
