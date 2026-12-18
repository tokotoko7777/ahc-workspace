#pragma GCC optimize("O3")
#include "finite-model.hpp"
#include <unordered_map>
constexpr int Pilot=256;
using Pieces=array<uint64_t,4>;
struct Mask { Pieces p{}; };
bool operator==(const Mask&a,const Mask&b){return a.p==b.p;}
int size(const Mask& a){int x=0;for(auto d:a.p)x+=popcount(d);return x;}
Mask intersect(Mask a,const Mask&b){for(unsigned i=0;i<a.p.size();++i)a.p[i]&=b.p[i];return a;}
void set(Mask& m,int i){m.p[i/64]|=UINT64_C(1)<<(i&63);}
Mask first_mask(int n){Mask m;for(int i=0;i<n;++i)set(m,i);return m;}
struct Data{
    const Scene &s;Menu &menu;
    vector<array<uint8_t,Pilot>> reply;
    vector<array<Mask,1<<J>> bins;
    vector<int> counts;
    Data(const Scene&s,Menu&m,uint64_t seed):s(s),menu(m),reply(m.all.size()),bins(m.all.size()){
        RNG r{seed};counts.assign(m.all.size(),0);
        for(int j=0;j<Pilot;++j){
            const auto x=s.world(r);
            for(int i=0;i<int(m.all.size());++i){
                const auto& q=m.all[i];const auto w=oracle(q.mask,x);int mask=0;
                for(int t=0;t<J;++t)if((q.mask&s.asks[t])==s.asks[t]){
                    auto z=w.part(s.asks[t]);
                    if(z.e.size()+1==size_t(popcount(unsigned(s.asks[t]))))mask|=1<<t;
                }
                assert((mask&q.exact)==q.exact);
                reply[i][j]=mask;set(bins[i][mask],j);
            }
        }
    }
    void expected(int n){
        for(int i=0;i<int(menu.all.size());++i){
            auto& o=menu.all[i];o.ex.fill(0.);
            for(int j=0;j<n;++j)for(int p=0;p<J;++p)if(reply[i][j]>>p&1)o.ex[p]+=1./n;
        }
    }
};
struct QueryKey{
    Mask m;int state,depth;
    bool operator==(const QueryKey& b)const{return m==b.m&&state==b.state&&depth==b.depth;}
};
struct Hash{
    size_t operator()(const QueryKey& x)const{
        size_t z=x.state*17+x.depth;for(auto w:x.m.p)z=(z^std::rotl(w,23))*0x9e3779b97f4a7c15ULL;return z;
    }
};
struct V{double cost=0;int q=-1;};
struct Engine{
    const Data& D;const Cover& hard;int n,H;
    Mask whole;
    array<vector<int>,1<<J> adm;
    array<V,1<<J> station;
    unordered_map<QueryKey,V,Hash> cache;
    uint64_t hits=0,steps=0,used=0;
    Engine(const Data& d,const Cover& h,int n):D(d),hard(h),n(n),H(16),whole(first_mask(n)){
        cache.reserve(2048);
        for(int u=1;u<=Full;++u)for(int j:hard.allow){
            int q=(D.menu.all[j].exact)&u;
            if(q&&(hard.best[u&~q]+1==hard.best[u]))adm[u].push_back(j);
        }
        for(int u=1;u<=Full;++u){
            V v{1e5,-1};
            for(int q:adm[u]){
                double x=0.;
                for(int j=0;j<n;++j)x+=station[u&~D.reply[q][j]].cost;
                x=1.+x/n;
                if(pair{x,q}<pair{v.cost,v.q})v={x,q};
            }
            assert(v.q>=0);
            station[u]=v;
        }
    }
    int bybits(int u,int n)const{
        int q=-1;double best=-1.;
        for(int k:adm[u]){
            double x=0.;
            for(int j=0;j<n;++j)x+=popcount(unsigned(D.reply[k][j]&u));
            if(x>best)best=x,q=k;
        }
        assert(q>=0);return q;
    }
    V estimate(int u,Mask m,int depth){
        if(!u)return {};
        if(depth<=0)return {double(hard.best[u]),-1};
        const int n0=size(m);assert(n0>0);
        QueryKey x{m,u,depth};
        auto it=cache.find(x);
        if(it!=cache.end()){++hits;return it->second;}
        if(cache.size()>=75000)return station[u]; // atomic fallback to same hard guarantee
        ++steps;
        V best{1e5,-1};
        for(int q:adm[u]){
            double v=1.;
            if(depth==1){
                int t=0;
                for(int j=0;j<256;++j)if(m.p[j/64]>>(j&63)&1u)t+=hard.best[u&~D.reply[q][j]];
                v+=double(t)/n0;
            }else{
                for(int r=0;r<=Full;++r){
                    const Mask n=intersect(m,D.bins[q][r]);const int k=size(n);if(!k)continue;
                    const auto z=estimate(u&~r,n,depth-1);
                    v+=z.cost*(double(k)/n0);
                }
            }
            if(v<best.cost-1e-12||(abs(v-best.cost)<=1e-12&&q<best.q))best={v,q};
        }
        assert(best.q>=0);cache.emplace(x,best);return best;
    }
};
struct Count{
    int asks=0,vertices=0,posterior_resets=0,posterior_use=0;
};
int coverage(const Scene& s,int q,const Tree& z,const vector<Tree>& direct){
    int done=0;
    for(int j=0;j<J;++j)if((q&s.asks[j])==s.asks[j]){
        const auto p=z.part(s.asks[j]);
        if(p.e.size()+1==size_t(popcount(unsigned(s.asks[j])))){assert(p.e==direct[j].e);done|=1<<j;}
    }
    return done;
}
Count run(const Scene& s,const Data& d,const Cover& h,const State& w,vector<Tree>& direct,map<int,Tree>& shared,
          int arm,Engine& m,Engine& big,const Cover& old64,const Cover& old256){
    int u=Full;
    const int n=arm>=5&&arm!=6?256:128;
    Mask possible=first_mask(n);Count cnt;
    while(u){
        int q=-1;
        if(arm<=1){
            const Cover& old=arm==0?old64:old256;
            q=old.allow[old.pick[u]];
        }else if(arm==2)q=big.bybits(u,256);
        else if(arm==3)q=m.station[u].q;
        else{
            assert(arm==4||arm==5||arm==6);
            if(arm==5)q=big.estimate(u,possible,2).q;
            else q=m.estimate(u,possible,2).q;
        }
        assert(q>=0);const int full=d.menu.all[q].mask;
        auto [seen,empty]=shared.try_emplace(full);if(empty)seen->second=oracle(full,w);
        const int got=coverage(s,full,seen->second,direct);
        const int promised=d.menu.all[q].exact&u;
        assert(promised&&((got&promised)==promised)&&h.best[u&~promised]+1==h.best[u]);
        u&=~got;++cnt.asks;cnt.vertices+=popcount(unsigned(full));
        if((arm==4||arm==5)&&u){
            possible=intersect(possible,d.bins[q][got]);
            if(size(possible)<16){possible=first_mask(n);++cnt.posterior_resets;}
            else ++cnt.posterior_use;
        }
    }
    assert(cnt.asks<=h.best[Full]);return cnt;
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);assert(argc==1||argc==3);
    const int first=argc==3?stoi(argv[1]):0,last=argc==3?stoi(argv[2]):192;
    const int size[]{88,104},H=512,Arms=7;
    const uint64_t seeds[]{0x13c7a8491662b7fcULL,0xc044585054fbc665ULL};
    for(int a=0;a<2;++a)for(int k=0;k<size[a];++k){
        const int id=(a?size[0]:0)+k;if(id<first||id>=last)continue;
        RNG root{seeds[a]+uint64_t(k)*0x9e3779b97f4a7c15ULL};
        Scene s(root.get(),k%4,4+(k/4)%8);
        const auto start=cpu();Menu m(s);Data d(s,m,root.get());
        d.expected(64);Cover moderate(m,5);
        d.expected(256);Cover strong(m,5),hard(m,4);
        Engine c(d,hard,128),big(d,hard,256);
        const uint64_t prep=cpu()-start;
        RNG held{root.get()};array<Count,Arms> tot{};
        for(int j=0;j<H;++j){
            const auto w=s.world(held);map<int,Tree> shared;
            vector<Tree> direct;
            for(int q:s.asks){
                auto p=oracle(q,w);
                if(j%128==0)assert(prim(q,w).e==p.e);
                direct.push_back(p);shared.emplace(q,p);
            }
            for(int i=0;i<Arms;++i){
                const auto v=run(s,d,hard,w,direct,shared,i,c,big,moderate,strong);
                tot[i].asks+=v.asks;tot[i].vertices+=v.vertices;tot[i].posterior_resets+=v.posterior_resets;
                tot[i].posterior_use+=v.posterior_use;
            }
        }
        cout<<"scene "<<a<<' '<<k<<' '<<s.kind<<' '<<s.L<<' '<<hard.best[Full]<<' '<<prep<<' '<<c.steps<<' '<<big.steps
             <<' '<<c.hits<<' '<<big.hits<<'\n';
        for(int i=0;i<Arms;++i){
            auto q=tot[i];cout<<"arm "<<i<<' '<<q.asks<<' '<<q.vertices<<' '<<q.posterior_resets<<' '<<q.posterior_use<<'\n';
        }
    }
}
