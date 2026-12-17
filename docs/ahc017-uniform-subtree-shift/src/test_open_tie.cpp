#define AHC017_NO_MAIN
#include "mixed.cpp"
#include <iostream>
static void trial(int variant){
    Roads r;r.n=variant<2?6:3;r.d=2;r.k=10;r.adj.resize(r.n);
    auto e=[&](int a,int b,int w){
        const int id=r.e.size();r.e.push_back({a,b,w});
        r.adj[a].emplace_back(b,id);r.adj[b].emplace_back(a,id);
        return id;
    };
    int closed,opened;
    if(variant<2){
        closed=e(0,1,1);e(0,2,1);e(2,1,2);
        e(1,3,1);e(1,4,2);e(2,4,4);e(3,5,3);
        opened=e(4,5,variant==0?2:1);
    }else{
        closed=e(0,1,variant==2?6:8);
        e(0,2,10);e(1,2,variant==2?10:3);
        opened=e(0,1,1);
    }
    r.m=r.e.size();
    Graph g(r);std::vector<int> x(r.m,-1);
    x[opened]=0;
    Distances work(g,x);
    Tree t;
    assert(work.initialize(t,0,0));
    x[opened]=-1;x[closed]=0;
    ::Patch a,b;UpdateStats p,q;
    shift17::stat={};
    sparse17::ledger_reference(work,t,0,opened,closed,a,p);
    sparse17::ledger_shift(work,t,0,opened,closed,b,q);
    assert(a.connected&&b.connected&&a.sum==b.sum);
    assert(std::equal(a.dist,a.dist+r.n,b.dist)&&std::equal(a.parent,a.parent+r.n,b.parent));
    if(variant==0){assert(a.parent[5]==opened&&a.dist[5]==7);
        assert(shift17::stat.mixed_hit==1&&shift17::stat.seed_open==1);}
    if(variant==1){assert(a.dist[5]==6&&shift17::stat.mixed_open_miss==1&&shift17::stat.mixed_hit==0);}
    if(variant==2){assert(a.dist[1]==1&&a.dist[2]==10&&shift17::stat.negative==1);}
    if(variant==3){assert(a.dist[1]==1&&a.dist[2]==4&&shift17::stat.mixed_hit==0);}
}
int main(){
    for(int j=0;j<4;j++)trial(j);
    std::cout<<"internal opening tie / internal violation / negative shift / reverse violation: exact\n";
}
