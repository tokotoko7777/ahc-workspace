// Pre-group observation, never an additional global question budget. Public
// rectangle centers build the windows; official oracle replies are the inputs
// to an approximate coordinate fit and a learned-cost variant.
struct EarlyObservation045{
    std::vector<std::vector<std::array<int,2>>> panel;
    std::vector<int> seen;
    int used=0;
};
static EarlyObservation045 initial_observe(Model& m,const std::vector<std::vector<int>>& coarse){
    using Clock=certified_mst::Clock;
    const auto begin=Clock::now();
    const auto max_time=std::min(m.stop-std::chrono::milliseconds(1250),begin+std::chrono::milliseconds(45));
    EarlyObservation045 out;out.seen.resize(m.n);
    const int L=m.limit;
    int compulsory=0;for(int s:m.sizes)compulsory+=3<=s&&s<=L;
    const int cap=std::min({IR_EARLY_CAP,(512+L-1)/L,std::max(0,m.budget-compulsory-30)});
    if(cap<=0||L<3)return out;
    std::vector<std::vector<int>> windows;
    std::vector<int> own(m.n,-1),ids(m.n);std::iota(ids.begin(),ids.end(),0);
    for(int k=0;k<m.m;++k)for(int v:coarse[k])own[v]=k;
    std::set<std::vector<int>> uniq;
    std::vector<int64_t> base;
    base.reserve(m.n*2);
    for(int a=0;a<m.n&&((a%16)||Clock::now()<max_time);++a){
        const int K=std::min(m.n,L+5);
        std::partial_sort(ids.begin(),ids.begin()+K,ids.end(),[&](int u,int v){
            return std::pair{u==a?-1.0f:m.cost[m.edge(a,u)],u}<
                   std::pair{v==a?-1.0f:m.cost[m.edge(a,v)],v};
        });
        for(int mode=0;mode<2;++mode){
            std::vector<int> v(ids.begin(),ids.begin()+L);
            if(mode==1){
                // Deliberately create one window that can adjudicate a neighbor
                // on the other side of the coarse geometry grouping.
                bool has=std::any_of(v.begin(),v.end(),[&](int x){return own[x]!=own[a];});
                if(!has){
                    auto it=std::find_if(ids.begin()+L,ids.begin()+K,[&](int x){return own[x]!=own[a];});
                    if(it==ids.begin()+K)continue;
                    v.back()=*it;
                }else if(L<K&&own[ids[L]]!=own[a])v.back()=ids[L];
                else continue;
            }
            std::sort(v.begin(),v.end());
            if(!uniq.insert(v).second)continue;
            int64_t crossings=0,slack=0;
            for(int i=0;i<L;++i)for(int j=0;j<i;++j){
                int x=v[i],y=v[j],e=m.edge(x,y);
                if(own[x]!=own[y])++crossings;
                slack+=int(m.upper[e]-m.lower[e]);
            }
            windows.push_back(std::move(v));
            base.push_back(27*crossings+std::min<int64_t>(320,slack/std::max(1,8*L)));
        }
    }
    const int q0=m.used;
    while(out.used<cap&&!windows.empty()&&Clock::now()<max_time){
        int pos=-1;int64_t utility=-1;
        for(int i=0;i<int(windows.size());++i){
            auto v=base[i];
            for(int x:windows[i])v+=1024/(1+out.seen[x]);
            if(v>utility)utility=v,pos=i;
        }
        m.query(windows[pos],true);
        ++out.used;
        for(int v:windows[pos])++out.seen[v];
        windows[pos]=std::move(windows.back());windows.pop_back();base[pos]=base.back();base.pop_back();
    }
    if(out.used>=3){
        const auto fit_end=std::min(m.stop-std::chrono::milliseconds(1130),Clock::now()+std::chrono::milliseconds(IR_EARLY_FIT_MS));
        latent(m,&out.panel,fit_end);
    }
    assert(out.used==m.used-q0);
#ifdef IR_AUDIT
    std::cerr<<"IREARLY "<<out.used<<' '<<out.panel.size()<<' '
        <<std::count_if(out.seen.begin(),out.seen.end(),[](int x){return x>0;})<<' '
        <<m.inequalities.size()<<' '
        <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-begin).count()<<'\n';
#endif
    return out;
}
