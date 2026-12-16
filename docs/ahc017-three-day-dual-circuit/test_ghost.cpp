#define AHC017_NO_MAIN
#include "ghost-only.cpp"
using namespace std;
int main(){
    int checked=0,commits=0,rejects=0;
    SearchRng rng{0x0214aa7dbfab2e72ULL};
    for(int i=0;i<180;++i){
        Roads r;
        r.n=24+i%12;r.d=6;r.k=18;r.adj.resize(r.n);
        vector<pair<int,int>> xy(r.n);
        vector<int> day;
        for(int u=0;u<r.n;++u){
            xy[u]={int(rng.next()%1001),int(rng.next()%1001)};
            for(int v=u+1;v<r.n;++v){
                if(v!=u+1&&!(v==r.n-1&&u==0)&&rng.next()%7!=0)continue;
                r.e.push_back({u,v,1+int(rng.next()%500)});day.push_back(rng.next()%r.d);
            }
        }
        r.m=r.e.size();
        const Graph g(r);Distances sys(g,day),full(g,day);
        auto start=SearchClock::now();
        Sites train;
        for(int s=0;s<5;++s){train.add(s);train.weight[s]=1+s;}
        ghost17::Gate ghost(g,sys);
        if(!ghost.initialize(xy,train,start+chrono::seconds(2)))continue;
        for(int it=0;it<64;++it){
            int a=rng.next()%g.m,b=rng.next()%g.m,p=day[a],q=day[b];
            if(p==q)continue;
            swap(day[a],day[b]);
            const auto& roots=ghost.roots;
            int date[2]{p,q},opens[2]{a,b},closes[2]{b,a};
            I64 score=0,primary=int(rng.next()%1501)-1100;
            bool legal=true;
            for(int d:date)for(int s=0;s<roots.count;++s){
                Tree t;legal&=full.initialize(t,roots.source[s],d);
                if(legal)score+=I64(roots.weight[s])*(t.sum-ghost.state[d*roots.count+s].sum);
            }
            const bool got=ghost.favorable(date,opens,closes,primary);
            assert(got==(legal&&score+primary<0));++checked;
            if(got){
                ghost.accept(date);++commits;
                for(int d:date)for(int s=0;s<roots.count;++s){
                    Tree t;assert(full.initialize(t,roots.source[s],d));
                    auto& old=ghost.state[d*roots.count+s];assert(t.sum==old.sum);
                    for(int u=0;u<g.n;++u)assert(t.dist[u]==old.dist[u]);
                }
            }else{
                ++rejects;swap(day[a],day[b]);
            }
        }
    }
    assert(checked>=3000&&commits>=100&&rejects>=200);
    cout<<checked<<" held-root transaction decisions; "<<commits<<" checked commits and "<<rejects<<" rollbacks\n";
}
