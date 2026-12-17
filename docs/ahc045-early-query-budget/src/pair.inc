// Exact conditional restricted reassignment: never compare an unqueryable
// changed group with the more optimistic cost of a sample-wise optimal MST.
// Calls are paid from compulsory future group queries, not an expanded budget.
namespace iq_reask {
using P=Boundary045::Panel;
using G=Boundary045::Sizes;
using Clock=certified_mst::Clock;
struct Move{int a,b,delta; unsigned mask;double price;};
static constexpr int max_n=12;
struct Tab{
    int sum[1<<max_n]{};
    int cur[1<<max_n],near[max_n][2<<((max_n+1)/2)];
    void compute(const int (&w)[max_n][max_n],int n){
        const int c=n/2,h=1<<c,u=1<<(n-c),all=h*u;
        for(int x=0;x<n;++x){
            int* t=near[x];
            t[0]=t[h]=100000000;
            for(unsigned z=1;z<unsigned(h);++z)
                t[z]=std::min(t[z&(z-1)],w[x][__builtin_ctz(z)]);
            for(unsigned z=1;z<unsigned(u);++z)
                t[z+h]=std::min(t[(z&(z-1))+h],w[x][c+__builtin_ctz(z)]);
        }
        cur[0]=0;
        for(int i=1;i<all;++i){
            if(!(i&(i-1))){cur[i]=0;continue;}
            int price=100000000;
            for(unsigned rem=i;rem;rem&=rem-1){
                const int x=__builtin_ctz(rem),j=i^(1<<x);
                const int* t=near[x];
                const int p=t[j&(h-1)],q=t[h+(j>>c)];
                const int z=cur[j]+(p<q?p:q);
                if(z<price)price=z;
            }
            cur[i]=price;sum[i]+=price;
        }
    }
};
// Use the same coordinate panels for both current and *all* alternative
// bipartitions. At most 12 nodes = 4096 states. Mean of MSTs; no reranking
// of the unrestricted (possibly unqueryable) initial block list.
static Move optimum(int a,int b,const G& g,const P& panel){
    int u[max_n],first=int(g[a].size()),n=first+int(g[b].size());
    assert(n<=max_n&&panel.size()>=2&&panel.size()<=8);
    std::copy(g[a].begin(),g[a].end(),u);
    std::copy(g[b].begin(),g[b].end(),u+first);
    Tab tab;
    for(const auto& trial:panel){
        int w[max_n][max_n]{};
        for(int i=0;i<n;++i)for(int j=0;j<i;++j){
            int dx=trial[u[i]][0]-trial[u[j]][0],dy=trial[u[i]][1]-trial[u[j]][1];
            w[i][j]=w[j][i]=int(__builtin_sqrt(double(dx*dx+dy*dy)));
        }
        tab.compute(w,n);
    }
    const unsigned all=(1u<<n)-1,old=(1u<<first)-1;
    auto cost=[&](unsigned z){return tab.sum[z]+tab.sum[z^all];};
    unsigned mask=old;int best=cost(old);
    for(unsigned z=1;z<all;++z)if(__builtin_popcount(z)==first){
        int v=cost(z);
        if(v<best){best=v;mask=z;}
    }
    int delta=cost(old)-best;
    return {a,b,delta,mask,double(delta)/panel.size()};
}
static void apply(Model& m,G& g,std::vector<Edges>& known,const P& panel,
                  const std::vector<float>& prior){
    if(panel.size()<3||m.limit<3||prior.empty())return;
    auto start=Clock::now();
    auto end=std::min(start+std::chrono::milliseconds(78),m.stop-std::chrono::milliseconds(495));
    int reserved=0;
    std::vector<int> avail;
    for(int i=0;i<m.m;++i)if(3<=g[i].size()&&int(g[i].size())<=m.limit&&known[i].empty()){
        ++reserved;
        if(g[i].size()+3<=max_n)avail.push_back(i);
    }
    if(m.used+reserved>m.budget||avail.size()<2)return;
    struct Pair{double key;int a,b;};
    std::vector<Pair> pairs;
    int tested=0,adopted=0,best=0;int64_t states=0;
    for(size_t i=0;i<avail.size();++i){
        const int a=avail[i];
        for(size_t j=0;j<i;++j){
            const int b=avail[j];
            if(g[a].size()+g[b].size()>max_n)continue;
            double near=1e9;
            for(int x:g[a])for(int y:g[b])near=std::min(near,double(prior[x*m.n+y]));
            if(near<=1.5*m.width)pairs.push_back({near,a,b});
        }
    }
    std::sort(pairs.begin(),pairs.end(),[](auto x,auto y){return std::tie(x.key,x.a,x.b)<std::tie(y.key,y.a,y.b);});
    std::vector<Move> moves;
    for(auto p:pairs){
        if(Clock::now()>=end||tested>=192)break;
        ++tested;states+=int(panel.size())<<(g[p.a].size()+g[p.b].size());
        auto q=optimum(p.a,p.b,g,panel);
        if(q.price>.065*m.width+4)moves.push_back(q);
    }
    std::sort(moves.begin(),moves.end(),[](auto x,auto y){
        return std::tuple{-x.delta,x.a,x.b}<std::tuple{-y.delta,y.a,y.b};
    });
    std::vector<unsigned char> taken(m.m);
    for(const auto& r:moves){
        const int a=r.a,b=r.b;
        if(taken[a]||taken[b])continue;
        assert(m.used+reserved<=m.budget&&reserved>=2);
        std::vector<int> u=g[a],A,B;
        u.insert(u.end(),g[b].begin(),g[b].end());
        for(int i=0;i<int(u.size());++i)(r.mask>>i&1u?A:B).push_back(u[i]);
        assert(A.size()==g[a].size()&&B.size()==g[b].size());
        ++adopted;best+=r.delta;
        taken[a]=taken[b]=1;
        if constexpr(IQ_PAIR==1){
#ifdef IQ_AUDIT
            std::cerr<<"IQREASK "<<m.used+1<<' '<<a<<' '<<b<<' '<<r.delta<<' '<<panel.size();
            for(int x:g[a])std::cerr<<' '<<x;
            std::cerr<<'\n';
#endif
            g[a].swap(A);g[b].swap(B);
            known[a]=m.query(g[a],false);known[b]=m.query(g[b],false);
            reserved-=2;
        }
    }
#ifdef IQ_AUDIT
    std::cerr<<"IQPAIRS "<<tested<<' '<<adopted<<' '<<best<<' '<<states<<' '
        <<std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count()<<'\n';
#endif
}
}
