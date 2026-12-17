#define AHC017_NO_MAIN
#include "shift.cpp"
#include <iostream>
int main(){
    Roads r;r.n=6;r.d=2;r.k=8;r.adj.resize(r.n);
    auto add=[&](int a,int b,int w){
        const int e=r.e.size();r.e.push_back({a,b,w});
        r.adj[a].emplace_back(b,e);r.adj[b].emplace_back(a,e);
        return e;
    };
    const int upper=add(0,1,1);
    add(0,2,1);add(2,1,2);
    const int below=add(1,3,1);
    add(1,3,2);add(1,4,3);
    const int early=add(3,5,3),prior=add(4,5,2);
    r.m=r.e.size();
    Graph g(r);std::vector<int> x(r.m,-1);
    Distances work(g,x);
    Tree t;
    assert(work.initialize(t,0,0));
    assert(t.parent[5]==early);
    ::Patch old,a,b;UpdateStats one,ref,speed;
    x[below]=0;
    sparse17::ledger_reference(work,t,0,-1,below,old,one);
    assert(old.connected&&old.parent[5]==prior);
    work.commit(t,old);
    assert(t.parent[5]==prior&&t.dist[5]==6);
    x[upper]=0;
    sparse17::ledger_reference(work,t,0,-1,upper,a,ref);
    sparse17::ledger_shift(work,t,0,-1,upper,b,speed);
    assert(a.connected&&b.connected&&a.sum==b.sum);
    assert(a.parent[5]==early&&b.parent[5]==early&&b.dist[5]==8);
    assert(std::equal(a.parent,a.parent+r.n,b.parent));
    assert(shift17::stat.tight_alts==1&&shift17::stat.hit==1&&speed.pops==0);
    std::cout<<"tie replaces prior parent and agrees with the stock heap\n";
}
