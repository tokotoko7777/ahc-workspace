#pragma GCC optimize("O3")
#include "reverse_trips.hpp"
#include <iostream>
#include <random>
#include <set>

using namespace reverse_trips;
using namespace std;
struct Town {
    array<pair<int,int>,12> xy;
    array<int,12> weight{},dur{};
    array<array<int,12>,12> distance{};
    int home(int a)const {return xy[a].first+xy[a].second;}
    void init(int n){
        for(int i=0;i<n;++i)for(int j=0;j<n;++j)
            distance[i][j]=abs(xy[i].first-xy[j].first)+abs(xy[i].second-xy[j].second);
    }
};

bool validate(const Town& g,const Trip& q) {
    vector<int> damage(q.size());
    for(size_t i=1;i<=q.size();++i) {
        const int walk=(i==q.size()?g.home(q.back()):g.distance[q[i-1]][q[i]]);
        for(int t=0;t<walk;++t) {
            int mass=0;
            for(int j=i-1;j>=0;--j){damage[j]+=mass;mass+=g.weight[q[j]];}
        }
    }
    for(int i=0;i<int(q.size());++i)if(damage[i]>=g.dur[q[i]])return false;
    return true;
}

struct Brute {
    const Town& g;
    int n;
    vector<int> exact;
    uint64_t checks=0;
    Brute(const Town& a,int sz):g(a),n(sz),exact(1<<n,INF){exact[0]=0;}
    Trip elems;
    vector<int> life;

    void back(int mask,int len) {
        if(mask) {
            const int v=elems.back();
            int live=0;
            bool safe=true;
            for(int i=int(elems.size())-1;i>=0;--i) {
                if(life[i]<=g.home(v)*live)safe=false;
                live+=g.weight[elems[i]];
            }
            if(safe)exact[mask]=min(exact[mask],len+g.home(v));
        }
        for(int u=0;u<n;++u)if((mask>>u&1)==0) {
            ++checks;
            const int go=mask?g.distance[elems.back()][u]:g.home(u);
            auto was=life;
            // Replay every carried box for every step; no reverse aggregation.
            bool safe=true;
            for(int j=0;j<go;++j) {
                int load=0;
                for(int i=int(elems.size())-1;i>=0;--i) {
                    life[i]-=load;
                    safe&=(life[i]>0);
                    load+=g.weight[elems[i]];
                }
                if(!safe)break;
            }
            if(safe) {
                life.push_back(g.dur[u]);elems.push_back(u);
                back(mask|(1<<u),len+go);elems.pop_back();
            }
            life.swap(was);
        }
    }
    int min_partition()const {
        int best=INF;
        vector<int> parts;
        auto dfs=[&](auto&& self,int i)->void {
            if(i==n) {
                int sum=0;for(int v:parts)sum+=exact[v];
                best=min(best,sum);return;
            }
            for(size_t p=0;p<parts.size();++p) {
                parts[p]|=1<<i;self(self,i+1);parts[p]^=1<<i;
            }
            parts.push_back(1<<i);self(self,i+1);parts.pop_back();
        };
        dfs(dfs,0);return best;
    }
};

int main() {
    {
        // Identical initial-order anchor, but the longer suffix exposes the
        // heavy box for only one step instead of eleven.
        Town g;
        g.xy[0]={3,0};g.xy[1]={1,0};g.xy[2]={0,5};g.xy[3]={0,1};
        g.weight[0]=5;g.weight[1]=100;g.weight[2]=1;g.weight[3]=3;
        g.dur[0]=1300;g.dur[1]=1000;g.dur[2]=1000;g.dur[3]=200;
        g.init(4);
        assert(steps(g,Trip{0,1,2})==16&&steps(g,Trip{0,2,1})==18);
        assert(!validate(g,Trip{3,0,1,2})&&validate(g,Trip{3,0,2,1}));
        vector<Label> q;
        assert(Exact::insert(q,{1170,13,0}));
        assert(Exact::insert(q,{182,15,0}));
        assert(q.size()==2&&!Exact::insert(q,{1800,17,0}));
    }
    {
        Town g;
        g.xy[0]={0,2};g.xy[1]={2,0};g.weight[0]=g.weight[1]=5;
        g.dur[0]=g.dur[1]=10;
        g.init(2);
        Exact solver;Stats s;
        auto p=solver.run(g,{0,1},true,Clock::time_point::max(),s);
        assert(p&&p->moves==8&&p->groups.size()==2);
    }
    mt19937 rng(49062026);
    constexpr int tests=420;
    uint64_t combinations=0,paths=0;
    Stats s;
    Exact solver;
    for(int tr=0;tr<tests;++tr) {
        const int n=3+rng()%6;
        Town g;
        set<int> used;
        Trip g_all;
        for(int i=0;i<n;++i) {
            int id=1+rng()%98;
            while(!used.insert(id).second)id=1+rng()%98;
            g.xy[i]={id/10,id%10};
            g.weight[i]=1+rng()%1000;
            g.dur[i]=g.weight[i]*(10+rng()%21);
            g_all.push_back(i);
        }
        g.init(n);
        Brute initial(g,n);initial.back(0,0);
        vector<int> every;
        const auto out=solver.run(g,g_all,true,Clock::time_point::max(),s,800000,&every);
        assert(out&&every==initial.exact&&out->moves==initial.min_partition());
        vector<int> all;
        for(const auto& q:out->groups) {
            assert(validate(g,q));
            all.insert(all.end(),q.begin(),q.end());
        }
        sort(all.begin(),all.end());
        assert(all==g_all&&steps(g,out->groups)==out->moves);
        combinations+=every.size()-1;paths+=initial.checks;
    }
    cout<<"boxes cases="<<tests<<" subset exact="<<combinations<<" literal proposals="<<paths
        <<" labels="<<s.labels<<" pruned="<<s.pruned<<" partitions="<<s.partition_work<<'\n';
}
