#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#define main regional_bundle__main2
#include "region-bundle.cpp"
#undef main

namespace route_package {
using B=std::array<int,2>;
using Book=std::map<B,long long>;
struct A{int to,id,weight;};
struct Route{
    vector<uint32_t> d;
    vector<int> parent,edge;
    vector<int> closed(int n,int s,int t,const Cost& g,int day)const{
        vector<int> r;int v=t;long long len=0;
        while(v!=s){
            assert(v>=0&&parent[v]>=0&&edge[v]>=0);
            const int e=edge[v];
            if(g.old[e]==day)r.push_back(e);
            len+=g.e[e].w;v=parent[v];
        }
        assert(len==d[t]);
        sort(r.begin(),r.end());r.erase(unique(r.begin(),r.end()),r.end());
        return r;
    }
};
static Route run(const vector<vector<A>>& g,const Cost& m,int s,int day,int budget){
    const int n=m.n;
    Route a{vector<uint32_t>(n*(budget+1),inf),vector<int>(n*(budget+1),-1),vector<int>(n*(budget+1),-1)};
    Radix q;q.push(0,s);a.d[s]=0;
    while(q.num){
        auto [du,v]=q.pop();if(du!=a.d[v])continue;
        int k=v/n,u=v%n;
        for(auto [j,id,w]:g[u]){
            const int b=k+(m.old[id]==day);
            if(b>budget)continue;
            const int x=b*n+j;
            if(du+w<a.d[x]){
                a.d[x]=du+w;a.parent[x]=v;a.edge[x]=id;q.push(du+w,x);
            }
        }
    }
    return a;
}
struct Ledger{
    long long gain=0,divergent=0,cost=0,rows=0,along=0;
    Book old,conditional;
};
static vector<Ledger> generate(Cost& m){
    vector<vector<A>> h(m.n);
    for(int i=0;i<m.m;++i){
        auto [u,v,w]=m.e[i];h[u].push_back({v,i,w});h[v].push_back({u,i,w});
    }
    vector<Ledger> tab(m.days);
    for(int s=0;s<m.n;++s)if(m.root_hit[s]){
        const auto zero=run(h,m,s,-1,0);
        for(int d=0;d<m.days;++d){
            auto r=run(h,m,s,d,2);
            auto& b=tab[d];
            for(int t=0;t<m.n;++t){
                const int one=min(r.d[t],r.d[m.n+t]),both=r.d[2*m.n+t];
                b.cost+=static_cast<long long>(r.d[t])*m.root_hit[s];
                if(one<=both)continue;
                // This exact best path only exists with both marked edges.
                // Give both extractors the same true marginal target gain.
                const auto with=r.closed(m.n,s,2*m.n+t,m,d);
                const auto orig=zero.closed(m.n,s,t,m,d);
                assert(with.size()==2);
                const long long delta=1LL*(one-both)*m.root_hit[s];
                b.gain+=delta;++b.rows;
                b.conditional[{with[0],with[1]}]+=delta;
                if(orig.size()==2){b.old[{orig[0],orig[1]}]+=delta;b.along+=delta;}
                b.divergent+=delta*(orig!=with);
            }
        }
    }
    return tab;
}
template<class Closed> I sample(Cost& m,Closed closed){
    fill(m.offset.begin(),m.offset.end(),0);
    for(int i=0;i<m.m;++i)if(!closed(i)){auto [u,v,w]=m.e[i];++m.offset[u+1];++m.offset[v+1];}
    partial_sum(m.offset.begin(),m.offset.end(),m.offset.begin());
    copy_n(m.offset.begin(),m.n,m.last.begin());
    for(int i=0;i<m.m;++i)if(!closed(i)){
        auto [u,v,w]=m.e[i];m.graph[m.last[u]++]={v,uint32_t(w)};m.graph[m.last[v]++]={u,uint32_t(w)};
    }
    I out=0;bool first=true;
    for(int s=0;s<m.n;++s)if(m.root_hit[s]){
        m.q.clear();fill(m.ds.begin(),m.ds.end(),inf);m.ds[s]=0;m.q.push(0,s);
        while(m.q.num){
            auto [d,u]=m.q.pop();
            if(d!=m.ds[u])continue;
            for(int j=m.offset[u];j<m.offset[u+1];++j){
                auto [v,w]=m.graph[j];
                if(d+w<m.ds[v]){m.ds[v]=d+w;m.q.push(d+w,v);}
            }
        }
        if(first&&find(m.ds.begin(),m.ds.end(),inf)!=m.ds.end())return INF;
        first=false;out+=I(m.root_hit[s])*accumulate(m.ds.begin(),m.ds.end(),0LL);
    }
    return out;
}
B best_pick(const Book& b){
    pair<long long,B> z{-1,{}};
    for(auto [q,d]:b)if(pair{d,q}>z)z={d,q};
    assert(z.first>=0);return z.second;
}
}
int main(int argc,char** argv){
    using namespace route_package;
    if(argc!=4)return 1;
    Cost m;
    if(!m.read(argv[1],argv[2]))return 1;
    m.mark();
    auto table=generate(m);
    vector<int> ids;
    long long potential=0,different=0,along=0,nodes=0;
    for(int d=0;d<m.days;++d){
        auto& v=table[d];if(!v.old.empty()&&!v.conditional.empty())ids.push_back(d);
        potential+=v.gain;different+=v.divergent;along+=v.along;nodes+=v.rows;
    }
    cout<<"INFO "<<nodes<<' '<<potential<<' '<<different<<' '<<along<<' '<<ids.size()<<'\n';
    if(ids.size()<4){write(string(argv[3])+".orig",m.old);write(string(argv[3])+".conditional",m.old);return 0;}
    stable_sort(ids.begin(),ids.end(),[&](int a,int b){return table[a].gain>table[b].gain;});
    ids.resize(4);
    for(int mode=0;mode<2;++mode){
        array<B,4> b;
        vector<int> tag(m.m,-1);
        for(int i=0;i<4;++i){
            const int d=ids[i];b[i]=best_pick(mode?table[d].conditional:table[d].old);
            for(int k:b[i]){assert(tag[k]<0&&m.old[k]==d);tag[k]=i;}
        }
        regional_permutation::Matrix<4> c;
        int disconnected=0;
        for(int i=0;i<4;++i)for(int j=0;j<4;++j){
            const int des=ids[i];
            if(i==j)c[i][j]=table[des].cost;
            else{
                c[i][j]=sample(m,[&](int k){return tag[k]<0?m.old[k]==des:tag[k]==j;});
                disconnected+=c[i][j]==INF;
            }
        }
        const auto turn=regional_permutation::exact<4>(c),step=regional_permutation::local_pair<4>(c,true);
        const auto diag=regional_permutation::cost<4>(c,regional_permutation::identity<4>());
        auto out=m.old;
        for(int i=0;i<4;++i)for(int k:b[turn.p[i]])out[k]=ids[i];
        vector<int> cnt(m.days),expected(m.days);
        for(int i=0;i<m.m;++i){++cnt[out[i]];++expected[m.old[i]];}
        assert(cnt==expected);
        cout<<"ARM "<<mode<<' '<<turn.val-diag<<' '<<step.val-diag<<' '<<disconnected<<' '
            <<regional_permutation::largest_cycle<4>(turn.p);
        for(int i:ids)cout<<' '<<i+1;
        for(int i=0;i<4;++i)cout<<' '<<b[i][0]+1<<' '<<b[i][1]+1;
        cout<<'\n';
        write(string(argv[3])+(mode?".conditional":".orig"),out);
    }
    return 0;
}
