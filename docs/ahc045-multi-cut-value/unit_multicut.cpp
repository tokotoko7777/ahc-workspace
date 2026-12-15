#include <bits/stdc++.h>
#include "window_value.hpp"
using namespace std;
using namespace multi_cut045;
struct DSU{
    vector<int> p;
    DSU(int n):p(n){iota(p.begin(),p.end(),0);}
    int root(int x){while(x!=p[x])x=p[x];return x;}
    bool join(int a,int b){a=root(a);b=root(b);if(a==b)return false;p[b]=a;return true;}
};
int main(){
    mt19937 gen(4518181);
    int checks=0,overlaps=0,refuted=0,zero=0;
    for(int trial=0;trial<10001;++trial){
        const bool special=trial==0;
        int n=special?4:3+gen()%18;
        vector<pair<int,int>> xy(n);
        for(auto& [x,y]:xy){x=gen()%39;y=gen()%39;}
        if(special)xy={{0,0},{7,0},{1,0},{5,0}};
        auto dist=[&](int a,int b){
            auto dx=xy[a].first-xy[b].first,dy=xy[a].second-xy[b].second;
            int square=dx*dx+dy*dy,d=0;
            while((d+1)*(d+1)<=square)++d;
            return d;
        };
        vector<int> up(n,-1);
        for(int i=1;i<n;++i)up[i]=special?i-1:gen()%i;
        vector<Edge> tree;
        for(int v=1;v<n;++v)tree.push_back({up[v],v,dist(up[v],v)});
        vector<int> city(n);iota(city.begin(),city.end(),0);
        shuffle(city.begin(),city.end(),gen);
        city.resize(special?4:2+gen()%std::min(n-1,LIM-1));
        sort(city.begin(),city.end());
        Local w;w.l=city.size();
        Matrix d{};
        vector<Edge> complete;
        for(int a=0;a<w.l;++a)for(int b=a+1;b<w.l;++b){
            d[a*LIM+b]=dist(city[a],city[b]);
            complete.push_back({a,b,d[a*LIM+b]});
        }
        vector<int> which;
        for(int i=0;i<(int)tree.size();++i){
            auto e=tree[i];
            int a=lower_bound(city.begin(),city.end(),e.a)-city.begin(),b=lower_bound(city.begin(),city.end(),e.b)-city.begin();
            if(a>=w.l||b>=w.l||city[a]!=e.a||city[b]!=e.b)continue;
            int k=w.k++;which.push_back(i);w.cut[k]={a,b};
            for(int z=0;z<w.l;++z)for(int v=city[z];v>=0;v=up[v])if(v==e.b){w.side[z]|=1U<<k;break;}
        }
        auto got=predict(d,w.l);
        sort(complete.begin(),complete.end());
        DSU small(w.l);vector<Edge> expect;
        for(auto e:complete)if(small.join(e.a,e.b))expect.push_back(e);
        assert(expect.size()+1==city.size());
        for(auto e:expect)assert(got.kept[e.a*LIM+e.b]);
        for(int rep=0;rep<3;++rep){
            const unsigned active=rep?gen()&((1U<<w.k)-1):((1U<<w.k)-1);
            auto benefit=value(w,d,got,active);
            vector<bool> remove(tree.size());
            int baseline=0;
            for(auto e:tree)baseline+=e.w;
            int changed=0;
            for(int k=0;k<w.k;++k)if(active>>k&1U){
               auto[a,b]=w.cut[k]; if(!got.kept[a*LIM+b])remove[which[k]]=true,++changed;
            }
            vector<Edge> movable;
            DSU full(n);int weight=0,edges=0;
            for(int i=0;i<(int)tree.size();++i){
                auto e=tree[i];
                if(remove[i])movable.push_back(e);
                else{assert(full.join(e.a,e.b));weight+=e.w;++edges;}
            }
            for(auto e:expect)movable.push_back({city[e.a],city[e.b],e.w});
            sort(movable.begin(),movable.end());
            for(auto e:movable)if(full.join(e.a,e.b)){weight+=e.w;++edges;}
            assert(edges==n-1&&benefit.joint==baseline-weight&&benefit.refuted==changed);
            if(changed>1){
                ++refuted;overlaps+=benefit.independent!=benefit.joint;
            }
            zero+=benefit.joint==0;
            if(special&&rep==0)assert(benefit.independent==11&&benefit.joint==10);
            ++checks;
        }
    }
    cout<<checks<<" exact full-graph gain checks, "<<refuted<<" multi-refutation tests, "<<overlaps
        <<" independent sum differences, "<<zero<<" zero-gain selections\n";
}
