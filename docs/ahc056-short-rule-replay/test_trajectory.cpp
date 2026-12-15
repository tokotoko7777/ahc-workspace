#define main ahc056_entry_point
#ifdef UNIT_BRIDGE
#include "bridge.cpp"
#else
#include "candidate.cpp"
#endif
#undef main
int main(){
    mt19937_64 r(5656127);
    int tests=0;
    uint64_t hash=0xcbf29ce484222325ULL;
    auto add=[&](int x){hash=(hash^x)*1099511628211ULL;};
    double seconds=0;
    int64_t last_writes=0,bound=0,reused=0;
    for(int z=0;z<560;++z){
        Problem p;p.n=3+r()%6;
        const int n=p.n,nn=n*n;
        p.k=4+r()%min(14,nn-3);
        p.adj.resize(nn);
        auto edge=[&](int a,int b){
            if(find(p.adj[a].begin(),p.adj[a].end(),b)==p.adj[a].end()){
                p.adj[a].push_back(b);p.adj[b].push_back(a);
            }
        };
        // Connected snake plus random geometrically valid chords.
        int last=-1;
        for(int y=0;y<n;++y)for(int j=0;j<n;++j){
            int x=y%2?n-1-j:j,c=y*n+x;
            if(last>=0)edge(c,last);
            last=c;
        }
        for(int y=0;y<n;++y)for(int x=0;x<n;++x){
            if(y+1<n&&r()%3==0)edge(y*n+x,(y+1)*n+x);
            if(x+1<n&&r()%3==0)edge(y*n+x,y*n+x+1);
        }
        auto ids=views::iota(0,nn);
        vector<int> stops(ids.begin(),ids.end());
        shuffle(stops.begin(),stops.end(),r);
        p.stops.assign(stops.begin(),stops.begin()+p.k);
        for(int i=1;i<p.k;++i){
            auto walk=graph_bfs(p.adj,p.stops[i-1]).path_to(p.stops[i]);
            for(int j=0;j+1<int(walk.size());++j){
                int d=walk[j+1]-walk[j];p.positions.push_back(walk[j]);
                p.dirs.push_back(d==-n?0:d==n?1:d==-1?2:3);
            }
        }
        p.t=p.positions.size()+p.positions.size()/4;
        WildCompile wc(p.t);
        for(int rep=0;rep<10;++rep){
            int q=2+r()%min(14,p.t-1);
            int style=rep%2?2:4;
            auto start=Clock::now();
            auto a=wc.compile(p,q,style);
            seconds+=chrono::duration<double>(Clock::now()-start).count();
            vector<int> pos,dirs;
            exercised(p,a,false,&pos,&dirs);
            vector<int> zp,zd;
            for(int i=0;i<(int)dirs.size();++i)if(dirs[i]!=4)zp.push_back(pos[i]),zd.push_back(dirs[i]);
            assert(zp==p.positions&&zd==p.dirs&&int(pos.size())<=p.t);
            add(a.C);add(a.Q);add(a.rules.size());
            for(int c:a.initial)add(c);
            for(auto x:a.rules){add(x.c);add(x.q);add(x.a);add(x.s);add(x.d);}
            ++tests;
        }
        last_writes+=wc.unobserved;
        bound+=wc.bound;
        reused+=wc.reused;
    }
    cout<<"programs="<<tests<<" last_writes="<<last_writes<<" later_binding="<<bound
        <<" reused_rows="<<reused<<" hash="<<hash<<" seconds="<<seconds<<'\n';
}
