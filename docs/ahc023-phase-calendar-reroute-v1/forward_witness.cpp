#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
using namespace std;
constexpr int V=400,T=100;
struct Job {int s,d;};
struct Task {int id,v,p;};
struct Grid {
    int n,t,h,w,r;
    vector<array<uint16_t,4>> adj;
    vector<uint8_t> deg;
    vector<Job> jobs;
    bool read(){
        int row;if(!(cin>>t>>h>>w>>row))return false;
        n=h*w;r=row*w;
        if(n>V||t>T||t<1||n<1||row<0||row>=h)return false;
        adj.resize(n);deg.resize(n);
        auto add=[&](int a,int b){adj[a][deg[a]++]=b;adj[b][deg[b]++]=a;};
        for(int y=0;y<h-1;++y){string s;cin>>s;for(int x=0;x<w;++x)if(s[x]=='0')add(y*w+x,(y+1)*w+x);}
        for(int y=0;y<h;++y)if(w>=2){string s;cin>>s;for(int x=0;x<w-1;++x)if(s[x]=='0')add(y*w+x,y*w+x+1);}
        int k;cin>>k;jobs.resize(k);for(auto &j:jobs)cin>>j.s>>j.d;return true;
    }
};
struct Plan {vector<Task> tasks;int score=0;long long unreachable=0,avail=0,plant=0,inventoryMiss=0,reservationMiss=0,skipped=0,early=0,capped=0,witnessBfs=0;};
struct Config {int cover,gap,rent,delayCost;};
Plan solve(const Grid& g,Config c) {
    const int h=g.t,n=g.n,r=g.r;
    // Taking the least compatible S is exact for a prechosen multiset of
    // planting slots at any fixed D, when the slots are exposed in P order.
    array<array<vector<int>,T+1>,T+1> pool;
    for(int j=(int)g.jobs.size()-1;j>=0;--j){auto [s,d]=g.jobs[j];pool[d][s].push_back(j);}
    int boundary[V]{},layer[V],visited[V],path[V],prev[V],rank[V],epoch=0;
    int assigned[V]{}, idle[V]{}, cap[V], descendants[V], active[T+1]{};
    int queue[V];
    Plan p;p.tasks.reserve(g.jobs.size());
    auto flood=[&](int latest){
        int len=1;queue[0]=r;visited[r]=++epoch;prev[r]=-1;layer[r]=0;
        for(int z=0;z<len;++z){
            const int u=queue[z];
            for(int k=0;k<g.deg[u];++k){
                const int v=g.adj[u][k];
                if(visited[v]!=epoch&&boundary[v]<=latest)
                    visited[v]=epoch,prev[v]=u,layer[v]=layer[u]+1,queue[len++]=v;
            }
        }
        return len;
    };
    for(int d=1;d<=h;++d){
        fill_n(cap,n,h);
        // At each prior terminal's harvest date guarantee a shared, already
        // reachable path. An insertion ending no later than the earliest
        // witness through its cell cannot invalidate this invariant.
        for(int e=d;e<=h;++e)if(active[e]){
            ++p.witnessBfs;
            const int len=flood(e);
            for(int i=0;i<len;++i) path[queue[i]]=(boundary[queue[i]]==e);
            int due=0;
            for(int i=len-1;i>0;--i){
                const int v=queue[i];
                due+=boundary[v]==e;
                if(path[v]) {path[prev[v]]=1;cap[v]=min(cap[v],e);}
            }
            if(due!=active[e]) std::abort();
        }
        const int len=flood(d-1);
        p.avail+=len-1;
        for(int i=0;i<n;++i)if(boundary[i]<d&&visited[i]!=epoch)++p.unreachable;
        fill_n(idle,n,0);
        fill_n(descendants,n,0);
        fill_n(assigned,n,-1);
        if(c.cover){
            // Minimum-shortest-layer-leaf skeleton, biased toward paths
            // reserved by an old terminal, so we share capacity costs.
            for(int i=1;i<len;++i)prev[queue[i]]=-2;
            for(int k=1;k<len;){
                int e=k+1;while(e<len&&layer[queue[e]]==layer[queue[k]])++e;
                int left=e-k;
                while(left){
                    int best=-1,gain=-1;
                    for(int j=k;j<e;++j){
                        int v=queue[j];if(prev[v]!=-2)continue;
                        for(int z=0;z<g.deg[v];++z){
                            const int u=g.adj[v][z];
                            if(visited[u]!=epoch||layer[u]+1!=layer[v])continue;
                            int cnt=0;
                            for(int u0=0;u0<g.deg[u];++u0){
                                int x=g.adj[u][u0];cnt+=visited[x]==epoch&&layer[x]==layer[v]&&prev[x]==-2;
                            }
                            int val=150*cnt+(c.cover==2 ? h-cap[u]:cap[u]-h);
                            if(val>gain)best=u,gain=val;
                        }
                    }
                    if(best<0)std::abort();
                    for(int i=0;i<g.deg[best];++i){
                        int v=g.adj[best][i];
                        if(visited[v]==epoch&&layer[v]==layer[best]+1&&prev[v]==-2)prev[v]=best,--left;
                    }
                }
                k=e;
            }
        }
        int first[T+1];fill_n(first,h+1,-1);
        auto refill=[&](int e,int start){for(int s=start;s<=min(e-1,d+c.gap);++s)if(!pool[e][s].empty())return s;return -1;};
        for(int e=d+1;e<=h;++e)first[e]=refill(e,d);
        const auto hadAny=[&](){for(int e=d+1;e<=h;++e)if(first[e]>=0)return true;return false;};
        // First choose the descendants' real crop ends; their min end date
        // limits this cell. A low cap cannot be bypassed along this tree.
        // Occupying the parent should not isolate currently vacant land for
        // a long time if there were short crops available.
        for(int i=len-1;i>0;--i){
            const int v=queue[i], u=prev[v];
            int best=0,bestE=-1;
            for(int e=d+1;e<=cap[v];++e)if(first[e]>=0){
                const int s=first[e];
                const int q=100*(e-s+1)-c.delayCost*(s-d)-c.rent*min(5,idle[v])*(e-d);
                if(q>best||(q==best&&e<bestE))best=q,bestE=e;
            }
            if(bestE>=0){
                const int s=first[bestE], j=pool[bestE][s].back();
                pool[bestE][s].pop_back();first[bestE]=refill(bestE,s);
                p.tasks.push_back({j,v,d});p.score+=bestE-s+1;
                ++p.plant;p.early+=s>d;
                cap[v]=min(cap[v],bestE);
                assigned[v]=bestE;idle[v]=0;
            }else{
                bool feasible=false;for(int e=d+1;e<=cap[v];++e)if(first[e]>=0)feasible=true;
                if(feasible)++p.skipped;
                else if(hadAny())++p.reservationMiss;
                else ++p.inventoryMiss;
                idle[v]++;
            }
            cap[u]=min(cap[u],cap[v]);idle[u]+=idle[v];descendants[u]+=descendants[v]+1;
        }
        for(int i=1;i<len;++i){const int v=queue[i];if(assigned[v]>=0){
            boundary[v]=assigned[v];active[assigned[v]]++;
        }}
        active[d]=0;
    }
    return p;
}
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Grid g;if(!g.read())return 1;
    int mode=argc>1?stoi(argv[1]):0;
    constexpr Config modes[]={{0,0,0,0},{2,0,0,0},{2,1,13,100},{2,2,19,110},{2,0,17,0}};
    if(mode<0||mode>=int(size(modes)))return 2;
    Plan p=solve(g,modes[mode]);
    cerr<<"forward mode="<<mode<<" area="<<p.score<<" unreachable="<<p.unreachable
        <<" avail="<<p.avail<<" plant="<<p.plant<<" inventory_miss="<<p.inventoryMiss
        <<" cap_miss="<<p.reservationMiss<<" skip="<<p.skipped<<" early="<<p.early
        <<" bfs="<<p.witnessBfs<<"\n";
    cout<<p.tasks.size()<<"\n";
    for(auto [id,v,d]:p.tasks)cout<<id+1<<" "<<v/g.w<<" "<<v%g.w<<" "<<d<<"\n";
}
