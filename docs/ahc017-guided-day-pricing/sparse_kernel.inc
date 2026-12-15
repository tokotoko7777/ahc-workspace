#ifndef AHC017_SPARSE
#define AHC017_SPARSE 1
#endif
#ifndef AHC017_LANDMARKS
#define AHC017_LANDMARKS 12
#endif
#ifndef AHC017_MEDOID
#define AHC017_MEDOID 0
#endif
#ifndef AHC017_GATE
#define AHC017_GATE 0
#endif
#ifndef AHC017_GUIDE
#define AHC017_GUIDE 0
#endif
namespace sparse17 {
struct Patch {
    int stamp[MAXV]{},value[MAXV]{},edge[MAXV]{},changed_ids[MAXV]{};
    int epoch=0,count=0;
    const Tree* base=nullptr;
    I64 sum=0;
    bool active=false,ok=true;
    void begin(const Tree& t) {
        assert(epoch!=std::numeric_limits<int>::max());
        ++epoch;count=0;base=&t;sum=t.sum;active=true;ok=true;
    }
    int get(int u)const{return stamp[u]==epoch?value[u]:base->dist[u];}
    int parent(int u)const{return stamp[u]==epoch?edge[u]:base->parent[u];}
    void put(int u,int d,int e){
        if(stamp[u]!=epoch){stamp[u]=epoch;changed_ids[count++]=u;}
        value[u]=d;edge[u]=e;
    }
    void finish(){
        for(int j=0;j<count;++j){int u=changed_ids[j];sum+=I64(value[u])-base->dist[u];ok&=value[u]<INF_D;}
    }
};
static void run_patch(Distances& work,const Tree& t,int day,int open,int close,Patch& p,UpdateStats& stats) {
    ++stats.calls;p.active=false;p.ok=true;p.sum=t.sum;p.count=0;
    const auto& g=work.g;
    int badroot=-1;
    if(close>=0){
        const auto a=g.e[close];
        if(t.parent[a.a]==close)badroot=a.a;
        else if(t.parent[a.b]==close)badroot=a.b;
    }
    if(badroot<0&&(open<0||std::abs(t.dist[g.e[open].a]-t.dist[g.e[open].b])<=g.e[open].w)){
        ++stats.skips;
        return;
    }
    p.begin(t);
    auto& heap=work.heap;heap.reset();
    if(badroot<0)++stats.add_only;
    else {
        ++stats.subtrees;
        const int lo=t.tin[badroot],hi=t.tout[badroot];
        stats.invalid+=hi-lo;
        for(int j=lo;j<hi;++j){const int v=t.order[j];p.put(v,INF_D,-1);}
        for(int j=lo;j<hi;++j){
            const int v=t.order[j];int d=INF_D,id=-1;
            for(int e=g.off[v];e<g.off[v+1];++e){
                auto a=g.adj[e];
                const int parent=t.tin[a.to];
                if(work.days[a.id]!=day&&(parent<lo||parent>=hi)&&t.dist[a.to]+a.w<d){
                    d=t.dist[a.to]+a.w;id=a.id;
                }
            }
            if(id>=0){p.put(v,d,id);heap.put({d,v});}
        }
    }
    if(open>=0){
        const auto a=g.e[open];const int da=p.get(a.a),db=p.get(a.b);
        if(da+a.w<db){p.put(a.b,da+a.w,open);heap.put({da+a.w,a.b});}
        else if(db+a.w<da){p.put(a.a,db+a.w,open);heap.put({db+a.w,a.a});}
    }
    while(heap.size){
        const auto [d,u]=heap.get();
        if(p.get(u)!=d)continue;
        ++stats.pops;
        for(int i=g.off[u];i<g.off[u+1];++i){
            const auto a=g.adj[i];
            if(work.days[a.id]!=day&&d+a.w<p.get(a.to)){
                p.put(a.to,d+a.w,a.id);heap.put({d+a.w,a.to});
            }
        }
    }
    p.finish();stats.unreachable+=!p.ok;
}
static void accept(Tree& t,const Patch& p,const Graph& g){
    if(!p.active)return;
    assert(p.ok&&p.base==&t);
    bool changed=false;
    for(int j=0;j<p.count;++j){
        const int v=p.changed_ids[j];t.dist[v]=p.value[v];
        changed|=t.parent[v]!=p.edge[v];
        t.parent[v]=p.edge[v];
    }
    t.sum=p.sum;
    if(changed)t.tour(g);
}
Sites balanced(const std::vector<std::pair<int,int>>& xy) {
    // Farthest coordinates initialize clusters; representative vertices then
    // move into the dense part of each region instead of staying on its border.
    const int n=xy.size(),lim=AHC017_LANDMARKS;
    Sites out;
    int nearest[MAXV],d[MAXV];std::fill_n(d,n,INF_D);
    auto sq=[](int x){return x*x;};
    int s=0;
    for(int i=0;i<n;++i)if(sq(xy[i].first-500)+sq(xy[i].second-500)<sq(xy[s].first-500)+sq(xy[s].second-500))s=i;
    for(int k=0;k<lim;++k){
        out.add(s);
        for(int i=0;i<n;++i){
            const int value=sq(xy[i].first-xy[s].first)+sq(xy[i].second-xy[s].second);
            if(value<d[i]){d[i]=value;nearest[i]=k;}
        }
        int next=-1;
        for(int i=0;i<n;++i)if(!out.taken[i]&&(next<0||d[i]>d[next]))next=i;
        s=next;
    }
    auto assign=[&]{
        std::fill_n(d,n,INF_D);
        std::fill_n(out.weight,out.count,0);
        for(int j=0;j<out.count;++j){
            const auto [xs,ys]=xy[out.source[j]];
            for(int i=0;i<n;++i){
                int q=sq(xy[i].first-xs)+sq(xy[i].second-ys);
                if(q<d[i]){d[i]=q;nearest[i]=j;}
            }
        }
        for(int i=0;i<n;++i)++out.weight[nearest[i]];
    };
    if(AHC017_MEDOID)for(int iter=0;iter<4;++iter) {
        assign();
        I64 x[20]{},y[20]{},best[20]{};
        for(int j=0;j<lim;++j)best[j]=std::numeric_limits<I64>::max();
        for(int i=0;i<n;++i){const int j=nearest[i];x[j]+=xy[i].first;y[j]+=xy[i].second;}
        for(int j=0;j<lim;++j)out.taken[out.source[j]]=false;
        for(int i=0;i<n;++i){
            const int j=nearest[i];const I64 dx=I64(xy[i].first)*out.weight[j]-x[j],dy=I64(xy[i].second)*out.weight[j]-y[j];
            const I64 v=dx*dx+dy*dy;
            if(v<best[j]){out.source[j]=i;best[j]=v;}
        }
        for(int j=0;j<lim;++j)out.taken[out.source[j]]=true;
    }
    assign();return out;
}
struct Profile {int guided=0,gate=0;I64 delta_guided=0;};
struct Price {
    const Roads& r;
    const Graph& g;
    const Sites& sites;
    const std::vector<Tree>& cache;
    const std::vector<int>& x;
    const std::vector<int>& load;
    const bundle17::Bucket& index;
    int n;
    I64 open_gain(int d,int e)const{
        const auto a=g.e[e];I64 sum=0;
        for(int i=0;i<n;++i){
            const auto& t=cache[d*n+i];
            int u=a.a,v=a.b;
            if(t.dist[u]>t.dist[v])std::swap(u,v);
            const int delta=t.dist[v]-t.dist[u]-a.w;
            if(delta>0)sum+=I64(delta)*(t.tout[v]-t.tin[v])*sites.weight[i];
        }
        return sum;
    }
    I64 close_risk(int d,int e)const{
        const auto a=g.e[e];I64 sum=0;
        for(int i=0;i<n;++i){
            const auto& t=cache[d*n+i];
            int v=t.parent[a.a]==e?a.a:t.parent[a.b]==e?a.b:-1;
            if(v>=0)sum+=I64(t.tout[v]-t.tin[v])*sites.weight[i];
        }
        return sum;
    }
    Proposal propose_by_price(SearchRng& rng,int rate)const{
        int a=0;I64 best=-1;
        // Directed to multi-vertex real distance increases, not estimated raw geometry.
        for(int i=0;i<rate;++i){
            int e=rng.next()%r.m;
            const I64 gain=open_gain(x[e],e);
            if(gain>best){best=gain;a=e;}
        }
        const int da=x[a];
        int db=da;I64 risk=std::numeric_limits<I64>::max();
        for(int i=0;i<rate;++i){
            int d=rng.next()%r.d;if(d==da)continue;
            const I64 estimate=close_risk(d,a);
            if(estimate<risk){risk=estimate;db=d;}
        }
        if(da==db)return {a,a,da,db,false};
        if(load[db]<r.k&&(rng.next()&3)!=0)return {a,a,da,db,false};
        int b=-1;I64 value=std::numeric_limits<I64>::min();
        for(int i=0;i<rate;++i){
            const int e=index.random(db,rng);if(e<0)continue;
            const I64 rank=open_gain(db,e)-10000*close_risk(da,e);
            if(rank>value){b=e;value=rank;}
        }
        if(b<0)return {a,a,da,da,false};
        return {a,b,da,db,true};
    }
};
static std::vector<int> search(Roads& r,const Graph& g,const Sites& sites,const std::vector<int>& start,
                           TP stop,SearchStats& stats,Profile& profile){
    std::vector<int> x=start,best=start;
    std::vector<int> load(r.d);for(int v:x)++load[v];
    bundle17::Bucket index(r.d,x);
    const int n=sites.count;
    std::vector<Tree> cache(r.d*n);
    std::vector<Patch> sparse(2*n);
    std::vector<::Patch> dense(2*n);
    Distances sys(g,x);
    for(int d=0;d<r.d;++d)for(int i=0;i<n;++i){
        if(SearchClock::now()>=stop||!sys.initialize(cache[d*n+i],sites.source[i],d))return start;
        stats.sampled_before+=I64(sites.weight[i])*cache[d*n+i].sum;
    }
    Price guide{r,g,sites,cache,x,load,index,n};
    I64 cost=stats.sampled_before;
    SearchRng rng{0x7889eb8f20d16ec3ULL},selection{0x98006a7afc19bb21ULL};
    std::vector<int> order(n);std::iota(order.begin(),order.end(),0);
    // For screening only, spread the first roots across the modes rather
    // than concentrating them on a favorable part of the graph.
    if(AHC017_GATE)std::stable_sort(order.begin(),order.end(),[&](int u,int v){return sites.weight[u]>sites.weight[v];});
    for(;SearchClock::now()<stop;){
        const bool guided=AHC017_GUIDE&&selection.next()%100<AHC017_GUIDE;
        const Proposal p=guided?guide.propose_by_price(selection,5):propose(x,load,r,rng);
        ++stats.proposals;
        if(p.da==p.db)continue;
        apply_move(x,p);++stats.checked;profile.guided+=guided;
        I64 delta=0;
        bool ok=true,pass=true;
        for(int j=0;j<n;++j){
            const int i=order[j];
            auto& a=cache[p.da*n+i];auto& b=cache[p.db*n+i];
            if(AHC017_SPARSE){
                auto& aa=sparse[2*i];auto& bb=sparse[2*i+1];
                run_patch(sys,a,p.da,p.a,p.swap?p.b:-1,aa,stats.update);
                if(!aa.ok){ok=false;break;}
                run_patch(sys,b,p.db,p.swap?p.b:-1,p.a,bb,stats.update);
                if(!bb.ok){ok=false;break;}
                delta+=I64(sites.weight[i])*(aa.sum+bb.sum-a.sum-b.sum);
            }else{
                auto& aa=dense[2*i];auto& bb=dense[2*i+1];
                sys.update(a,p.da,p.a,p.swap?p.b:-1,aa,stats.update);
                if(!aa.connected){ok=false;break;}
                sys.update(b,p.db,p.swap?p.b:-1,p.a,bb,stats.update);
                if(!bb.connected){ok=false;break;}
                delta+=I64(sites.weight[i])*(aa.sum+bb.sum-a.sum-b.sum);
            }
            if(AHC017_GATE&&j+1==n/2&&delta>I64(AHC017_GATE)*r.n){++profile.gate;pass=false;break;}
        }
        if(!ok||!pass||delta>0||(delta==0&&(rng.next()&3)!=0)){
            if(!ok)++stats.bad;undo_move(x,p);continue;
        }
        change_load(load,p);++stats.accepted;cost+=delta;profile.delta_guided+=guided?-delta:0;
        if(AHC017_GUIDE){
            bundle17::Set s;s.add(p.a,p.da,p.db);
            if(p.swap)s.add(p.b,p.db,p.da);
            index.move(s);
        }
        for(int i=0;i<n;++i){
            if(AHC017_SPARSE){
                accept(cache[p.da*n+i],sparse[2*i],g);accept(cache[p.db*n+i],sparse[2*i+1],g);
            }else{
                sys.commit(cache[p.da*n+i],dense[2*i]);sys.commit(cache[p.db*n+i],dense[2*i+1]);
            }
        }
        if(delta<0)best=x;
    }
    stats.sampled_after=cost;
    return best;
}
}
