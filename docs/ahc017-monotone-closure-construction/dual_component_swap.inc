#ifndef AHC017_COMPONENT
#define AHC017_COMPONENT 0
#endif
#ifndef AHC017_COMPONENT_PERIOD
#define AHC017_COMPONENT_PERIOD 193
#endif
namespace comp17 {
struct Stats{int checks=0,n_components=0,biggest=0,valid=0,priced=0,kept=0,large_kept=0,abort=0;I64 delta=0;};
Stats log;
struct Slot{std::vector<int> edge;int flow=0;I64 hint=0;};
struct Components : DualDayIndex {
    std::vector<int> root,weight,bucket;
    void init(const std::vector<Edge>& e,const std::vector<std::pair<int,int>>& xy){
        build(e,xy);
        root.resize(adj.size());weight.resize(adj.size());bucket.resize(adj.size());
    }
    int find(int v){
        for(;v!=root[v];v=root[v])root[v]=root[root[v]];
        return v;
    }
    void take(int a,int b){
        a=find(a);b=find(b);
        if(a==b)return;
        if(weight[a]>weight[b])std::swap(a,b);
        root[a]=b;weight[b]+=weight[a];
    }
    std::vector<Slot> candidates(const std::vector<int>& x,const bundle17::Bucket& slot,int a,int b,
            const sparse17::Price& guide){
        std::vector<Slot> pool;
        if(faces.empty())return pool;
        std::iota(root.begin(),root.end(),0);std::fill(weight.begin(),weight.end(),1);
        std::fill(bucket.begin(),bucket.end(),-1);
        for(int d:{a,b})for(int i:slot.lists[d]){
            const auto [u,v]=faces[i];
            assert(u!=v);
            take(u,v);
        }
        for(int d:{a,b})for(int i:slot.lists[d]){
            const auto [u,v]=faces[i];
            const int p=find(u);assert(p==find(v));
            if(bucket[p]<0){bucket[p]=pool.size();pool.emplace_back();}
            auto& out=pool[bucket[p]];
            out.edge.push_back(i);
            out.flow+=d==b?1:-1;
            if constexpr(AHC017_COMPONENT>=2)
                out.hint+=guide.open_gain(d,i)-std::int64_t(9000)*guide.close_risk(d==a?b:a,i);
        }
        return pool;
    }
};
std::vector<int> offer(Components& dual,const std::vector<int>& x,const bundle17::Bucket& slot,
       int a,int b,int cap,const std::vector<int>& load,const sparse17::Price& guide,SearchRng& random){
    auto pool=dual.candidates(x,slot,a,b,guide);
    if(pool.empty())return {};
    ++log.checks;log.n_components+=pool.size();
    for(const auto& p:pool)log.biggest=std::max(log.biggest,int(p.edge.size()));
    const auto was=pool.size();
    std::vector<int> picked;
    I64 best=std::numeric_limits<I64>::min();
    auto valid=[&](int q){
        return 0<=load[a]+q&&load[a]+q<=cap&&0<=load[b]-q&&load[b]-q<=cap;
    };
    if constexpr(AHC017_COMPONENT==1){
        const int start=random.next()%was;
        for(int i=0;i<std::min(14,int(was));++i){
            const int at=(start+i)%was;auto& q=pool[at];
            if(q.edge.size()>=4&&q.edge.size()<=36&&valid(q.flow)){picked=q.edge;break;}
            const int p=(at+1+random.next()%std::max(1,int(was)-1))%was;if(p==at)continue;
            auto& z=pool[p];const auto n=q.edge.size()+z.edge.size();
            if(n>=5&&n<=36&&valid(q.flow+z.flow)){
                picked=q.edge;picked.insert(picked.end(),z.edge.begin(),z.edge.end());break;
            }
        }
    }else{
        // First harvest promising nontrivial components; complement balances
        // even when a day's remaining capacity is small. All moves are large
        // enough to be distinct from old one/two-edge repairs.
        auto v=[&](const Slot& q){return (q.edge.size()>36?std::numeric_limits<I64>::min()/4:q.hint);};
        std::stable_sort(pool.begin(),pool.end(),[&](auto& a,auto& b){return v(a)>v(b);});
        const int lim=std::min(int(pool.size()),22);
        for(int i=0;i<lim;++i){
            const auto& p=pool[i];const auto n=p.edge.size();
            if(n>=4&&n<=36&&valid(p.flow)&&p.hint>best){picked=p.edge;best=p.hint;}
            for(int j=i+1;j<lim;++j){
                const auto& q=pool[j];const auto m=n+q.edge.size();const auto val=p.hint+q.hint;
                if(m>=5&&m<=36&&valid(p.flow+q.flow)&&val>best){
                    picked=p.edge;picked.insert(picked.end(),q.edge.begin(),q.edge.end());best=val;
                }
            }
        }
    }
    if(!picked.empty())++log.valid;
    return picked;
}
}
