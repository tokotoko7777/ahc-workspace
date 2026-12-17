#pragma GCC optimize("O3")
#include "../library/replace_induced_tree.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
#include <tuple>
using namespace std;
using namespace ahc_forest;
static vector<int> components(int n,const vector<edge>& E){
    vector<vector<int>> g(n);vector<int> id(n,-1);
    for(auto [x,y]:E){g[x].push_back(y);g[y].push_back(x);}
    int groups=0;
    for(int r=0;r<n;++r)if(id[r]<0){
        vector<int> q{r};id[r]=r;++groups;
        for(size_t i=0;i<q.size();++i)for(int y:g[q[i]])if(id[y]<0)id[y]=r,q.push_back(y);
    }
    assert(int(E.size())+groups==n);return id;
}
static bool connected(int n,const vector<edge>& E,const vector<int>& vs){
    auto present=[&](int x){return find(vs.begin(),vs.end(),x)!=vs.end();};
    vector<edge> sub;for(auto [x,y]:E)if(present(x)&&present(y))sub.emplace_back(x,y);
    auto id=components(n,sub);
    for(int x:vs)if(id[x]!=id[vs.front()])return false;
    return true;
}
static void test(){
    mt19937 g(404512);
    int yes=0,no=0;
    for(int it=0;it<2400;++it){
        int n=4+g()%37;
        vector<edge> E;
        for(int i=1;i<n;++i)if(g()%7)E.emplace_back(g()%i,i);
        auto cmp=components(n,E);
        for(int j=0;j<12;++j){
            int k=2+g()%min(n-1,10);vector<int> v{int(g()%n)};
            if(j%2==0){
                while(int(v.size())<k){
                    vector<int> f;
                    for(auto [x,y]:E){
                        bool a=find(v.begin(),v.end(),x)!=v.end();
                        bool b=find(v.begin(),v.end(),y)!=v.end();
                        if(a!=b)f.push_back(a?y:x);
                    }
                    if(f.empty())break;
                    v.push_back(f[g()%f.size()]);
                }
            }else{
                v.resize(n);iota(v.begin(),v.end(),0);shuffle(v.begin(),v.end(),g);v.resize(k);
            }
            shuffle(v.begin(),v.end(),g);
            vector<edge> fresh;
            for(int i=1;i<(int)v.size();++i)fresh.emplace_back(v[g()%i],v[i]);
            bool ok=connected(n,E,v);auto before=E;
            auto bad=[&](vector<int> vs,vector<edge> bad_tree){
                assert(!replace_induced_tree(n,E,vs,bad_tree)&&E==before);++no;
            };
            if(!fresh.empty()){
                auto u=v;u[1]=u[0];bad(u,fresh);u=v;u[1]=n;bad(u,fresh);
                auto z=fresh;z[0].first=-1;bad(v,z);z=fresh;z[0].first=z[0].second;bad(v,z);
                z=fresh;z.pop_back();bad(v,z);
                if(fresh.size()>1){z=fresh;z[1]=z[0];bad(v,z);}
            }
            assert(replace_induced_tree(n,E,v,fresh)==ok);
            if(!ok){assert(E==before);++no;continue;}
            assert(components(n,E)==cmp);
            for(size_t i=0;i<E.size();++i)if(before[i]!=E[i])
                assert(find(v.begin(),v.end(),before[i].first)!=v.end()&&find(v.begin(),v.end(),before[i].second)!=v.end());
            ++yes;
        }
    }
    cerr<<"Random transactions: "<<yes<<" legal, "<<no<<" rejections without mutation.\n";
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    test();
    int n,m,nw,inputs=0,changes=0,positive=0;long long saving=0;
    while(cin>>n>>m>>nw){
        ++inputs;vector<edge> pos(n),E(m);
        for(auto& [x,y]:pos)cin>>x>>y;
        for(auto& [x,y]:E)cin>>x>>y;
        auto cmp=components(n,E);
        auto score=[&](){
            int s=0;
            for(auto [x,y]:E){
                int dx=pos[x].first-pos[y].first,dy=pos[x].second-pos[y].second;
                s+=int(sqrt(double(dx*dx+dy*dy)));
            }
            return s;
        };
        int prev=score();
        while(nw--){
            int k,w; cin>>k>>w;
            vector<int> ids(k);for(int& x:ids)cin>>x;
            vector<edge> fresh(k-1);
            for(auto& [x,y]:fresh)cin>>x>>y;
            assert(cin&&replace_induced_tree(n,E,ids,fresh));
            assert(components(n,E)==cmp);
            int now=score();assert(w>=0&&prev-now==w);prev=now;
            saving+=w;++changes;positive+=w>0;
        }
    }
    if(inputs)cout<<"Offline counterfactual: "<<inputs<<" forests, "<<changes<<" local trees, "<<positive<<" improvements, "<<saving<<" slack. No extra official queries executed.\n";
}
