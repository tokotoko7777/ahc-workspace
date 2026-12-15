#define AHC052_EDIT_LIBRARY_ONLY
#include "final_solver.cpp"
#include <iomanip>
#include <numeric>
#include <random>

static Problem simple(int n,std::mt19937_64* rnd=nullptr) {
    Problem p;
    p.n=n;p.m=Robots;p.k=Keys;p.grid.resize(n*n);p.token.resize(n*n);
    for(int v=0;v<n*n;++v)p.grid[v].fill(v);
    for(int r=0;r<n;++r)for(int c=0;c<n;++c){
        int u=r*n+c;
        if(c+1<n&&(!rnd||(*rnd)()%4)){p.grid[u][3]=u+1;p.grid[u+1][2]=u;}
        if(r+1<n&&(!rnd||(*rnd)()%4)){p.grid[u][1]=u+n;p.grid[u+n][0]=u;}
    }
    for(int r=0;r<Robots;++r)p.start[r]=r;
    return p;
}
static std::vector<int> brute(const Problem& p,const Solution& s){
    auto cur=p.start;
    std::vector<int> seen(p.n*p.n);
    for(int v:cur)++seen[v];
    for(int k:s.route)for(int r=0;r<Robots;++r){
        int a=s.keys[k][r],v=cur[r];
        if(a<4)v=p.grid[v][a];
        ++seen[cur[r]=v];
    }
    return seen;
}
static Solution apply(Solution s,const trace_edit::Edit& e){
    s.route.erase(s.route.begin()+e.at,s.route.begin()+e.at+e.erase);
    s.route.insert(s.route.begin()+e.at,e.add,e.add+e.insert);
    return s;
}
static void smoke(){
    auto p=simple(6);
    Solution q{{},{}};
    for(auto& v:q.keys)v.fill(3);
    q.keys[1].fill(2);
    q.route.assign(25,0);q.route[0]=1;
    trace_edit::Trace t(p,q);trace_edit::Meter m;
    trace_edit::Edit remove{0,1,0,{}};
    auto after=brute(p,apply(q,remove));
    assert(t.assess(remove,m)==std::count(after.begin(),after.end(),0));
    assert(m.shortsteps<m.fullsuffix/2);
    std::cout<<"rejoin_fixture suffix_replayed="<<m.shortsteps<<" of "<<m.fullsuffix<<"\n";
}
int main(){
    smoke();
    std::mt19937_64 r(5130440332179532ULL);
    int edits=0,commits=0,touch=0;
    trace_edit::Meter tally;
    for(int trial=0;trial<420;++trial){
        auto model=simple(4+r()%5,&r);
        Solution initial;
        for(auto& key:initial.keys)for(int& a:key)a=r()%5;
        initial.route.resize(22+r()%91);
        for(int& k:initial.route)k=r()%Keys;
        trace_edit::Trace trace(model,initial);
        for(int i=0;i<88;++i){
            trace_edit::Edit e;
            e.at=r()%(trace.length+1);
            e.erase=std::min<int>(r()%5,trace.length-e.at);
            e.insert=r()%6;
            for(int j=0;j<e.insert;++j)e.add[j]=r()%Keys;
            Solution shape=initial;shape.route=trace.route;
            auto d=brute(model,apply(shape,e));
            const int value=trace.assess(e,tally);
            assert(value==std::count(d.begin(),d.end(),0)&&value==trace.complete_assess(e));
            for(int v=0;v<int(d.size());++v){
                int a=trace.count[v]+(trace.mark[v]==trace.epoch?trace.delta[v]:0);
                assert(a==d[v]);
            }
            ++edits;
            if(r()%6==0){
                trace.commit(e,value);++commits;
                assert(trace.num_missing==value);
                for(int v=0;v<int(d.size());++v){
                    assert(trace.count[v]==d[v]);
                    int it=trace.head[v],freq=0;
                    while(it>=0){
                        int R=it/trace_edit::Stride,T=it%trace_edit::Stride;
                        assert(trace.trace[R][T]==v);
                        ++freq;it=trace.link[R][T];
                    }
                    assert(freq==d[v]);
                }
            }
        }
    }
    std::cout<<"fixtures=420 predictions="<<edits<<" commits="<<commits
             <<" replayed_suffix="<<tally.shortsteps<<" compared_full_suffix="<<tally.fullsuffix<<"\n";
}
