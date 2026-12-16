// Whole-day residual assignment. The sum of independently exact costs is
// a surrogate for simultaneous changes, not an exact whole-schedule score.
#ifndef AHC017_MATCH_NR
#define AHC017_MATCH_NR 4
#endif
#ifndef AHC017_MATCH_SIZE
#define AHC017_MATCH_SIZE 72
#endif
#ifndef AHC017_MATCH_RETRY
#define AHC017_MATCH_RETRY 3
#endif
namespace batch17 {
constexpr I64 forbid=(1LL<<54);
struct Profile{I64 build_us=0,price_us=0,solve_us=0,check_us=0,initial_us=0,rank_us=0;
    int solved=0,proposals=0,rejected=0,checked=0,cells=0,root_calls=0,skips=0,selected=0,
        tries=0,prices_zero=0,actual=0,changed=0,timeouts=0,certified=0;};
inline Profile stats;
struct Flow{
    struct Arc{int to,rev,cap;I64 cost;};
    std::vector<std::vector<Arc>> adj;
    explicit Flow(int n):adj(n){}
    void add(int a,int b,int cap,I64 cost){
        int ix=adj[a].size(),jx=adj[b].size();
        adj[a].push_back({b,jx,cap,cost});
        adj[b].push_back({a,ix,0,-cost});
    }
    int run(int from,int to,int count){
        const int n=adj.size();
        std::vector<I64> pot(n),dis(n);
        std::vector<int> px(n),pe(n);
        using Q=std::pair<I64,int>;
        std::vector<Q> buffer;buffer.reserve(1024);
        for(int step=0;step<count;++step){
            dis.assign(n,forbid);dis[from]=0;
            std::priority_queue<Q,std::vector<Q>,std::greater<Q>> pq(std::greater<Q>(),std::move(buffer));
            pq.push({0,from});
            while(!pq.empty()){
                auto [v,u]=pq.top();pq.pop();
                if(v!=dis[u])continue;
                for(int j=0;j<int(adj[u].size());++j){
                    const auto& a=adj[u][j];if(!a.cap)continue;
                    I64 nd=v+a.cost+pot[u]-pot[a.to];
                    assert(nd>=v);
                    if(nd<dis[a.to]){dis[a.to]=nd;px[a.to]=u;pe[a.to]=j;pq.push({nd,a.to});}
                }
            }
            if(dis[to]==forbid)return step;
            for(int u=0;u<n;++u)if(dis[u]!=forbid)pot[u]+=dis[u];
            for(int x=to;x!=from;x=px[x]){
                auto& a=adj[px[x]][pe[x]];--a.cap;++adj[a.to][a.rev].cap;
            }
        }
        return count;
    }
};
std::vector<int> assign(const std::vector<std::vector<I64>>& price,const std::vector<int>& load){
    const int n=price.size(),d=load.size(),s=n+d,t=s+1;
    Flow f(t+1);
    for(int j=0;j<d;++j)if(load[j])f.add(n+j,t,load[j],0);
    for(int i=0;i<n;++i){
        f.add(s,i,1,0);
        for(int j=0;j<d;++j)if(load[j]&&price[i][j]<forbid)f.add(i,n+j,1,price[i][j]);
    }
    if(f.run(s,t,n)!=n)return {};
    std::vector<int> dst(n,-1);
    for(int i=0;i<n;++i)for(const auto& a:f.adj[i])if(a.to>=n&&a.to<n+d&&!a.cap){dst[i]=a.to-n;break;}
    assert(std::none_of(dst.begin(),dst.end(),[](int x){return x<0;}));return dst;
}
long long micro(TP p){return std::chrono::duration_cast<std::chrono::microseconds>(SearchClock::now()-p).count();}
std::vector<int> rank_open(const Roads& r, const Graph& g,const Sites& sites,std::vector<int>& old,TP until,int rep){
    const int nr=AHC017_MATCH_NR;
    std::vector<Tree> tree(r.d*nr);
    Distances work(g,old);
    for(int d=0;d<r.d;++d)for(int k=0;k<nr;++k){
        if(SearchClock::now()>=until)return {};
        if(!work.initialize(tree[d*nr+k],sites.source[(k+2*rep)%sites.count],d))return {};
    }
    std::vector<std::pair<I64,int>> order;
    order.reserve(r.m);
    for(int e=0;e<r.m;++e){
        auto [a,b,w]=r.e[e];const int d=old[e];
        I64 rate=0;
        for(int k=0;k<nr;++k){
            auto& t=tree[d*nr+k];
            int u=a,v=b;if(t.dist[u]>t.dist[v])std::swap(u,v);
            int vdelta=t.dist[v]-t.dist[u]-w;
            if(vdelta>0)rate+=I64(vdelta)*(t.tout[v]-t.tin[v])*sites.weight[(k+2*rep)%sites.count];
        }
        order.emplace_back(rate,e);
    }
    // Retain roads whose reopening matters, but include reserve low-impact edges
    // in each participating day so that the assignment has feasible exchanges.
    std::sort(order.rbegin(),order.rend());
    std::vector<int> selected;std::vector<char> used(r.m);
    const int hi=std::min(r.m,AHC017_MATCH_SIZE)*3/4;
    std::vector<int> load(r.d);
    for(auto [p,e]:order)if(int(selected.size())<hi&&load[old[e]]<std::max(3,AHC017_MATCH_SIZE/r.d*2)){
        selected.push_back(e);used[e]=1;++load[old[e]];
    }
    const int size=std::min(r.m,AHC017_MATCH_SIZE);assert(size>=hi);
    for(auto it=order.rbegin();it!=order.rend()&&int(selected.size())<size;++it){
        auto [p,e]=*it; const int d=old[e];
        if(!used[e]&&load[d]<std::max(3,AHC017_MATCH_SIZE/r.d*2)){++load[d];selected.push_back(e);}
    }
    return selected;
}
std::vector<int> propose(Roads& r,const Graph& g,const Sites& sites,const std::vector<int>& original,
    const std::vector<int>& selected,TP until,int rep,int arm){
    if(selected.empty())return {};
    auto start=SearchClock::now();const int n=selected.size(),nr=AHC017_MATCH_NR;
    std::vector<int> day=original,space(r.d);
    for(int e:selected){++space[day[e]];day[e]=-1;}
    const auto residual=day;
    std::vector<Tree> tree(r.d*nr);
    Distances work(g,day);
    for(int d=0;d<r.d;++d)if(space[d])for(int k=0;k<nr;++k){
        if(SearchClock::now()>=until){++stats.timeouts;return {};}
        if(!work.initialize(tree[d*nr+k],sites.source[(k+2*rep)%sites.count],d))return {};
    }
    stats.build_us+=micro(start);start=SearchClock::now();
    std::vector<std::vector<I64>> fee(n,std::vector<I64>(r.d,forbid));
    Patch p;UpdateStats upd;
    bypass17::Objective byp(r.d,true);
    if(arm==8)for(int i=0;i<r.m;++i)if(day[i]>=0)byp.add(i,day[i]);
    std::vector<I64> raw(r.d);
    for(int j=0;j<n;++j){
        const int e=selected[j];
        if(arm==8)byp.prices(e,day,raw);
        for(int d=0;d<r.d;++d)if(space[d]){
            if(SearchClock::now()>=until){++stats.timeouts;return {};}
            day[e]=d;++stats.cells;
            I64 value=0;bool ok=true;
            for(int k=0;k<nr;++k){
                const auto& t=tree[d*nr+k];
                sparse17::ledger(work,t,d,-1,e,p,upd);
                if(!p.connected){ok=false;break;}
                value+=(p.sum-t.sum)*sites.weight[(k+2*rep)%sites.count];
            }
            if(ok){
                // Price old-day moves identically; fixed tie break retains original where possible.
                stats.prices_zero+=!value;
                fee[j][d]=(arm==8?raw[d]:value)*2+(d!=original[e]);
            }
            day[e]=-1;
        }
    }
    stats.price_us+=micro(start);stats.root_calls+=upd.calls;stats.skips+=upd.skips;
    for(int pass=0;pass<AHC017_MATCH_RETRY;++pass){
        if(SearchClock::now()>=until){++stats.timeouts;return {};}
        ++stats.tries;start=SearchClock::now();
        std::vector<int> dst;
        if(arm!=9)dst=assign(fee,space);
        else{
            // Same chosen roads and exact price cells; the restricted control
            // transports groups of 24 independently (same aggregate capacities).
            for(int l=0;l<n;l+=24){
                int h=std::min(n,l+24);std::vector<int> slots(r.d);
                for(int j=l;j<h;++j)++slots[original[selected[j]]];
                std::vector<std::vector<I64>> block(fee.begin()+l,fee.begin()+h);
                auto g=assign(block,slots);if(g.empty()){dst.clear();break;}
                dst.insert(dst.end(),g.begin(),g.end());
            }
        }
        stats.solve_us+=micro(start);
        if(dst.empty())return {};
        ++stats.solved;
        std::copy(residual.begin(),residual.end(),day.begin());
        int blocker=-1;start=SearchClock::now();
        for(int i=0;i<n;++i){
            const int e=selected[i];day[e]=dst[i];++stats.checked;
            if(!r.reaches(day,dst[i],e)){blocker=i;break;}
        }
        stats.check_us+=micro(start);
        if(blocker<0){
            ++stats.certified;
            for(int i=0;i<n;++i)stats.changed+=day[selected[i]]!=original[selected[i]];
            return day;
        }
        ++stats.rejected;
        if(dst[blocker]==original[selected[blocker]]){
            // Don't cut a cell used by the certified original schedule: at
            // least one nonoriginal closure caused the interaction.
            const int d=dst[blocker];
            for(int i=blocker-1;i>=0;--i)if(dst[i]==d&&dst[i]!=original[selected[i]]){
                blocker=i;break;
            }
        }
        if(dst[blocker]==original[selected[blocker]])return {};
        fee[blocker][dst[blocker]]=forbid;
    }
    return {};
}
std::vector<int> wrapper(Roads& r,const Graph& g,const Sites& sites,const std::vector<int>& old,TP until){
    const int arm=AHC017_BYPASS_ARM;
    static_assert(AHC017_MATCH_NR<=8);
    std::vector<int> base=old;
    bypass17::Objective obj(r.d,true);
    for(int rep=0;rep<AHC017_BYPASS_TRIES;++rep){
        if(SearchClock::now()+std::chrono::milliseconds(60)>=until)break;
        auto start=SearchClock::now();
        auto selected=rank_open(r,g,sites,base,until-std::chrono::milliseconds(40),rep);
        stats.rank_us+=micro(start);
        if(selected.empty())break;
        auto cand=propose(r,g,sites,base,selected,until-std::chrono::milliseconds(28),rep,arm);
        ++stats.proposals;
        if(cand.empty())continue;
        if(AHC017_BYPASS_INIT_ONLY)return cand;
        const auto before=bypass17::diag.selected;
        auto next=bypass17::choose(g,sites,base,cand,until);
        if(arm!=7)base=std::move(next);
        stats.selected+=bypass17::diag.selected-before;
    }
    return base;
}
void print(){
    const auto& s=stats;
    std::cerr<<" match_prop="<<s.proposals<<" match_tries="<<s.tries<<" match_solved="<<s.solved
        <<" match_reject="<<s.rejected<<" match_cert="<<s.certified<<" match_select="<<s.selected
        <<" match_change="<<s.changed<<" match_us_tree="<<s.build_us
        <<" match_us_cost="<<s.price_us<<" match_us_flow="<<s.solve_us
        <<" match_us_check="<<s.check_us<<" match_us_rank="<<s.rank_us
        <<" match_timeout="<<s.timeouts<<" match_lgl="<<s.checked
        <<" match_cells="<<s.cells<<" match_zero="<<s.prices_zero
        <<" match_roots="<<s.root_calls<<" match_rootzero="<<s.skips<<'\n';
}
}
