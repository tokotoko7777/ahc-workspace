// Insert in q16medium48 immediately after KD. The old bank is retained as a fixed oracle.
using Rank=std::uint32_t;
constexpr Rank RMAX=std::numeric_limits<Rank>::max();
constexpr int GRID_BITS=5, GRID_LEAVES=1<<(3*GRID_BITS), BLOCK_POINTS=32;
constexpr std::array<int,GRID_BITS+1> GOFF{0,1,9,73,585,4681};
constexpr int GNODES=GOFF.back()+GRID_LEAVES;
constexpr Rank pack_rank(const Recipe& r){
    Rank x=Rank(r.n)<<30;
    for(int i=0;i<2*r.n;++i)x|=Rank(r.term[i])<<(25-5*i);
    return x;
}
constexpr Recipe recover(P p,Rank rank){
    Recipe r;r.p=p;r.n=rank>>30;
    for(int i=0;i<2*r.n;++i)r.term[i]=(rank>>(25-5*i))&31;
    return r;
}
constexpr auto Morton5=[]{
    std::array<std::uint16_t,32> x{};
    for(int i=0;i<32;++i)for(int j=0;j<GRID_BITS;++j)x[i]|=((i>>j)&1)<<(3*j);
    return x;
}();
struct GridStats{
    U initialized=0,recipes=0,prefix=0,scatter=0,merges=0,tiles=0,tile_build_points=0;
    U occupied=0,max_leaf=0,box_tests=0,tree_visits=0,leaves=0,tiles_tested=0,tiles_pruned=0;
    U equal_prunes=0,point_offers=0,coincident=0;
};
struct GP{P p;Rank rank;};
struct GBox{P lo,hi;Rank low;};
struct GNode{GBox b;std::uint8_t children;};
struct GLeaf{int count,from,next,tile_start,tile_count;};
static_assert(sizeof(GP)==16&&GNODES==37449&&GRID_LEAVES==32768);
constexpr void gbox_add(GBox& b,P lo,P hi,Rank rank){
    if(b.low==RMAX){b={lo,hi,rank};return;}
    for(int j=0;j<3;++j){
        b.lo[j]=std::min(b.lo[j],lo[j]);b.hi[j]=std::max(b.hi[j],hi[j]);
    }
    b.low=std::min(b.low,rank);
}
struct CountedGrid{
    using Bound=std::pair<I,Rank>;
    struct Best{I error=INF;Rank rank=RMAX;P point{};Bound tuple()const{return {error,rank};}};
    const std::vector<P>& raw;
    Watch& watch;
    GridStats& s;
    std::unique_ptr<GP[]> points;
    std::unique_ptr<GNode[]> index;
    std::unique_ptr<GLeaf[]> leaf;
    std::vector<GBox> tiles;
    P base{},shift{};
    std::size_t mesh=0;

    // The common charge remains a logical watchdog tick, not a wall-time claim.
    // Each counted phase also has its own work counters.
    void step(const char* phase){
        if((++watch.charge&255)==0)watch.poll(phase);
    }
    int cell(const P& p)const{
        std::array<int,3> a{};
        for(int j=0;j<3;++j){
            const int d=p[j]-base[j];
            need(d>=0,"grid-axis");
            a[j]=d>>shift[j];
            need(a[j]<32,"grid-range");
        }
        return Morton5[a[0]]|(Morton5[a[1]]<<1)|(Morton5[a[2]]<<2);
    }
    GNode& at(int lev,int k){return index[GOFF[lev]+k];}
    const GNode& at(int lev,int k)const{return index[GOFF[lev]+k];}

