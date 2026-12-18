#pragma GCC optimize("O3")
#include "model.hpp"
#include <climits>
constexpr int Full=(1<<J)-1;
struct Item {
    int mask=0,cheap=0,exact=0,min_union=4;
    array<double,J> ex{};
};
struct Menu{
    vector<Item> all;
    array<int,4> stages{};
    int checks=0,calls=0,additional=0;
    Menu(const Scene& s){
        map<int,int> raw;
        for(int i=1;i<=Full;++i){
            const int k=popcount(unsigned(i));if(k>3)continue;
            int m=0;
            for(int j=0;j<J;++j)if(i>>j&1)m|=s.asks[j];
            if(popcount(unsigned(m))>s.L)continue;
            if(!raw.contains(m)||raw[m]>k)raw[m]=k;
        }
        for(auto [m,k]:raw){
            Item o;o.mask=m;o.min_union=k;
            for(int i=0;i<J;++i){
                const int q=s.asks[i];if((m&q)!=q)continue;
                if(m==q){o.cheap|=1<<i;o.exact|=1<<i;continue;}
                const auto A=cities(q),B=cities(m&~q);
                auto edge=[&](int a,int b){return s.bound(a,b);};
                const auto cheap=check(A,B,edge);assert(cheap);
                if(cheap->preserve_a)o.exact|=1<<i,o.cheap|=1<<i;
                else{
                    const auto a=exact_preserve(A,B,edge);
                    assert(a.status!=Exact::invalid);checks+=a.block_checks;++calls;
                    if(a.status==Exact::guaranteed)o.exact|=1<<i,++additional;
                }
            }
            assert((o.exact&o.cheap)==o.cheap);++stages[k];all.push_back(o);
        }
        assert(stages[1]>0);
    }
    void pilot(const Scene& s,RNG& r){
        const int H=64;
        for(int k=0;k<H;++k){
            const auto w=s.world(r);
            for(auto& q:all){
                // Empirical bonus coverage only resolves a tie in guaranteed
                // count. Every observed projection is still verified.
                const auto e=oracle(q.mask,w);
                for(int j=0;j<J;++j)if((q.mask&s.asks[j])==s.asks[j]){
                    const auto p=e.part(s.asks[j]);
                    q.ex[j]+=double(p.e.size()+1==size_t(popcount(unsigned(s.asks[j]))))/H;
                }
            }
        }
    }
};
struct Cover{
    const Menu& m;
    vector<int> allow,coverage;
    int count=0;int best[1<<J],pick[1<<J];
    Cover(const Menu& m,int arm):m(m){
        for(int i=0;i<int(m.all.size());++i){
            const auto& t=m.all[i];
            if(arm==1&&t.min_union>1)continue;
            if((arm==2||arm==3)&&t.min_union>2)continue;
            const int c=arm<=2?t.cheap:t.exact;
            if(c){allow.push_back(i);coverage.push_back(c);}
        }
        count=allow.size();
        best[0]=0;pick[0]=-1;
        for(int u=1;u<=Full;++u){
            best[u]=INT_MAX/4;pick[u]=-1;
            double witness=-1.;
            const auto first=1u<<countr_zero(unsigned(u));
            for(int j=0;j<count;++j)if(coverage[j]&first){
                const int after=u&~coverage[j],b=1+best[after];
                if(b>best[u])continue;
                double gain=0.;
                if(arm==5){
                    const auto& z=m.all[allow[j]];
                    for(int t=0;t<J;++t)if(u>>t&1)gain+=z.ex[t];
                }
                if(b<best[u]||gain>witness){
                    best[u]=b;pick[u]=j;witness=gain;
                }
            }
            assert(pick[u]>=0&&best[u]<INT_MAX/4);
        }
    }
};
struct X{
    int n=0,extras=0,vertices=0;
};
X execute(const Scene& s,const vector<Tree>& direct,const State& w,
          const Cover* model,map<int,Tree>& shared){
    int u=Full;
    X x;
    while(u){
        const int j0=countr_zero(unsigned(u));
        int q=s.asks[j0],promised=1<<j0;
        if(model){
            const int j=model->pick[u];q=model->m.all[model->allow[j]].mask;promised=u&model->coverage[j];
        }
        auto [p,empty]=shared.try_emplace(q);
        if(empty)p->second=oracle(q,w);
        const auto& v=p->second;
        int done=0;
        for(int j=0;j<J;++j)if((u>>j&1)&&(q&s.asks[j])==s.asks[j]){
            const auto f=v.part(s.asks[j]);
            if(f.e.size()+1==size_t(popcount(unsigned(s.asks[j])))){
                assert(f.e==direct[j].e);done|=1<<j;
            }
        }
        assert(done&&(done&promised)==promised);
        u&=~done;
        ++x.n;x.extras+=popcount(unsigned(done&~promised));x.vertices+=popcount(unsigned(q));
    }
    return x;
}
