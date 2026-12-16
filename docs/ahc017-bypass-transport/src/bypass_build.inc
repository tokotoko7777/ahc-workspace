namespace bypass17 {
Witness detour(const Roads& r,int own,int banned,std::vector<int>& dis,std::vector<int>& par){
    const auto [s,t,unused]=r.e[own];
    dis.assign(r.n,INF_D);par.assign(r.n,-1);
    using V=std::pair<int,int>;
    std::priority_queue<V,std::vector<V>,std::greater<V>> pq;
    pq.emplace(0,s);dis[s]=0;
    while(!pq.empty()){
        auto [d,u]=pq.top();pq.pop();
        if(d!=dis[u])continue;
        if(u==t){
            Witness w;w.len=d;
            for(int x=t;x!=s;x=r.other(x,par[x]))w.edges.push_back(par[x]);
            std::sort(w.edges.begin(),w.edges.end());
            return w;
        }
        for(auto [v,j]:r.adj[u])if(j!=own&&j!=banned){
            int nd=d+r.e[j].w;
            if(nd<dis[v]){dis[v]=nd;par[v]=j;pq.emplace(nd,v);}
        }
    }
    return {};
}
int weight(const Entry& e){return 8+std::min(512,e.traffic);}
using Rev=std::vector<std::vector<std::pair<int,int>>>;
void learn(const Roads& r,TP cutoff){
    auto start=SearchClock::now();
    std::vector<int> order(r.m),dis,par,pop(r.m);
    for(const auto& en:evidence)if(!en.route.empty())for(int id:en.route[0].edges)pop[id]+=weight(en);
    std::iota(order.begin(),order.end(),0);
    std::sort(order.begin(),order.end(),[&](int a,int b){
        auto rank=[&](int e)->I64{
            const auto& x=evidence[e];
            if(x.route.empty())return 0;
            return I64(weight(x))*(3800+std::min(16000,std::max(0,x.route[0].len-r.e[e].w)));
        };
        return std::pair(rank(a),a)>std::pair(rank(b),b);
    });
    // Breadth first across owners: don't give three witnesses to a handful of roots.
    for(int rep=1;rep<AHC017_BYPASS_POOL;++rep)for(int own:order){
        if(diag.distance_calls>=AHC017_BYPASS_CAP||SearchClock::now()>=cutoff)break;
        auto& en=evidence[own];if(en.route.empty()||int(en.route.size())!=rep)continue;
        const auto& first=en.route[0].edges;
        if(first.empty())continue;
        int pivot=-1,best=-1;
        for(int f:first){
            int shared=0;
            for(const auto& q:en.route)shared+=std::binary_search(q.edges.begin(),q.edges.end(),f);
            if(shared!=rep)continue;
            // High-use pivots have higher chance of conflicting with other closures.
            int uncertainty=std::binary_search(en.must.begin(),en.must.end(),f)?0:1;
            int rank=pop[f]+r.e[f].w/45 + 140*uncertainty;
            if(rank>best){best=rank;pivot=f;}
        }
        if(pivot<0)continue;
        ++diag.distance_calls;
        auto w=detour(r,own,pivot,dis,par);
        if(w.len&&w.len<=en.route[0].len+std::max(5000,en.route[0].len/3)){
            assert(w.len>=en.route[0].len);
            en.route.push_back(std::move(w));++diag.alt_count;
        }
    }
    diag.prepare_us+=std::chrono::duration_cast<std::chrono::microseconds>(SearchClock::now()-start).count();
}
struct Objective{
    int n,d,pool;
    // Each reverse list is grouped by owner (constructed in increasing order).
    Rev rev;
    std::vector<std::array<int,3>> fee;
    std::vector<int> miss,payWeight;
    std::vector<std::array<uint16_t,3>> hit;
    std::vector<int> val,temp;
    explicit Objective(int days,bool multi):n(evidence.size()),d(days),pool(multi?AHC017_BYPASS_POOL:1),
        rev(n),fee(n),miss(n),payWeight(n),hit(n*d),val(n),temp(d){
        for(int i=0;i<n;++i){
            const auto& x=evidence[i];payWeight[i]=weight(x);
            if(x.route.empty()){miss[i]=0;fee[i].fill(0);continue;}
            int base=x.route[0].len;
            miss[i]=std::min(20000,std::max(2600,base/2));
            fee[i].fill(miss[i]);
            for(int j=0;j<int(x.route.size())&&j<pool;++j){
                fee[i][j]=std::min(miss[i],x.route[j].len-base);
                for(int e:x.route[j].edges)rev[e].emplace_back(i,j);
            }
        }
    }
    int tariff(int a,int day,int newly=0)const{
        int lo=miss[a];const auto& h=hit[a*d+day];
        for(int j=0;j<pool;++j)if(!h[j]&&!(newly>>j&1))lo=std::min(lo,fee[a][j]);
        return lo;
    }
    void add(int e,int day){for(auto [a,j]:rev[e])++hit[a*d+day][j];}
    void remove(int e,int day){for(auto [a,j]:rev[e]){auto& x=hit[a*d+day][j];assert(x);--x;}}
    void prices(int e,const std::vector<int>& colors,std::vector<I64>& ret)const{
        assert(colors[e]<0);
        for(int day=0;day<d;++day)ret[day]=I64(payWeight[e])*tariff(e,day);
        for(size_t i=0;i<rev[e].size();){
            int a=rev[e][i].first,mask=0;
            do {mask|=1<<rev[e][i++].second;}while(i<rev[e].size()&&rev[e][i].first==a);
            int day=colors[a];if(day<0)continue;
            ret[day]+=I64(payWeight[a])*(tariff(a,day,mask)-tariff(a,day));
        }
    }
    I64 score(const std::vector<int>& labels)const{
        I64 sum=0;
        for(int i=0;i<n;++i)if(labels[i]>=0)sum+=I64(payWeight[i])*tariff(i,labels[i]);
        return sum;
    }
};
std::vector<int> build(Roads& r,Objective& obj,const std::vector<int>& old,
                       const std::vector<int>& selected,TP until,int rep){
    auto starts=SearchClock::now();
    std::vector<int> day=old,load(r.d),order=selected;
    for(int e:selected)day[e]=-1;
    std::fill(obj.hit.begin(),obj.hit.end(),std::array<uint16_t,3>{});
    for(int i=0;i<r.m;++i)if(day[i]>=0){++load[day[i]];obj.add(i,day[i]);}
    SearchRng rng{std::uint64_t(0x319c0f7ae9a8321ULL+17*rep+r.n+733*r.d)};
    std::vector<I64> key(r.m),cost(r.d);
    for(int e:selected){
        const auto& x=evidence[e];const auto [u,v,w]=r.e[e];
        const int b=x.route.empty()?0:x.route[0].len;
        const int deg=std::min(r.adj[u].size(),r.adj[v].size());
        I64 out=I64(obj.payWeight[e])*obj.miss[e],in=0;
        for(auto [j,p]:obj.rev[e])if(p==0)in+=I64(obj.payWeight[j])*obj.miss[j];
        // Degree-2 pairs are hard constraints. Others use witness impact in both directions.
        key[e]=((deg==2)?(1LL<<55):0)+out+(rep%2?in*2:in/2)+std::min(20000,b)*12
            + (rep?int(rng.next()%180001):e);
    }
    std::sort(order.begin(),order.end(),[&](int a,int b){return key[a]>key[b];});
    std::array<std::pair<I64,int>,30> opt{};
    int count=0;
    for(int e:order){
        if((count&15)==0&&SearchClock::now()>=until){++diag.failed;return {};}
        obj.prices(e,day,cost);
        const auto [u,v,w]=r.e[e];
        for(int endpoint:{u,v})for(auto [q,j]:r.adj[endpoint])if(day[j]>=0)cost[day[j]]+=23000/std::max(1,int(r.adj[endpoint].size())-1);
        for(int d=0;d<r.d;++d)opt[d]={cost[d]+1500*load[d],d};
        std::sort(opt.begin(),opt.begin()+r.d);
        for(int z=0;z<r.d;++z){
            int d=opt[z].second;if(load[d]==r.k)continue;
            day[e]=d;++diag.checked;
            if(r.reaches(day,d,e)){++load[d];obj.add(e,d);++count;break;}
            day[e]=-1;
        }
        if(day[e]<0){diag.placed+=count;++diag.failed;++diag.capacity_fallback;return {};}
    }
    diag.placed+=count;diag.own_after=obj.score(day);
    diag.construct_us+=std::chrono::duration_cast<std::chrono::microseconds>(SearchClock::now()-starts).count();
    return day;
}
std::vector<int> cards(Objective& obj,const std::vector<int>& old,int rep,bool random){
    std::vector<int> order(obj.n);
    std::iota(order.begin(),order.end(),0);
    std::fill(obj.hit.begin(),obj.hit.end(),std::array<uint16_t,3>{});
    for(int i=0;i<obj.n;++i)obj.add(i,old[i]);
    diag.own_before=obj.score(old);
    SearchRng rng{std::uint64_t(0xbb7c80213f31efa3ULL+7919*rep)};
    if(random){
        for(size_t j=0;j<order.size();++j)std::swap(order[j],order[j+rng.next()%(order.size()-j)]);
        order.resize(std::min<int>(obj.n,std::max(30,obj.n/4)));
        return order;
    }
    std::vector<I64> rank(obj.n);
    for(int e:order){
        int day=old[e];const auto& en=evidence[e];
        auto private_loss=I64(obj.payWeight[e])*obj.tariff(e,day);
        obj.remove(e,day);
        I64 spill=0;
        for(size_t j=0;j<obj.rev[e].size();){
            int a=obj.rev[e][j].first,mask=0;
            do{mask|=1<<obj.rev[e][j++].second;}while(j<obj.rev[e].size()&&obj.rev[e][j].first==a);
            if(old[a]==day)spill+=I64(obj.payWeight[a])*(obj.tariff(a,day,mask)-obj.tariff(a,day));
        }
        obj.add(e,day);
        rank[e]=2*spill+private_loss+(rep?int(rng.next()%350001):e);
    }
    std::sort(order.begin(),order.end(),[&](int l,int r){return rank[l]>rank[r];});
    order.resize(std::min<int>(obj.n,std::max(30,obj.n/4)));
    return order;
}
std::vector<int> choose(const Graph& g,const Sites& train,const std::vector<int>& old,
                       const std::vector<int>& cand,TP until){
    if(cand.empty()||cand==old)return old;
    Distances a(g,old),b(g,cand);
    std::vector<int> ids;
    for(int i=0;i<g.n;++i)if(!train.taken[i])ids.push_back(i);
    SearchRng rng{0x19538ba30fc41ae8ull};
    I64 x=0,y=0;int used=0;
    for(int k=0;k<int(ids.size())&&k<AHC017_BYPASS_GUARD&&SearchClock::now()<until;++k){
        std::swap(ids[k],ids[k+rng.next()%(int(ids.size())-k)]);
        I64 ax=0,by=0;bool ok=true;
        for(int d=0;d<g.d;++d){
            if(SearchClock::now()>=until){ok=false;break;}
            ax+=a.full_sum(ids[k],d);by+=b.full_sum(ids[k],d);
        }
        if(!ok)break;
        x+=ax;y+=by;++used;
    }
    diag.compares+=used;
    if(used>=std::min(4,AHC017_BYPASS_GUARD)&&y<x){++diag.selected;return cand;}
    return old;
}
std::vector<int> wrapper(Roads& r,const Graph& g,const Sites& train,const std::vector<int>& old,TP until){
    auto start=SearchClock::now();
    if(evidence.empty()||start+std::chrono::milliseconds(55)>=until)return old;
    ++diag.requested; const int arm=AHC017_BYPASS_ARM;
    const bool multi=arm!=1;
    const bool is_partial=arm==3||arm==4||arm==5;
    if(multi)learn(r,std::min(start+std::chrono::milliseconds(114),until-std::chrono::milliseconds(45)));
    Objective obj(r.d,multi);
    std::vector<int> base=old,all(r.m),none(r.m,-1);
    std::iota(all.begin(),all.end(),0);
    for(int rep=0;rep<AHC017_BYPASS_TRIES;++rep){
        if(SearchClock::now()+std::chrono::milliseconds(25)>=until)break;
        auto chosen=is_partial?cards(obj,base,rep,arm==4):all;
        auto cand=build(r,obj,is_partial?base:none,chosen,until-std::chrono::milliseconds(20),rep);
        if(AHC017_BYPASS_INIT_ONLY&&rep==0&&!cand.empty())return cand;
        auto alt=choose(g,train,base,cand,until);
        if(arm!=5)base=std::move(alt);
    }
    return base;
}
void print(){
    const auto& s=diag;
    std::cerr<<" bypass_parents="<<s.parents<<" bypass_ties="<<s.tie_edges
        <<" bypass_members="<<s.members<<" bypass_mandatory="<<s.unique_members
        <<" bypass_dijkstra="<<s.distance_calls<<" bypass_alts="<<s.alt_count
        <<" bypass_placed="<<s.placed<<" bypass_fail="<<s.failed
        <<" bypass_places="<<s.checked<<" bypass_accept="<<s.selected
        <<" bypass_roots="<<s.compares<<" bypass_init_us="<<s.prepare_us
        <<" bypass_construct_us="<<s.construct_us<<" bypass_req="<<s.requested
        <<" bypass_capfail="<<s.capacity_fallback<<" bypass_before="<<s.own_before
        <<" bypass_after="<<s.own_after<<'\n';
}
}
