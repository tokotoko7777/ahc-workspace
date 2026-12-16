#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
struct Arc{int to,w;};
struct Edge{int u,v,w,d;};
struct Radix {
    using Item=pair<uint32_t,int>;
    vector<Item> bag[32];
    uint32_t floor=0;
    int size=0;
    void clear(){floor=0;size=0;for(auto& a:bag)a.clear();}
    void push(uint32_t d,int v){assert(d>=floor);bag[bit_width(d^floor)].emplace_back(d,v);++size;}
    Item pop(){
        if(bag[0].empty()){
            int i=1;while(bag[i].empty())++i;
            auto& from=bag[i];
            uint32_t next=UINT_MAX;
            for(auto [d,_]:from)next=min(next,d);
            floor=next;
            for(auto [d,v]:from)bag[bit_width(d^floor)].emplace_back(d,v);
            from.clear();
        }
        auto a=bag[0].back();bag[0].pop_back();--size;return a;
    }
};
int main(int argc,char** argv){
    if(argc!=3)return 1;
    ifstream in(argv[1]),out(argv[2]);
    int n,m,d,k;
    if(!(in>>n>>m>>d>>k))return 2;
    if(n<1||n>1000||m<1||d<1||d>30||k<1)return 2;
    vector<Edge> es(m);
    vector<int> count(d+1);
    for(auto& [u,v,w,a]:es){
        if(!(in>>u>>v>>w)||!(out>>a)||a<1||a>d||++count[a]>k)return 3;
        --u;--v;
    }
    string extra;if(out>>extra)return 3;
    vector<int> off(n+1),tail(n);
    vector<Arc> adj(2*m);
    Radix heap;
    vector<uint32_t> ds(n);
    int64_t base=0,total=0;
    int disconnected=0;
    constexpr uint32_t INF=1000000000;
    for(int day=0;day<=d;++day){
        fill(off.begin(),off.end(),0);
        for(auto [u,v,w,a]:es)if(a!=day){++off[u+1];++off[v+1];}
        partial_sum(off.begin(),off.end(),off.begin());
        copy_n(off.begin(),n,tail.begin());
        for(auto [u,v,w,a]:es)if(a!=day){adj[tail[u]++]={v,w};adj[tail[v]++]={u,w};}
        int64_t weight=0;
        for(int source=0;source+1<n;++source){
            heap.clear();fill(ds.begin(),ds.end(),INF);
            ds[source]=0;heap.push(0,source);
            while(heap.size){
                const auto [dis,u]=heap.pop();
                if(ds[u]!=dis)continue;
                for(int i=off[u];i<off[u+1];++i){
                    const auto [v,w]=adj[i];
                    if(dis+w<ds[v]){ds[v]=dis+w;heap.push(ds[v],v);}
                }
            }
            if(day&&source==0&&find(ds.begin(),ds.end(),INF)!=ds.end())++disconnected;
            for(int v=source+1;v<n;++v)weight+=ds[v];
        }
        if(day==0)base=weight;
        else{
            total+=weight-base;
#ifdef AHC017_REPORT_DAYS
            cerr<<day<<' '<<weight-base<<'\n';
#endif
        }
    }
    const int64_t den=int64_t(n)*(n-1)/2*d;
    const int64_t q=(int64_t) ((static_cast<__int128>(2000)*total+den)/(2*den));
    cout<<q<<' '<<disconnected<<'\n';
}
