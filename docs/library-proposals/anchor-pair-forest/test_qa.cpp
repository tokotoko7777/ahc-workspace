#pragma GCC optimize("O3")
#include "anchored-ternary.hpp"
#include <array>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
using namespace std;
using A=ahc_ternary_belief::Anchored<3>;
using B=ahc_ternary_belief::Belief<3>;
static constexpr int K=3,N=8;
int main(){
    mt19937 r(6323551);
    int histories=0,factors=0,pairs=0,stops=0;int64_t worlds=0;
    double residual=0;
    for(int run=0;run<720;++run){
        A q(N),qrev(N);
        array<B::Dist,N> prior;
        array<int,N> planted;
        for(int i=0;i<N;++i){
            auto& v=prior[i];for(double& h:v)h=r()%7;
            const int u=planted[i]=r()%K;
            v[u]+=1;B::norm(v,v);assert(q.set_prior(i,v)&&qrev.set_prior(i,v));
        }
        // A factor tree after merging blocks. In the plain ternary graph,
        // each common edge with k children makes k-1 short loops.
        int g=2+run%3;
        vector<vector<int>> S{{0,1},{2,g+2}};
        for(int j=2;j<g+2;++j)S[0].push_back(j);
        for(int j=g+3;j<N;++j)S[1].push_back(j);
        auto second_uses_root=(run%4==1);
        if(second_uses_root)S[1][0]=0;
        for(auto& tags:S){
            vector<A::Leaf> L;
            for(unsigned j=2;j<tags.size();++j){
                const auto [a,b,c]=array{tags[0],tags[1],tags[j]};
                A::Leaf z{c,run%3?(r()%100)*0.001:0,{}};
                const auto must=B::encode(planted[a],planted[b],planted[c]);
                for(int k=0;k<27;++k)if(k==int(must)||r()%3){
                    z.adds.push_back({uint16_t(k),double(1+r()%100)});
                    if(r()%4==0)z.adds.push_back({uint16_t(k),double(1+r()%100)});
                }
                ++factors;L.push_back(std::move(z));
            }
            assert(q.add(tags[0],tags[1],L));
            std::reverse(L.begin(),L.end());assert(qrev.add(tags[0],tags[1],L));
        }
        A::Leaf some{1,1.,{}};
        assert(!q.add(0,1,{some})&&!q.add(0,0,{some})&&!q.add(0,1,{}));
        some.var=2;some.floor=-1;
        assert(!q.add(0,1,{some})&&q.blocks()==2);
        vector<A::BlockPairs> exact_block;
        vector<vector<array<double,27>>> phi;
        for(int k=0;k<q.blocks();++k){
            const auto& b=q.block(k);
            auto& h=exact_block.emplace_back();h.leaf.resize(b.C.size());
            auto& F=phi.emplace_back();
            for(const auto& f:b.C){
                auto& v=F.emplace_back();v.fill(f.floor);for(auto [i,w]:f.adds)v[i]+=w;
            }
        }
        double Z=0.;array<B::Dist,N> exact{};array<int,N> i{};
        auto rec=[&](auto&& self,int u,double p)->void{
            if(u<N){
                for(int j=0;j<K;++j){
                    i[u]=j;self(self,u+1,p*prior[u][j]);
                }return;
            }
            ++worlds;
            for(int k=0;k<q.blocks();++k){
                const auto& b=q.block(k);
                for(unsigned j=0;j<b.C.size();++j){
                    p*=phi[k][j][B::encode(i[b.a],i[b.b],i[b.C[j].var])];
                }
            }
            if(p==0.)return;
            for(int x=0;x<N;++x)exact[x][i[x]]+=p;
            for(int k=0;k<q.blocks();++k){
                const auto& b=q.block(k);auto& o=exact_block[k];
                o.anchor[K*i[b.a]+i[b.b]]+=p;
                for(unsigned j=0;j<b.C.size();++j){
                    int c=i[b.C[j].var];
                    o.leaf[j][0][K*i[b.a]+c]+=p;
                    o.leaf[j][1][K*i[b.b]+c]+=p;
                }
            }
            Z+=p;
        };
        rec(rec,0,1.);assert(Z>0.);
        auto compare=[&](const auto& x,const auto& y){
            assert(x.size()==y.size());for(unsigned j=0;j<x.size();++j){
                const auto d=abs(x[j]-y[j]/Z);assert(d<5e-12);residual=max(residual,d);
            }
        };
        if(run%3==0){
            const int k=1+run/3%3;
            const auto before=q;
            auto intact=before;intact.run(1,1.,[]{return false;});
            int s=0;const auto r=q.run(1,1.,[&]{return s++==k-1;});
            assert(r.stopped&&r.rounds==0&&r.completed_messages==0);
            for(int u=0;u<N;++u)assert(q.marginal(u)==before.marginal(u));
            ++stops;
            auto j=q.run(1,1.,[]{return false;});assert(!j.stopped);
            for(int u=0;u<N;++u)assert(q.marginal(u)==intact.marginal(u));
        }
        const auto task=q.run(32,1.,[]{return false;});
        assert(task.rounds<32&&!task.stopped&&!task.contradictions);
        qrev.run(32,1.,[]{return false;});
        for(int v=0;v<N;++v){compare(q.marginal(v),exact[v]);compare(qrev.marginal(v),exact[v]);}
        for(int k=0;k<q.blocks();++k){
            auto a=q.pairs(k),b=qrev.pairs(k);auto& expected=exact_block[k];
            assert(a.possible&&b.possible);
            compare(a.anchor,expected.anchor);compare(b.anchor,expected.anchor);++pairs;
            for(unsigned j=0;j<a.leaf.size();++j)for(int t=0;t<2;++t){
                compare(a.leaf[j][t],expected.leaf[j][t]);
                compare(b.leaf[a.leaf.size()-1-j][t],expected.leaf[j][t]);++pairs;
            }
        }
        ++histories;
    }
    // No positive world: caller can distinguish impossible from a usable message.
    A bad(3);
    assert(bad.add(0,1,{A::Leaf{2,0.,{}}}));
    assert(bad.run(2,1.,[]{return false;}).contradictions>0);
    assert(!bad.pairs(0).possible);
    // A tiny feasible world survives a product of small likelihoods:
    // dominant modes of individual leaves disagree, leaving two equal ~2^-1000
    // modes on A. All other anchor states remain exactly impossible.
    {
        A m(5);
        double tiny=std::ldexp(1.,-200);
        A::Leaf a{2,0.,{{uint16_t(B::encode(0,0,0)),1.},{uint16_t(B::encode(1,0,0)),tiny}}};
        A::Leaf b{3,0.,{{uint16_t(B::encode(0,0,0)),tiny},{uint16_t(B::encode(1,0,0)),1.}}};
        A::Leaf c{4,0.,{{uint16_t(B::encode(0,0,0)),tiny},{uint16_t(B::encode(1,0,0)),tiny},
                         {uint16_t(B::encode(2,1,0)),1.}}};
        assert(m.set_prior(1,{1.,0.,0.})&&m.add(0,1,{a,b,c}));
        const auto z=m.run(10,1.,[]{return false;});
        auto w=m.pairs(0);auto q=m.marginal(0);assert(w.possible&&abs(q[0]-.5)<1e-12&&abs(q[1]-.5)<1e-12&&q[2]==0.);
    }
    cout<<setprecision(12)<<"histories "<<histories<<" factors "<<factors<<" pairs "<<pairs
        <<" worlds "<<worlds<<" stopped "<<stops<<" max_error "<<residual<<'\n';
}
