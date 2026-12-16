#define AHC017_NO_MAIN 1
#include "engine-parent-ledger.cpp"
int main(){
    std::mt19937 rng(9223818);
    int checks=0,connected=0,skips=0,trees=0;
    for(int p=0;p<800;++p){
        Roads r; r.n=13+rng()%38;r.d=5;r.k=1000;r.adj.resize(r.n);
        std::vector<int> labels;
        auto add=[&](int a,int b,int w,int d){
            int id=r.e.size();r.e.push_back({a,b,w});labels.push_back(d);
            r.adj[a].emplace_back(b,id);r.adj[b].emplace_back(a,id);
        };
        for(int i=0;i+1<r.n;++i)add(i,i+1,5+rng()%37,r.d-1);
        for(int i=0;i<r.n*2;++i){
            const int u=rng()%r.n;
            int v=rng()%(r.n-1);v+=v>=u;
            add(u,v,3+rng()%80,rng()%r.d);
        }
        r.m=r.e.size();Graph g(r);Distances hold(g,labels);
        const int day=rng()%(r.d-1),root=rng()%r.n;
        Tree base;assert(hold.initialize(base,root,day));
        for(int q=0;q<60;++q){
            int open=rng()%r.m,close=rng()%r.m;
            if(labels[open]!=day)open=-1;
            if(labels[close]==day||open==close)close=-1;
            if(open<0&&close<0)continue;
            int a=open>=0?labels[open]:-1,b=close>=0?labels[close]:-1;
            if(open>=0)labels[open]=r.d-1;
            if(close>=0)labels[close]=day;
            ::Patch x;parent17::Patch y;UpdateStats old,newer;
            sparse17::ledger(hold,base,day,open,close,x,old);
            parent17::ledger(hold,base,day,open,close,y,newer);
            assert(x.changed==y.changed&&x.connected==y.connected&&x.sum==y.sum);
            if(x.changed){
                for(int j=0;j<g.n;++j){
                    assert(x.dist[j]==y.dist[j]);
                    const bool touched=(y.changed_bits[j/64]>>(j%64))&1u;
                    assert(x.parent[j]==(touched?y.parent[j]:base.parent[j]));
                }
            }
            if(x.connected){
                Tree base1=base,base2=base;
                hold.commit(base1,x);
                parent17::commit(hold,base2,y,1);
                assert(std::equal(base1.dist,base1.dist+g.n,base2.dist));
                assert(std::equal(base1.parent,base1.parent+g.n,base2.parent));
                assert(std::equal(base1.tin,base1.tin+g.n,base2.tin));
                assert(std::equal(base1.tout,base1.tout+g.n,base2.tout));
                assert(std::equal(base1.order,base1.order+g.n,base2.order));
                ++connected;trees+=x.changed;
            }
            if(open>=0)labels[open]=a;
            if(close>=0)labels[close]=b;
            ++checks;skips+=!x.changed;
        }
    }
    std::cout<<checks<<" patch/parent comparisons, "<<connected<<" valid, "<<trees<<" committed parent tours, "<<skips<<" unchanged\n";
}
