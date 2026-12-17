#ifndef IQ_PLAN
#define IQ_PLAN 1
#endif
#ifndef IQ_PRESSURE
#define IQ_PRESSURE 0
#endif
#ifndef IQ_SCOPE
#define IQ_SCOPE 0
#endif
#ifndef IQ_FASTER
#define IQ_FASTER 0
#endif
#ifndef IQ_PROBE
#define IQ_PROBE 0
#endif
// A dense, *stable* K-neighbour prefix. We only use finite, nonnegative
// scores. Self has a dedicated smallest key, then (value, public vertex id).
// No quantization and no architecture-specific instructions.
namespace iq045 {
using Clock=certified_mst::Clock;
using G=std::vector<std::vector<int>>;
template<int MaxK, class Cost>
inline void nearest(int n,int a,int k,Cost distance,int* out) {
    assert(0<k&&k<=MaxK&&k<=n&&n<65536);
    static_assert(sizeof(float)==4&&std::numeric_limits<float>::is_iec559);
    std::uint64_t top[MaxK];
    std::fill_n(top,k,~std::uint64_t{});
    for(int i=0;i<n;++i){
        const float f=distance(i);
        // Including negative zero: canonical bit pattern of +0.
        const std::uint64_t hi=i==a?0u:1u+(f==0?0u:std::bit_cast<std::uint32_t>(f));
        const std::uint64_t key=(hi<<16)|unsigned(i);
        int p=k-1;
        if(key>=top[p])continue;
        while(p&&key<top[p-1]){top[p]=top[p-1];--p;}
        top[p]=key;
    }
    for(int i=0;i<k;++i)out[i]=int(top[i]&0xffffu);
}
struct Window {
    std::array<int,15> ids{};
    int base=0;
    bool operator==(const Window&)const=default;
};
struct Stats{
    int centers=0,stored=0,queried=0,first=0,last=0;
    int prep=0,select=0,interact=0;
};
struct Tape{std::vector<Window> all;G ranks,selected;};
// Policy 0: incumbent prefix + rescored greedy, no cut-off in tests.
// Policy 1: bit-identical full candidate set + incremental greedy.
// Policy 2: small, interleaved anchor batches; no all-cities candidate barrier.
// Policy 3: as 2, include well-localized witnesses in ambiguous neighbourhoods.
template<int Policy,class Issue>
Stats plan(const Model& m,const G& coarse,int cap,std::vector<int>& seen,
           Clock::time_point start,Clock::time_point end,Issue issue,Tape* trace=nullptr) {
    const int n=m.n,L=m.limit,K=std::min(n,L+5);
    assert(3<=L&&L<=15);
    std::vector<int> owner(n),ids(n),variance(n);
    std::iota(ids.begin(),ids.end(),0);
    for(int h=0;h<m.m;++h)for(int x:coarse[h])owner[x]=h;
    for(int x=0;x<n;++x){
        auto b=m.pos[x];variance[x]=(b.rx-b.lx+b.ry-b.ly)/2;
    }
    std::set<std::vector<int>> unique;
    std::vector<Window> bank;bank.reserve(n*2);
    std::vector<int> score,slot,alive;
    std::vector<std::vector<int>> incident(n);
    score.reserve(n*2);slot.reserve(n*2);alive.reserve(n*2);
    Stats stats;
    auto time_us=[&](auto x,auto y){return int(std::chrono::duration_cast<std::chrono::microseconds>(y-x).count());};
    auto add=[&](std::vector<int>& v){
        std::sort(v.begin(),v.end());
        if(!unique.insert(v).second)return;
        int cross=0,slack=0;
        for(int i=0;i<L;++i)for(int j=0;j<i;++j) {
            int x=v[i],y=v[j],e=m.edge(x,y);
            cross+=owner[x]!=owner[y];slack+=int(m.upper[e]-m.lower[e]);
        }
        Window z;std::copy_n(v.begin(),L,z.ids.begin());
        z.base=27*cross+std::min(320,slack/(8*L));
        if constexpr(Policy==3){
            int reliable=0,uncertain=0;
            for(int x:v){reliable+=variance[x]*4<m.width;uncertain+=variance[x]*2>=m.width;}
            z.base+=64*std::min({reliable,uncertain,(L+2)/3});
        }
        const int id=bank.size();bank.push_back(z);alive.push_back(id);
        if constexpr(Policy>0){
            int val=z.base;
            for(int x:v){val+=1024/(1+seen[x]);incident[x].push_back(id);}
            score.push_back(val);slot.push_back(int(alive.size())-1);
        }
        if(trace)trace->all.push_back(z);
    };
    auto center=[&](int a){
        ++stats.centers;
        if constexpr(Policy==0){
            std::partial_sort(ids.begin(),ids.begin()+K,ids.end(),[&](int u,int v){
                return std::pair{u==a?-1.0f:m.cost[m.edge(a,u)],u}<
                       std::pair{v==a?-1.0f:m.cost[m.edge(a,v)],v};
            });
        }else{
            const float* row=m.cost.data();
            nearest<20>(n,a,K,[&](int x){
                float f=row[x<a?x*n+a:a*n+x];
                if constexpr(Policy==3)if(variance[a]*2>=m.width)
                    f+=0.20f*variance[x];
                return f;
            },ids.data());
        }
        if(trace)trace->ranks.emplace_back(ids.begin(),ids.begin()+K);
        for(int mode=0;mode<(Policy<2?2:1);++mode){
            std::vector<int> v(ids.begin(),ids.begin()+L);
            if(mode==1){
                bool has=std::any_of(v.begin(),v.end(),[&](int x){return owner[x]!=owner[a];});
                if(!has){
                    auto it=std::find_if(ids.begin()+L,ids.begin()+K,[&](int x){return owner[x]!=owner[a];});
                    if(it==ids.begin()+K)continue;
                    v.back()=*it;
                }else if(L<K&&owner[ids[L]]!=owner[a])v.back()=ids[L];
                else continue;
            }
            add(v);
        }
    };
    auto emit=[&](){
        auto now=Clock::now();
        int pos=-1,best=-1;
        for(int i=0;i<int(alive.size());++i){
            int id=alive[i],val;
            if constexpr(Policy==0){
                val=bank[id].base;
                for(int j=0;j<L;++j)val+=1024/(1+seen[bank[id].ids[j]]);
            }else val=score[id];
            if(val>best)best=val,pos=i;
        }
        const int who=alive[pos];auto& w=bank[who];
        std::vector<int> q(w.ids.begin(),w.ids.begin()+L);
        if(trace)trace->selected.push_back(q);
        auto before=Clock::now();stats.select+=time_us(now,before);
        if(!stats.queried)stats.first=time_us(start,before);
        issue(q);
        ++stats.queried;auto after=Clock::now();
        stats.interact+=time_us(before,after);stats.last=time_us(start,after);
        for(int x:q){
            const int v=++seen[x];
            if constexpr(Policy>0){
                const int delta=1024/(1+v)-1024/v;
                for(int id:incident[x])score[id]+=delta;
            }
        }
        alive[pos]=alive.back();alive.pop_back();
        stats.select+=time_us(after,Clock::now());
    };
    if constexpr(Policy<2){
        for(int a=0;a<n&&((a%16)||Clock::now()<end);++a)center(a);
        stats.prep=time_us(start,Clock::now());
    }else{
        // Public inputs only. City IDs are exchangeable under the generator;
        // permute anchors without replacement, interleave choice and issue.
        std::vector<int> stream(n);std::iota(stream.begin(),stream.end(),0);
        uint64_t s=0xe20ef67892f81143ULL;
        for(int i=n;i>1;--i){s^=s<<13;s^=s>>7;s^=s<<17;std::swap(stream[i-1],stream[s%i]);}
        stats.prep=time_us(start,Clock::now());
        int it=0;
        while(stats.queried<cap&&it<n&&Clock::now()<end){
            auto now=Clock::now();
            int add=0;int limit=(stats.queried?5:16);
            while(it<n&&add<limit){
                const int a=stream[it++];
                if(seen[a]&&it+cap<n)continue;
                center(a);++add;
            }
            stats.prep+=time_us(now,Clock::now());
            if(!alive.empty()&&Clock::now()<end)emit();
        }
    }
    while(stats.queried<cap&&!alive.empty()&&Clock::now()<end)emit();
    stats.stored=int(bank.size());
    return stats;
}
inline int budget(const Model& m){
    int compulsory=0;for(int s:m.sizes)compulsory+=3<=s&&s<=m.limit;
    const int cap=std::min({IR_EARLY_CAP,(512+m.limit-1)/m.limit,std::max(0,m.budget-compulsory-30)});
    return cap;
}
} // namespace iq045
static EarlyObservation045 initial_observe(Model& m,const std::vector<std::vector<int>>& coarse){
    using Clock=certified_mst::Clock;
    const auto begin=Clock::now();
    const auto max_time=std::min(m.stop-std::chrono::milliseconds(1250),begin+std::chrono::milliseconds(45));
    EarlyObservation045 out;out.seen.resize(m.n);
    const int cap=iq045::budget(m);
    if(cap<=0||m.limit<3)return out;
    const int q0=m.used;
    const auto u=iq045::plan<IQ_PLAN>(m,coarse,cap,out.seen,begin,max_time,[&](const auto& w){m.query(w,true);});
    out.used=u.queried;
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
    std::cerr<<"IQPLAN "<<cap<<' '<<u.centers<<' '<<u.stored<<' '<<u.first<<' '<<u.last<<' '
        <<u.prep<<' '<<u.select<<' '<<u.interact<<'\n';
#endif
    return out;
}
