#define main solver056_entry
#ifdef KERNEL_DIRECT
#include "direct.cpp"
#elif defined(KERNEL_BRIDGE)
#include "bridge.cpp"
#elif defined(KERNEL_PROBE)
#include "probe.cpp"
#else
#include "wildcard.cpp"
#endif
#undef main
#ifndef KERNEL_STYLE
#define KERNEL_STYLE 2
#endif
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Problem p;p.read();
    vector<vector<int>> distance;
    for(int i=1;i<p.k;++i)distance.push_back(graph_bfs(p.adj,p.stops[i]).distance);
    int len=p.positions.size();
    vector<int> seen(p.n*p.n,0),prev(p.n*p.n,-1);
    const int qmax=min(62,4+int(1.7*sqrt(double(len))));
    WildCompile kernel(p.t);
    Program best;best.C=INT_MAX/4;
    int64_t elapsed=0;
    int retouches=0,short_return=0,corners=0,reversals=0,last=-1;
    for(int i=0;i<len;++i){
        int v=p.positions[i];
        ++seen[v];retouches+=prev[v]>=0;
        short_return+=prev[v]>=0&&i-prev[v]<=5;
        prev[v]=i;
        int d=p.dirs[i];if(i){corners+=d!=last;reversals+=(d^1)==last;}last=d;
    }
    int64_t sum=0;
    for(int route=-1;route<4;++route){
        if(route>=0)p.reroute(distance,564741+route,true);
        for(int q=3;q<=qmax;++q){
            auto a=Clock::now();
            auto out=kernel.compile(p,q,KERNEL_STYLE);
            elapsed+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-a).count();
            vector<int> pos,d;
            const auto h=exercised(p,out,false,&pos,&d);
            assert(h.length<=p.t);
            int j=0;
            for(int i=0;i<(int)d.size();++i)if(d[i]!=4){
                assert(pos[i]==p.positions[j]&&d[i]==p.dirs[j]);++j;
            }
            assert(j==len);
            sum+=out.cost();
            if(out.cost()<best.cost())best=move(out);
        }
    }
    p.print(best);
    cerr<<"FIX "<<kernel.attempts<<' '<<elapsed<<' '<<sum<<' '<<kernel.entries<<' '<<kernel.unobserved<<' '<<kernel.reused<<' '<<kernel.bound
        <<' '<<len<<' '<<retouches<<' '<<short_return<<' '<<corners<<' '<<reversals;
#if defined(KERNEL_PROBE) || defined(KERNEL_DIRECT)
    cerr<<' '<<kernel.checks<<' '<<kernel.nodes<<' '<<kernel.rescue;
#endif
#ifdef KERNEL_BRIDGE
    cerr<<' '<<kernel.wait_used<<' '<<kernel.wait_reuse;
#endif
    cerr<<'\n';
}
