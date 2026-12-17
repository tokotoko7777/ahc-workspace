// Exact small-forest change paid for by saved questions, not by dropping
// any mandatory MST or accepting a proxy improvement as fact.
namespace qf_repart045 {
using Clock=certified_mst::Clock;
using G=std::vector<std::vector<int>>;
using P=std::vector<std::vector<std::array<int,2>>>;
struct Offer {
    int a,b;std::vector<int> cities;
    unsigned old=0;
    float near=0,expected=0;
    int matches=0,tested=0;
};
static std::vector<int> pack(const std::vector<int>& A,const std::vector<int>& B){
    std::vector<int> q=A;q.insert(q.end(),B.begin(),B.end());std::sort(q.begin(),q.end());
    return q;
}
template<class W> static float predicted(Offer& w,const Model& m,int sa,W scale,bool local){
    const int n=w.cities.size();
    multi_cut045::Matrix matrix{};
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)matrix[15*i+j]=scale(w.cities[i],w.cities[j]);
    auto h=multi_cut045::predict(matrix,n);
    Edges E;
    for(int i=0;i<n-1;++i)E.emplace_back(w.cities[h.tree[i].a],w.cities[h.tree[i].b]);
    auto s=qflow045::pair_split(m,E,w.cities,sa,w.old);
    if(!s.valid)return 0;
    // Predicted cost of both *original* trees on the same coordinates,
    // never accumulated from the sampled union answer.
    int s0=0,s1=0;
    for(int h0=0;h0<2;++h0){
        int v[15],sz=0;
        for(int i=0;i<n;++i)if((w.old>>i&1U)==unsigned(h0))v[sz++]=i;
        int d[15],p=0;std::fill_n(d,sz,20000);d[0]=0;
        for(int i=0;i<sz;++i){
            int k=-1;
            for(int j=0;j<sz;++j)if(!(p>>j&1)&&(k<0||d[j]<d[k]))k=j;
            p|=1<<k;s0+=d[k];
            for(int j=0;j<sz;++j)if(!(p>>j&1)){
                int a=std::min(v[j],v[k]),b=std::max(v[j],v[k]);
                d[j]=std::min(d[j],matrix[15*a+b]);
            }
        }
    }
    const int mx=h.tree[s.edge].w;
    for(int i=0;i<n-1;++i)s1+=h.tree[i].w;
    assert(s0+mx>=s1);
    w.matches+=s0+mx>s1;
    return float(s0+mx-s1);
}
static int apply(Model& m,G& g,std::vector<Edges>& known,const P& cached,
                 std::vector<unsigned char>& excluded,qflow045::Flow& f){
    const auto start=Clock::now();
    const auto stop=std::min(m.stop-std::chrono::milliseconds(9),start+std::chrono::milliseconds(64));
    if(m.used>=m.budget||start+std::chrono::milliseconds(7)>=stop||m.limit<4)return 0;
    std::vector<int> who(m.n),pool;
    for(int h=0;h<m.m;++h)if(!excluded[h]&&g[h].size()>=2&&g[h].size()+2<=size_t(m.limit))
        for(int v:g[h]){who[v]=h;pool.push_back(v);}
    if(pool.size()<4)return 0;
    std::set<std::vector<int>> seen;
    for(const auto& o:m.qf_tape){
        auto s=o.cities;std::sort(s.begin(),s.end());seen.insert(std::move(s));
    }
    std::vector<unsigned char> made(size_t(m.m)*m.m);
    std::vector<Offer> offers;
    const auto fast=std::min(stop-std::chrono::milliseconds(5),start+std::chrono::milliseconds(18));
    for(int x:pool){
        if(Clock::now()>=fast)break;
        const int a=who[x];
        const int K=std::min(14,int(pool.size()));int near[14];
        iq045::nearest<14>(pool.size(),-1,K,[&](int j){return m.length(x,pool[j]);},near);
        for(int i=0;i<K;++i){
            const int y=pool[near[i]],b=who[y];
            if(a==b||g[a].size()+g[b].size()>size_t(m.limit))continue;
            const int u=std::min(a,b),v=std::max(a,b),id=u*m.m+v;
            if(made[id])continue;made[id]=1;
            Offer q{u,v,pack(g[u],g[v]),0,m.length(x,y),0,0,0};
            if(seen.contains(q.cities))continue;
            for(int k=0;k<int(q.cities.size());++k)
                if(who[q.cities[k]]==u)q.old|=1u<<k;
            q.expected=predicted(q,m,g[u].size(),[&](int a,int b){return int(m.length(a,b));},true);
            q.matches=0;
            offers.push_back(std::move(q));
        }
    }
    std::sort(offers.begin(),offers.end(),[](const auto& a,const auto& b){
        return std::tuple{-a.expected,a.near,a.a,a.b}<std::tuple{-b.expected,b.near,b.a,b.b};
    });
    P tmp;const auto& P0=cached.size()>=2?cached:(tmp=qflow045::simple_panel(m));
    const auto price_end=std::min(stop-std::chrono::milliseconds(7),Clock::now()+std::chrono::milliseconds(24));
    int tested=0;
    for(auto& z:offers){
        if(Clock::now()>=price_end||tested==std::max(120,(m.budget-m.used)*8))break;
        ++tested;
        float e=0;
        for(const auto& sample:P0){
            e+=predicted(z,m,g[z.a].size(),[&](int a,int b){
                const int dx=sample[a][0]-sample[b][0],dy=sample[a][1]-sample[b][1];
                return int(std::sqrt(double(dx*dx+dy*dy)));
            },true);
        }
        z.tested=P0.size();z.expected=e/P0.size();
    }
    const int proposed=offers.size();
    offers.resize(tested);
    std::sort(offers.begin(),offers.end(),[](const auto& a,const auto& b){
        return std::tuple{-a.expected,-a.matches,a.near,a.a,a.b}<std::tuple{-b.expected,-b.matches,b.near,b.a,b.b};
    });
    int probes=0,changes=0,limit=std::min(m.budget,m.used+64);
    for(auto& q:offers){
        if(m.used>=limit||Clock::now()>=stop||q.expected<std::max(10.f,0.027f*m.width))break;
        if(excluded[q.a]||excluded[q.b])continue;
        if(q.matches*2<q.tested)continue;
        auto ret=m.query(q.cities,false);
        ++probes;
        auto choice=qflow045::pair_split(m,ret,q.cities,g[q.a].size(),q.old);
        if(!choice.valid)continue;
        assert(choice.mask!=q.old);
        const auto [x,y]=ret[choice.edge];
        G of(2);std::array<Edges,2> T;
        for(int j=0;j<int(q.cities.size());++j)
            of[1-(choice.mask>>j&1U)].push_back(q.cities[j]);
        for(int j=0;j<int(ret.size());++j)if(j!=choice.edge){
            auto [a,b]=ret[j];
            int h=std::binary_search(of[0].begin(),of[0].end(),a)?0:1;
            assert(std::binary_search(of[h].begin(),of[h].end(),b));
            T[h].emplace_back(a,b);
        }
#ifdef QFLOW_AUDIT
        std::cerr<<"QFREPART "<<m.used<<' '<<q.a<<' '<<q.b<<' '<<q.old<<' '<<choice.mask<<' '<<x<<' '<<y<<'\n';
#endif
        for(int j=0;j<2;++j){
            const int h=j?q.b:q.a;
            assert(of[j].size()==g[h].size()&&T[j].size()+1==of[j].size());
            g[h]=std::move(of[j]);known[h]=std::move(T[j]);excluded[h]=1;
        }
        ++changes;
    }
    f.core_changes+=changes;
#ifdef QFLOW_AUDIT
    std::cerr<<"QF2INFO "<<proposed<<' '<<tested<<' '<<probes<<' '<<changes<<'\n';
#endif
    return probes;
}
}
