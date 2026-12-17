#include <unordered_map>
#include "residue48_bound.hpp"
#include <random>
int main(){
    using namespace residue48;
    mt19937 R(1417421);
    int leaves=0,compressed=0,dominated=0,cap_restrict=0;
    long long material_tie_change=0;
    for(int k=0;k<420;++k){
        Plate p;p.N=20;p.K=3+R()%2;p.q=2+R()%4;p.H=5+R()%3;p.T=10000;p.D=10+R()%5000;
        p.per=(p.N-1)/p.q;p.bands=(p.K+p.per-1)/p.per;
        assert(dose48::arrangement(p.N,p.bands));
        p.tube.resize(p.K);p.target.resize(p.H);
        for(auto& c:p.tube)for(auto& x:c)x=(R()%1000)*.001;
        for(auto& c:p.target)for(auto& x:c)x=(R()%1000)*.001;
        vector<int> usage(p.K);
        p.recipes.assign(p.H,{});
        for(int i=0;i<p.H;++i){
            auto& s=p.recipes[i];if(R()%5==0){s[0]=255;s[1]=R()%p.K;continue;}
            vector<int> in(p.K);
            for(int j=0;j<p.q;++j){
                vector<int> avail;
                for(int c=0;c<p.K;++c)if(usage[c]%p.q+in[c]<p.q)avail.push_back(c);
                assert(!avail.empty());
                auto vz=avail[R()%avail.size()];
                s[j]=vz;++in[vz];
            }
            sort(s.begin(),s.begin()+p.q);
            for(int c=0;c<p.K;++c)usage[c]+=in[c];
        }
        auto base=inspect(p);p.T=base.b.ops+R()%8;
        const auto got=optimize(p,base,0,1);
        const auto fast=optimize(p,base,0,1,false,true);
        assert(got.cost==fast.cost&&got.take==fast.take&&got.ops==fast.ops&&got.pours==fast.pours);
        const auto cut=optimize(p,base,0,1,false,true,true);
        assert(got.cost==cut.cost&&got.take==cut.take&&got.ops==cut.ops&&got.pours==cut.pours);
        assert(got.arcs==fast.arcs&&got.pruned_lanes==fast.pruned_lanes&&got.merged==fast.merged);
        auto errorOnly=optimize(p,base,0,1,true);assert(got.cost<=errorOnly.cost);
        material_tie_change+=got.cost<errorOnly.cost;
        p.count=base.amounts;p.emit();
        assert(p.pours==base.b.need&&int(p.ops.size())==base.b.ops);
        vector<int> count=base.amounts;count[0]=count[1]=0;
        const int q=p.q;auto brute=LLONG_MAX;
        vector<unordered_map<int,pair<int,int>>> signatures(got.terms.size()+1);
        double other=base.E;
        for(auto t:got.terms)other-=base.error[t.at];
        auto dfs=[&](auto&& self,int j,double err)->void{
            int u=count[0],v=count[1];
            const int key=u%q+q*((u>0)+2*(v>0));
            int f0=channel_pours(u,q)+channel_pours(v,q),f1=channel_turns(u,q)+channel_turns(v,q);
            const auto [it,ins]=signatures[j].try_emplace(key,pair{f0,f1});
            if(!ins){assert((it->second==pair{f0,f1}));++dominated;}
            if(j==int(got.terms.size())){
                auto b=budget(count,q,p.H,base.mixed);
                if(b.ops>p.T){++cap_restrict;return;}
                brute=min(brute,1+1LL*p.D*(b.need-p.H)+llround(1e4*(other+err)));++leaves;return;
            }
            const auto& term=got.terms[j];
            for(int x=0;x<=term.s;++x){
                int y=term.s-x;if(x>q-u%q||y>q-v%q)continue;
                count[0]+=x;count[1]+=y;
                self(self,j+1,err+term.e[x]);
                count[0]-=x;count[1]-=y;
            }
        };
        dfs(dfs,0,0.);
        assert(brute==got.cost);
        apply(p,got,0,1);auto c=inspect(p);
        assert(c.b.ops==got.ops&&c.b.need==got.pours&&c.score==got.cost);
        compressed+=got.merged;
    }
    cout<<"random_plans 420 legal_leaves "<<leaves<<" over_budget "<<cap_restrict<<" same_signature_same_resources "<<dominated
        <<" merged_dp "<<compressed<<" material_matters "<<material_tie_change<<'\n';
}