    CountedGrid(const std::vector<P>& c,Watch& w,GridStats& stats):raw(c),watch(w),s(stats){
        watch.poll("deadline-grid-init");
        const int K=c.size();need(1<=K&&K<=20,"grid-K");
        mesh=q16medium48::points(K);
        P hi=c[0];base=c[0];
        for(const P& a:c)for(int j=0;j<3;++j){
            need(0<=a[j]&&a[j]<=100000,"grid-tube-range");
            base[j]=std::min(base[j],a[j]);hi[j]=std::max(hi[j],a[j]);
        }
        for(int j=0;j<3;++j){
            shift[j]=std::max(0,static_cast<int>(std::bit_width(unsigned((hi[j]-base[j])*Q)))-GRID_BITS);
            base[j]*=Q;
        }
        // Trivial arrays are deliberately uninitialized. Large zero-fill is not a single poll gap.
        index=std::make_unique_for_overwrite<GNode[]>(GNODES);
        leaf=std::make_unique_for_overwrite<GLeaf[]>(GRID_LEAVES);
        auto tmp=std::make_unique_for_overwrite<GP[]>(mesh);
        auto ids=std::make_unique_for_overwrite<std::uint16_t[]>(mesh);
        watch.poll("deadline-grid-init");
        for(int i=0;i<GNODES;++i){
            index[i].b.low=RMAX;index[i].children=0;++s.initialized;step("deadline-grid-init");
        }
        for(int i=0;i<GRID_LEAVES;++i){
            leaf[i]={0,0,0,0,0};++s.initialized;step("deadline-grid-init");
        }
        std::size_t n=0;
        auto add=[&](std::initializer_list<std::pair<int,int>> w0){
            const Recipe r=make_recipe(c,w0);
            const Rank key=pack_rank(r);const int q=cell(r.p);
            need(n<mesh,"grid-mesh-add");
            tmp[n]={r.p,key};ids[n++]=q;++leaf[q].count;
            gbox_add(at(GRID_BITS,q).b,r.p,r.p,key);
            ++s.recipes;step("deadline-grid-count");
        };
        for(int i=0;i<K;++i)add({{i,Q}});
        for(int i=0;i<K;++i)for(int j=i+1;j<K;++j)for(int a=1;a<Q;++a)
            add({{i,a},{j,Q-a}});
        for(int i=0;i<K;++i)for(int j=i+1;j<K;++j)for(int k=j+1;k<K;++k)
            for(int a=1;a+1<Q;++a)for(int b=1;a+b<Q;++b)
                add({{i,a},{j,b},{k,Q-a-b}});
        need(n==mesh,"grid-mesh");
        int start=0;
        for(int i=0;i<GRID_LEAVES;++i){
            auto& x=leaf[i];x.from=x.next=start;start+=x.count;
            s.occupied+=x.count>0;s.max_leaf=std::max(s.max_leaf,U(x.count));
            ++s.prefix;step("deadline-grid-prefix");
        }
        need(start==int(mesh),"grid-prefix");
        points=std::make_unique_for_overwrite<GP[]>(mesh);
        watch.poll("deadline-grid-scatter");
        for(std::size_t i=0;i<mesh;++i){
            auto& x=leaf[ids[i]];
            need(x.next<x.from+x.count,"grid-scatter-index");
            points[x.next++]=tmp[i];++s.scatter;step("deadline-grid-scatter");
        }
        tmp.reset();ids.reset();
        // Fixed small boxes inside a dense leaf; no sorting, resplitting, or approximate budget.
        tiles.reserve(mesh/16+1);
        for(int i=0;i<GRID_LEAVES;++i){
            step("deadline-grid-tile-build");
            auto& x=leaf[i];const auto& b=at(GRID_BITS,i).b;
            need(x.next==x.from+x.count,"grid-scatter-complete");
            if(x.count<=BLOCK_POINTS||b.lo==b.hi)continue;
            x.tile_start=tiles.size();
            const int end=x.from+x.count;
            for(int k=x.from;k<end;k+=BLOCK_POINTS){
                GBox z{{},{},RMAX};
                const int after=std::min(k+BLOCK_POINTS,end);
                for(int j=k;j<after;++j){
                    const auto& p=points[j];gbox_add(z,p.p,p.p,p.rank);
                    ++s.tile_build_points;step("deadline-grid-tile-build");
                }
                tiles.push_back(z);++x.tile_count;++s.tiles;
            }
        }
        for(int lev=GRID_BITS-1;lev>=0;--lev)
            for(int i=0,nchild=1<<(3*(lev+1));i<nchild;++i){
                step("deadline-grid-parent");
                const auto& c0=at(lev+1,i);
                if(c0.b.low==RMAX)continue;
                auto& p=at(lev,i>>3);p.children|=std::uint8_t(1U<<(i&7));
                gbox_add(p.b,c0.b.lo,c0.b.hi,c0.b.low);
                ++s.merges;
            }
        need(at(0,0).b.low!=RMAX,"grid-root");
        watch.poll("deadline-grid-after-build");
    }
    Bound bound(const GBox& b,const P& target){
        ++s.box_tests;step("deadline-grid-query");
        P p{};for(int j=0;j<3;++j)p[j]=std::clamp(target[j],b.lo[j],b.hi[j]);
        return {KD::dist(p,target),b.low};
    }
    bool prune(Bound v,const Best& b){
        if(v<b.tuple())return false;
        s.equal_prunes+=v.first==b.error;return true;
    }
    void offer(P p,Rank k,const P& q,Best& best){
        ++s.point_offers;step("deadline-grid-query");
        const I d=KD::dist(p,q);
        if(Bound{d,k}<best.tuple())best={d,k,p};
    }
    void iterate(int from,int end,const P& t,Best& a){
        for(int j=from;j<end;++j)offer(points[j].p,points[j].rank,t,a);
    }
    void visit(int lev,int i,Bound lo,const P& q,Best& b){
#ifdef AHC048_Q16_MORTON_QA
        if(watch.qa_phase==std::string_view("qa-grid-descend"))watch.poll("qa-grid-descend");
#endif
        ++s.tree_visits;step("deadline-grid-query");
        if(prune(lo,b))return;
        const auto& z=at(lev,i);
        if(z.b.lo==z.b.hi){
            ++s.coincident;offer(z.b.lo,z.b.low,q,b);return;
        }
        if(lev==GRID_BITS){
            ++s.leaves;
            const auto& x=leaf[i];const int end=x.from+x.count;
            if(x.tile_count==0){iterate(x.from,end,q,b);return;}
            for(int j=0;j<x.tile_count;++j){
                ++s.tiles_tested;
                const auto& y=tiles[x.tile_start+j];
                const auto z0=bound(y,q);
                if(prune(z0,b)){++s.tiles_pruned;continue;}
                if(y.lo==y.hi){++s.coincident;offer(y.lo,y.low,q,b);}
                else{
                    const int n=x.from+BLOCK_POINTS*j;
                    iterate(n,std::min(n+BLOCK_POINTS,end),q,b);
                }
            }
            return;
        }
        std::array<std::pair<Bound,int>,8> near{};
        int used=0;
        for(unsigned m=z.children;m;m&=m-1){
            const int j=(i<<3)|std::countr_zero(m);
            const auto v=bound(at(lev+1,j).b,q);
            if(prune(v,b))continue;
            int p=used++;
            while(p>0&&v<near[p-1].first){near[p]=near[p-1];--p;}
            near[p]={v,j};
        }
        for(int k=0;k<used;++k){
            // Remaining boxes are no better in the full lower-bound key order.
            if(prune(near[k].first,b))break;
            visit(lev+1,near[k].second,near[k].first,q,b);
        }
    }
    Recipe closest(P q){
        for(int& x:q)x*=Q;
        Best b;
        for(int c=0;c<int(raw.size());++c){
            P p=raw[c];for(int& x:p)x*=Q;
            const Rank k=(1U<<30)|(Rank(c)<<25)|(Rank(Q)<<20);
            offer(p,k,q,b);
        }
        visit(0,0,bound(at(0,0).b,q),q,b);
        need(b.rank!=RMAX,"grid-query-empty");
        return recover(b.point,b.rank);
    }
    Recipe scan(P q)const{
        for(int& x:q)x*=Q;
        Best b;
        for(std::size_t i=0;i<mesh;++i){
            const auto& p=points[i];const I d=KD::dist(p.p,q);
            if(Bound{d,p.rank}<b.tuple())b={d,p.rank,p.p};
        }
        need(b.rank!=RMAX,"grid-scan-empty");return recover(b.point,b.rank);
    }
};
