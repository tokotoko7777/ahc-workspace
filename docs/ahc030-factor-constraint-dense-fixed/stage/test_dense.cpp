#define AHC030_TEST
#include "formal_baseline.cpp"
#include "factor.inc"
#include "constraint_poly.inc"
#include "dense.inc"
struct Raw {int atom;factor30::Mask cover;};
using Mass=vector<vector<uint64_t>>;
static pair<factor30::Value,Mass> brute(const factor30::Graph& g,const vector<vector<Raw>>& raw) {
    factor30::Value all;
    Mass support(g.v.size());
    for(int i=0;i<int(g.v.size());++i)support[i].resize(g.v[i].atoms.size());
    vector<int> ct(g.c.size()),atom(g.v.size());
    auto dfs=[&](auto&& self,int i,factor30::Mask cover)->void{
        if(i==int(raw.size())){
            for(int j=0;j<int(g.c.size());++j)if(ct[j]!=g.c[j].target)return;
            if(all.count==0.)all.certain=cover;
            else all.certain&=cover;
            all.possible|=cover;++all.count;
            for(int j=0;j<i;++j)++support[j][atom[j]];
            return;
        }
        for(const auto& s:raw[i]){
            atom[i]=s.atom;
            const auto& b=g.v[i].atoms[s.atom].key;
            for(int e:g.v[i].adj)ct[g.e[e].c]+=b[g.e[e].c];
            self(self,i+1,cover|s.cover);
            for(int e:g.v[i].adj)ct[g.e[e].c]-=b[g.e[e].c];
        }
    };
    dfs(dfs,0,{});
    return {all,support};
}
static void check(const auto& a,const pair<factor30::Value,Mass>& b) {
    assert(a.complete&&a.sum.count==b.first.count&&a.sum.possible==b.first.possible&&a.sum.certain==b.first.certain);
    for(int i=0;i<int(b.second.size());++i)
        for(int j=0;j<int(b.second[i].size());++j)
            assert(abs(a.mass[i][j]-b.second[i][j])<1e-8);
}
int main(){
    mt19937 rng(640725103);
    uint64_t trees=0,loops=0,nosol=0,valid=0,cache=0,atomic=0,loop_stop=0;
    for(int k=0;k<1500;++k){
        const int m=1+rng()%6,q=rng()%8;
        factor30::Graph g;g.v.resize(m);g.c.resize(q);
        for(int j=0;j<q;++j){
            g.c[j].cell=j;
            for(int i=0;i<m;++i)if(rng()%3==0)g.join(i,j);
            g.c[j].target=rng()%(1+g.c[j].adj.size());
        }
        vector<vector<Raw>> raw(m);
        for(int i=0;i<m;++i){
            auto& x=g.v[i];unordered_map<factor30::Mask,int> group;
            const int p=1+rng()%4;
            for(int r=0;r<p;++r){
                factor30::Mask key,cover;
                for(int e:x.adj)if(rng()%2==0){key.set(g.e[e].c);cover.set(g.e[e].c);}
                for(int j=q;j<q+15;++j)if(rng()%5==0)cover.set(j);
                const auto [itr,first]=group.try_emplace(key,x.atoms.size());
                if(first)x.atoms.push_back({key,{r},{1.,cover,cover}});
                else{
                    auto& z=x.atoms[itr->second];z.site.push_back(r);
                    z.v.count++;z.v.possible|=cover;z.v.certain&=cover;
                }
                raw[i].push_back({itr->second,cover});
            }
        }
        const auto ref=brute(g,raw);
        const factor30::Limits lim{65536,5000000,Clock::time_point::max()};
        const auto got=factor30::solve(g,lim,true,true);
        check(got,ref);
        const auto poly=constraint30::solve(g,{8192,10000000,lim.until});
        check(poly,ref);
        const auto exact=dense30::solve<true>(g,{32768,10000000,lim.until});
        assert(exact.complete&&exact.exact_certain&&exact.count==ref.first.count);
        assert(exact.possible==ref.first.possible&&exact.certain==ref.first.certain);
        const auto scalar=dense30::solve<false>(g,{32768,10000000,lim.until});
        assert(scalar.complete&&scalar.count==ref.first.count&&scalar.possible==ref.first.possible);
        assert((scalar.certain&ref.first.certain)==scalar.certain);
        for(int i=0;i<int(g.v.size());++i)for(int j=0;j<int(g.v[i].atoms.size());++j)
            assert(abs(exact.mass[i][j]-double(ref.second[i][j]))<1e-8&&abs(scalar.mass[i][j]-double(ref.second[i][j]))<1e-8);
        const auto capped=dense30::solve<false>(g,{32768,0,lim.until});
        assert(!capped.complete&&!capped.count&&capped.mass.empty());
        const auto shortPoly=constraint30::solve(g,{8192,0,lim.until});
        if(!shortPoly.complete)
            assert(!shortPoly.sum.count&&shortPoly.sum.possible.none()&&shortPoly.mass.empty());
        else {
            assert(!shortPoly.sum.count);
            check(shortPoly,ref);
        }
        check(factor30::solve(g,lim,true,false),ref);
        if(got.w.init.cycles==0){++trees;check(factor30::solve(g,lim,false,true),ref);}
        else{
            ++loops;const auto no=factor30::solve(g,lim,false);assert(!no.complete&&!no.sum.count&&no.mass.empty()&&no.w.reason==2);++loop_stop;
        }
        valid+=got.sum.count>0;nosol+=got.sum.count==0.;cache+=got.w.cache_hits;
        auto z=factor30::solve(g,{lim.cut,0,lim.until},true,true);
        assert(!z.complete&&!z.sum.count&&z.sum.possible.none()&&z.sum.certain.none()&&z.mass.empty());
        ++atomic;
        if(got.w.work>2){
            auto b=factor30::solve(g,{lim.cut,got.w.work/2,lim.until},true,true);
            assert(!b.complete&&b.w.reason==1&&!b.sum.count&&b.mass.empty());
            ++atomic;
        }
    }
    // High-degree factor: closed-form binomial count, no joint enumeration.
    factor30::Graph star;star.v.resize(20);star.c.resize(1);star.c[0].target=10;
    for(int i=0;i<20;++i){
        star.join(i,0);
        factor30::Mask off,on;on.set(0);on.set(1+i);
        star.v[i].atoms={{off,{0},{1.,off,off}},{on,{1},{1.,on,on}}};
    }
    auto mask=constraint30::solve(star,{1,100000,Clock::time_point::max()});
    assert(mask.complete&&mask.sum.count==184756&&mask.sum.possible.count()==21&&mask.sum.certain.count()==1);
    auto got=factor30::solve(star,{1,100000,Clock::time_point::max()},false);
    assert(got.complete&&got.sum.count==184756&&got.sum.possible.count()==21&&got.sum.certain.count()==1);
    for(int i=0;i<20;++i)assert(got.mass[i][0]==92378&&got.mass[i][1]==92378);
    cout<<"dense_and_polynomial_and_variable=1500 trees="<<trees<<" cycles="<<loops<<" feasible="<<valid<<" infeasible="<<nosol
        <<" cache_hits="<<cache<<" forced_atomic_stops="<<atomic<<" forbidden_cycle_stops="<<loop_stop
        <<" star_degree_20_count="<<got.sum.count<<" star_work="<<got.w.work<<'\n';
}
