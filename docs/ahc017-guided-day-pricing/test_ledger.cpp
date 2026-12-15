#define AHC017_NO_MAIN
#include "ledger.cpp"
#include <chrono>
#include <fstream>
int main(int argc,char**argv){
    using namespace std;
    constexpr int WIDTH=20;
    int calls=0,changes=0,commits=0,diffs=0,failed=0;
    I64 times[3]{};
    for(int f=1;f<argc;++f){
        ifstream src(argv[f]);auto* old=cin.rdbuf(src.rdbuf());Roads r;
        assert(r.read());cin.rdbuf(old);
        Graph g(r);
        SparseGroupConflicts conflicts(r.m);
        for(const auto& adj:r.adj)
          for(int i=0;i<int(adj.size());++i)for(int j=i+1;j<int(adj.size());++j)
            conflicts.add(adj[i].second,adj[j].second,10+50/(int(adj.size())-1));
        auto [x,connected]=archived_warm(r,conflicts);assert(connected);
        vector<Tree> a(r.d),b(r.d);Distances sys(g,x);
        int source=(f*2143)%r.n;
        for(int day=0;day<r.d;++day){
            assert(sys.initialize(a[day],source,day));b[day]=a[day];
        }
        SearchRng rng{0x8297a115fe6e24baULL^(f+0u)};
        vector<int> count(r.d);for(int d:x)++count[d];
        UpdateStats sa,sb,sc;
        ::Patch pa[2],pc[2];sparse17::Patch pb[2];
        for(int i=0;i<10000;++i){
            auto p=propose(x,count,r,rng);if(p.da==p.db)continue;
            int date[2]{p.da,p.db},open[2]{p.a,p.swap?p.b:-1},close[2]{p.swap?p.b:-1,p.a};
            apply_move(x,p);
            bool good=true;
            for(int j=0;j<2;++j){
                const int day=date[j];
                for(int k=0;k<3;++k){
                    const int arm=(i+j+k)%3;auto start=SearchClock::now();
                    if(arm==0)sys.update(a[day],day,open[j],close[j],pa[j],sa);
                    else if(arm==1)sparse17::run_patch(sys,b[day],day,open[j],close[j],pb[j],sb);
                    else sparse17::ledger(sys,a[day],day,open[j],close[j],pc[j],sc);
                    times[arm]+=chrono::duration_cast<chrono::nanoseconds>(SearchClock::now()-start).count();
                }
                ++calls;
                assert(pa[j].connected==pc[j].connected&&pa[j].sum==pc[j].sum&&pa[j].changed==pc[j].changed);
                assert(pa[j].connected==pb[j].ok&&pa[j].sum==pb[j].sum&&pa[j].changed==pb[j].active);
                good&=pa[j].connected;failed+=!pa[j].connected;
                changes+=pa[j].changed;diffs+=pb[j].count;
                for(int v=0;v<r.n;++v){
                    int dist=pa[j].changed?pa[j].dist[v]:a[day].dist[v];
                    int sparse=pb[j].active?pb[j].get(v):b[day].dist[v];
                    int p0=pa[j].changed?pa[j].parent[v]:a[day].parent[v];
                    int p1=pb[j].active?pb[j].parent(v):b[day].parent[v];
                    assert(dist==sparse&&p0==p1);
                    if(pa[j].changed){assert(pc[j].dist[v]==dist&&pc[j].parent[v]==p0);}
                }
            }
            if(good&&rng.next()%WIDTH==0){
                ++commits;
                change_load(count,p);
                for(int j=0;j<2;++j){
                    sys.commit(a[date[j]],pa[j]);
                    sparse17::accept(b[date[j]],pb[j],g);
                    const Tree& x0=a[date[j]],&x1=b[date[j]];
                    assert(equal(x0.tin,x0.tin+r.n,x1.tin));
                    assert(equal(x0.tout,x0.tout+r.n,x1.tout));
                }
            }else undo_move(x,p);
        }
        assert(sa.calls==sb.calls&&sa.skips==sb.skips&&sa.subtrees==sb.subtrees&&sa.invalid==sb.invalid&&sa.pops==sb.pops);
    }
    assert(calls>1000);
    cout<<"Actual frozen warm graphs, identical distance and parent for "<<calls<<" patches, "<<changes<<" nontrivial, "
        <<failed<<" disconnected, "<<commits<<" commits, "<<diffs<<" touched entries in total.\n"
        <<"Fixed work: dense "<<times[0]/1e6<<"ms, sparse "<<times[1]/1e6<<"ms, delta ledger "<<times[2]/1e6<<"ms.\n";
}
