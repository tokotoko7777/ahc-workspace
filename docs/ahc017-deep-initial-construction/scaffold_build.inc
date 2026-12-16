#ifndef AHC017_WARM_SCAFFOLD
#define AHC017_WARM_SCAFFOLD 0
#endif
namespace scaffold17 {
struct Profile{int builds=0,feasible=0,edges=0,opts=0,empty=0,bids=0,fail=0,limit=0,max_use=0;
    I64 cost=0,ns=0,scaffold_sum=0;} st;
struct Dsu {
    std::array<int,MAXV> p{};
    explicit Dsu(int n){std::fill_n(p.begin(),n,-1);}
    int root(int a){while(p[a]>=0){if(p[p[a]]>=0)p[a]=p[p[a]];a=p[a];}return a;}
    bool join(int a,int b){
        a=root(a);b=root(b);if(a==b)return false;
        if(p[a]>p[b])std::swap(a,b);p[a]+=p[b];p[b]=a;return true;
    }
};
std::vector<int> build(const Roads& r,const Graph& g,const Sites& roots,TP until){
    ++st.builds;
    constexpr I64 bad=I64(1ll)<<59;
    constexpr int B=10;
    std::vector<int> labels(r.m,-1),use(r.m),order(r.m),picked;
    std::vector<I64> mass(r.m),rank(r.m),cost(r.m*r.d,bad);
    std::iota(order.begin(),order.end(),0);
    Distances sys(g,labels);Tree base;
    const auto begin=SearchClock::now();
    for(int i=0;i<roots.count;i+=2){
        if(SearchClock::now()>=until||!sys.initialize(base,roots.source[i],0))return {};
        for(int v=0;v<r.n;++v)if(base.parent[v]>=0)
            mass[base.parent[v]]+=I64(base.tout[v]-base.tin[v])*roots.weight[i];
    }
    I64 average=0;
    for(const auto& e:g.e)average+=e.w;
    average=std::max(I64(1),average/std::max(1,r.m));
    std::vector<std::vector<std::pair<int,int>>> tree(r.n);
    std::array<std::array<int,MAXV>,B> parent;
    int depth[MAXV],dist[MAXV],que[MAXV];
    SearchRng rng{0xe3b034850ab4c1e7ull};
    for(int d=0;d<r.d;++d){
        if(SearchClock::now()>=until){++st.limit;return {};}
        for(int e=0;e<r.m;++e){
            const I64 z=rng.next()%1'000'000;
            if(AHC017_WARM_SCAFFOLD==1)
                rank[e]=I64(g.e[e].w)*32+average*use[e]*8+(z*average/1'000'000);
            else if(AHC017_WARM_SCAFFOLD==2)
                rank[e]=I64(g.e[e].w)*32+average*use[e]*18+(z*average*4/1'000'000);
            else
                rank[e]=I64(g.e[e].w)*32+average*use[e]*5+(z*average*12/1'000'000);
        }
        std::sort(order.begin(),order.end(),[&](int a,int b){return std::pair(rank[a],a)<std::pair(rank[b],b);});
        for(auto& t:tree)t.clear();
        picked.clear();Dsu dsu(r.n);
        for(int e:order){
            const auto z=g.e[e];
            if(!dsu.join(z.a,z.b))continue;
            ++use[e];st.scaffold_sum+=z.w;st.max_use=std::max(st.max_use,use[e]);
            tree[z.a].emplace_back(z.b,z.w);tree[z.b].emplace_back(z.a,z.w);
            picked.push_back(e);if(int(picked.size())==r.n-1)break;
        }
        if(int(picked.size())!=r.n-1)return {};
        ++st.edges;
        const int root=roots.source[d%roots.count];parent[0][root]=root;depth[root]=dist[root]=0;
        que[0]=root;int tail=1;
        for(int j=0;j<tail;++j){
            const int v=que[j];
            for(auto [u,w]:tree[v])if(u!=parent[0][v]){
                parent[0][u]=v;depth[u]=depth[v]+1;dist[u]=dist[v]+w;que[tail++]=u;
            }
        }
        assert(tail==r.n);
        for(int i=1;i<B;++i)for(int v=0;v<r.n;++v)parent[i][v]=parent[i-1][parent[i-1][v]];
        auto length=[&](int a,int b){
            const int sum=dist[a]+dist[b];if(depth[a]<depth[b])std::swap(a,b);
            for(unsigned z=depth[a]-depth[b];z;z&=z-1)a=parent[__builtin_ctz(z)][a];
            if(a!=b){
                for(int i=B-1;i>=0;--i)if(parent[i][a]!=parent[i][b]){a=parent[i][a];b=parent[i][b];}
                a=parent[0][a];
            }
            return sum-2*dist[a];
        };
        // The final graph always contains this scaffold. Replacing all
        // closed arcs of any old shortest route therefore gives a walk,
        // independently of which other repairs are assigned to this day.
        for(int e=0;e<r.m;++e){
            const auto q=g.e[e];const int delta=std::max(0,length(q.a,q.b)-q.w);
            cost[e*r.d+d]=(mass[e]+1)*delta;
        }
        for(int e:picked)cost[e*r.d+d]=bad;
    }
    std::vector<int> options(r.m);
    I64 upper=0;int empties=0;
    for(int e=0;e<r.m;++e){
        for(int d=0;d<r.d;++d)if(cost[e*r.d+d]<bad){
            ++options[e];upper=std::max(upper,cost[e*r.d+d]);
        }
        empties+=options[e]==0;st.opts+=options[e];
    }
    if(empties){st.empty+=empties;return {};}
    std::iota(order.begin(),order.end(),0);
    std::sort(order.begin(),order.end(),[&](int x,int y){return std::pair(options[x],x)<std::pair(options[y],y);});
    using Bid=std::pair<I64,int>;
    std::vector<std::priority_queue<Bid,std::vector<Bid>,std::greater<Bid>>> heap(r.d);
    std::array<I64,32> price{};
    const I64 eps=std::max(I64(1),upper/std::max(1,2*r.m));
    for(int b=0;b<int(order.size());++b){
        if((b&63)==0&&SearchClock::now()>=until){++st.limit;return {};}
        if(b>=r.m*18){++st.fail;return {};}
        const int e=order[b];
        I64 m0=bad,m1=bad;int day=-1;
        for(int d=0;d<r.d;++d)if(cost[e*r.d+d]<bad){
            const I64 v=cost[e*r.d+d]+price[d];
            if(v<m0){m1=m0;m0=v;day=d;}
            else m1=std::min(m1,v);
        }
        if(day<0){++st.fail;return {};}
        I64 bid=price[day]+eps;
        if(m1<bad)bid+=m1-m0;
        else bid+=upper;
        ++st.bids;
        auto& q=heap[day];q.emplace(bid,e);labels[e]=day;
        if(int(q.size())>r.k){const auto [bump,evict]=q.top();q.pop();labels[evict]=-1;order.push_back(evict);}
        if(int(q.size())==r.k)price[day]=q.top().first;
    }
    I64 score=0;
    for(int i=0;i<r.m;++i){
        assert(labels[i]>=0);
        const auto c=cost[i*r.d+labels[i]];assert(c<bad);score+=c;
    }
    ++st.feasible;st.cost=score;st.ns=std::chrono::duration_cast<std::chrono::nanoseconds>(SearchClock::now()-begin).count();
    return labels;
}
}
