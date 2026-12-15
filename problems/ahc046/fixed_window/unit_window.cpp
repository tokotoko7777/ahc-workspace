#pragma GCC optimize("O3")
#include "window_core.hpp"
#include <numeric>
#include <random>
#include <iostream>

using namespace std;
using namespace frozen_window;

int slow_adjacent(int x,int d,int size) {
    int r=x/H,c=x%H;
    static constexpr int dy[4]={-1,1,0,0};
    static constexpr int dx[4]={0,0,-1,1};
    r+=dy[d];c+=dx[d];
    return 0<=r&&r<size&&0<=c&&c<size?r*H+c:BAD;
}
array<int,V> slow_dist(const Rows& wall,int src,bool backwards) {
    vector<vector<int>> arcs(V);
    for(int p=0;p<V;++p) if(!blocked(wall,p)) for(int d=0;d<4;++d) {
        int q=slow_adjacent(p,d,H);
        if(q==BAD||blocked(wall,q))continue;
        if(backwards) arcs[q].push_back(p);else arcs[p].push_back(q);
        for(;;) {
            int a=slow_adjacent(q,d,H);
            if(a==BAD||blocked(wall,a))break;
            q=a;
        }
        if(backwards) arcs[q].push_back(p);else arcs[p].push_back(q);
    }
    array<int,V> dist;
    dist.fill(FAR);dist[src]=0;
    vector<int> q={src};
    for(size_t i=0;i<q.size();++i) for(int v:arcs[q[i]]) if(dist[v]==FAR) {
        dist[v]=dist[q[i]]+1;q.push_back(v);
    }
    return dist;
}
int brute(const Rows& orig,const vector<int>& changes,const vector<int>& goals,int s) {
    int k=changes.size(),M=goals.size(),cnt=s*s,mask=(1<<k)-1;
    array<int,V+1> change;
    change.fill(-1);
    for(int i=0;i<k;++i)change[changes[i]]=i;
    auto code=[&](int i,int z,int p) {return (i*M+z)*cnt+(p/H)*s+p%H;};
    vector<int> dist((1<<k)*M*cnt,FAR);
    const int from=code(0,0,goals[0]),to=code(mask,M-1,goals.back());
    dist[from]=0;
    vector<int> q={from};
    for(size_t f=0;f<q.size();++f) {
        int x=q[f],m=x/cnt/M,g=x/cnt%M,p=(x%cnt/s)*H+x%cnt%s;
        if(x==to)return dist[x];
        auto insert=[&](int a,int b,int c) {
            int key=code(a,b,c);
            if(dist[key]==FAR) {dist[key]=dist[x]+1;q.push_back(key);}
        };
        auto valid=[&](int p) {
            if(p==BAD)return false;
            bool exist=blocked(orig,p);
            if(change[p]>=0)exist^=(m>>change[p]&1)!=0;
            return !exist;
        };
        for(int d=0;d<4;++d) {
            int v=slow_adjacent(p,d,s);
            if(v<BAD&&change[v]>=0&&(m>>change[v]&1)==0)insert(m|(1<<change[v]),g,p);
            if(!valid(v))continue;
            auto move=[&](int w){insert(m,g+(g+1<M&&goals[g+1]==w),w);};
            move(v);
            while(valid(slow_adjacent(v,d,s))) v=slow_adjacent(v,d,s);
            move(v);
        }
    }
    return FAR;
}
int main() {
    mt19937 rng(46062026);
    uint64_t compared=0,exact_pos=0;
    constexpr int tests1=1050,tests2=1200,s=6;
    for(int tr=0;tr<tests1;++tr) {
        Rows wall{};
        for(int x=0;x<V;++x) if(rng()%6==0)flip(wall,x);
        Grid g;g.reset(wall);
        for(int k=0;k<4;++k) {
            int v=rng()%V;flip(wall,v);g.toggle(v);
            Grid full;full.reset(wall);
            assert(g.edge==full.edge);
        }
        int t=rng()%V;
        while(blocked(wall,t))t=rng()%V;
        const auto d=g.to(t);
        auto rays=slow_dist(wall,t,true);
        for(int i=0;i<V;++i) {assert(d[i]==rays[i]);++compared;}
        for(int k=0;k<5;++k) {
            int from=rng()%V;
            if(blocked(wall,from))continue;
            auto one=g.from(from);
            assert(one.dist[t]==d[from]);
            if(d[from]<FAR)assert(one.trace(t)==g.toward(from,t,d));
        }
    }
    Window active;
    Counts stats;
    for(int tr=0;tr<tests2;++tr) {
        Rows orig{},dest{};
        for(int r=0;r<H;++r) for(int c=0;c<H;++c)
            if(r>=s||c>=s)flip(orig,r*H+c);
        vector<int> inter;
        for(int r=0;r<s;++r) for(int c=0;c<s;++c)inter.push_back(r*H+c);
        shuffle(inter.begin(),inter.end(),rng);
        const int charge=1+rng()%4,d=tr%5;
        vector<int> goal(inter.begin(),inter.begin()+charge+1);
        vector<int> change(inter.begin()+charge+1,inter.begin()+charge+1+d);
        for(int i=charge+1;i<int(inter.size());++i)if(rng()%7==0)flip(orig,inter[i]);
        dest=orig;
        for(int k:change) flip(dest,k);
        const int want=brute(orig,change,goal,s);
        const auto fast=active.solve(goal,0,charge,orig,dest,170,Clock::time_point::max(),220000,stats);
        if(want>=FAR){assert(!fast);continue;}
        ++exact_pos;
        assert(fast && int(fast->size())==want);
        Rows replay=orig;
        int p=goal[0],t=1;
        for(auto [op,dir]:*fast) {
            int next=slow_adjacent(p,dir,s);
            if(op=='A') {
                assert(next!=BAD&&find(change.begin(),change.end(),next)!=change.end());
                flip(replay,next);continue;
            }
            assert(next!=BAD&&!blocked(replay,next));p=next;
            if(op=='S') for(;;) {
                next=slow_adjacent(p,dir,s);
                if(next==BAD||blocked(replay,next))break;
                p=next;
            }
            if(t<int(goal.size())&&p==goal[t])++t;
        }
        assert(t==int(goal.size())&&p==goal.back()&&replay==dest);
    }
    cout<<"corridors="<<tests1<<" vertices="<<compared<<" windows="<<tests2
        <<" solved="<<exact_pos<<" independent_shortest_exact; nodes="<<stats.expanded<<'\n';
}
