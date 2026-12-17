#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <istream>
#include <limits>
#include <ostream>
#include <string>
#include <vector>

namespace relay72 {
constexpr int inf=1'000'000, height_limit=8;
inline const std::string dirs="UDLR";
inline constexpr std::array<int,4> dy{-1,1,0,0}, dx{0,0,-1,1};
struct Tower {
    std::array<std::uint8_t,8> a{};
    int h=0;
    int top()const{return h?a[h-1]:-1;}
    void add(int c){assert(h<8);a[h++]=static_cast<std::uint8_t>(c);}
    bool operator==(const Tower&b)const{
        return h==b.h&&std::equal(a.begin(),a.begin()+h,b.a.begin());
    }
};
using State=std::vector<Tower>;
struct Jump{int v,k,dir,len;};
using Moves=std::vector<Jump>;
struct Board {
    int n,K,cells;
    std::vector<char> open;
    std::vector<int> nest;
    std::vector<std::array<std::array<int,9>,4>> at;
    State initial;
    Board(int N,int t,const std::vector<std::string>& g):n(N),K(t),cells(N*N),open(cells),nest(cells,-1),at(cells),initial(cells){
        assert(int(g.size())==n);
        for(int i=0;i<n;++i)for(int j=0;j<n;++j){
            assert(int(g[i].size())==n);
            int p=i*n+j;char c=g[i][j];
            open[p]=c!='#';
            if('a'<=c&&c<'a'+K)initial[p].add(c-'a');
            else if('A'<=c&&c<'A'+K)nest[p]=c-'A';
            else assert(c=='#'||c=='.');
        }
        for(int i=0;i<cells;++i)for(int d=0;d<4;++d){
            auto& line=at[i][d];line.fill(-1);
            if(!open[i])continue;
            for(int len=1;len<=8;++len){
                int x=i/n+dy[d]*len,y=i%n+dx[d]*len;
                if(x<0||x>=n||y<0||y>=n||!open[x*n+y])break;
                line[len]=x*n+y;
            }
        }
    }
    int dst(Jump a) const {return at[a.v][a.dir][a.len];}
};
inline Board readBoard(std::istream& in){
    int n,k;in>>n>>k;assert(in&&n>0&&k>0);
    std::vector<std::string> g(n);
    for(auto& s:g)in>>s;
    return Board(n,k,g);
}
inline Moves readMoves(const Board& b,std::istream&in){
    Moves m;int x,y,k,l;char d;
    while(in>>x>>y>>k>>d>>l){
        assert(0<=x&&x<b.n&&0<=y&&y<b.n&&dirs.find(d)<4);
        m.push_back({x*b.n+y,k,int(dirs.find(d)),l});
    }
    assert(in.eof());
    return m;
}
inline void write(const Board& b,const Moves& a,std::ostream& f){
    for(auto m:a)f<<m.v/b.n<<' '<<m.v%b.n<<' '<<m.k<<' '<<dirs[m.dir]<<' '<<m.len<<'\n';
}
inline void trim(Tower& s,int color){while(s.h&&s.top()==color)--s.h;}
inline bool jump(const Board& b,State& a,Jump m){
    if(m.v<0||m.v>=b.cells||m.dir<0||m.dir>=4||m.k<0||m.k>=a[m.v].h||m.len<1||m.len>m.k+1)return false;
    const int q=b.dst(m);
    if(q<0||a[q].h+a[m.v].h-m.k>8)return false;
    for(int i=a[m.v].h-1;i>=m.k;--i)a[q].add(a[m.v].a[i]);
    a[m.v].h=m.k;
    trim(a[m.v],b.nest[m.v]);trim(a[q],b.nest[q]);
    return true;
}
inline bool replay(const Board& b,State& s,const Moves& a){
    for(auto m:a)if(!jump(b,s,m))return false;
    return true;
}
inline int remaining(const State&s){int a=0;for(auto& x:s)a+=x.h;return a;}
struct Run{int l,r,v,w,amount;};
inline std::vector<State> snapshots(const Board&b,const State&start,const Moves&m){
    std::vector<State> out{start};out.reserve(m.size()+1);
    for(auto x:m){
        auto q=out.back();
        assert(jump(b,q,x));out.push_back(std::move(q));
    }
    return out;
}
inline std::vector<Run> service_runs(const Board&b,const Moves&m,const std::vector<State>& c){
    std::vector<Run> out;
    for(int i=0,r=0;i<int(m.size());i=r){
        const auto first=m[i];int count=c[i][first.v].h-first.k;
        r=i+1;
        while(r<int(m.size())){
            int dst=b.dst(m[r-1]);
            // Once part of the packet is returned, a subsequent move is
            // not in this exact fixed-load service, even if its size matches
            // by picking up a stationary slime underneath.
            if(c[r][dst].h!=c[r-1][dst].h+count)break;
            if(m[r].v!=dst||c[r][dst].h-m[r].k!=count)break;
            ++r;
        }
        if(r-i>=3)out.push_back({i,r,first.v,b.dst(m[r-1]),count});
    }
    return out;
}
struct Route{
    int len=inf;Moves path;
    bool found()const{return len!=inf;}
};
struct Query{Route any,boost;};
struct Work{long long graph=0,states=0,edges=0;};
struct Boost{int pos=-1,old_h=0,avoid=-1;};
inline Query packet(const Board& b,const State& start,const State&goal,int from,int to,int count,Boost boost,Work& work){
    ++work.graph;
    Query out;
    if(from==boost.avoid||to==boost.avoid||count<1||start[from].h<count)return out;
    if(start==goal){out.any={0,{}};if(boost.pos<0)return out;}
    int support=start[from].h-count;
    Tower load;for(int i=support;i<start[from].h;++i)load.add(start[from].a[i]);
    State base=start;base[from].h=support;trim(base[from],b.nest[from]);
    for(int i=0;i<b.cells;++i)if(i!=to&&base[i]!=goal[i])return out;
    std::array<bool,2> match{};
    for(int ori=0;ori<2;++ori)if(base[to].h+count<=8){
        Tower land=base[to];
        for(int i=0;i<count;++i)land.add(load.a[ori?(count-1-i):i]);
        trim(land,b.nest[to]);
        match[ori]=land==goal[to];
    }
    if(!match[0]&&!match[1])return out;
    const int first=4*b.cells;
    std::vector<int> prev(first+1,-2),depth(first+1,0),q;
    std::vector<Jump> way(first+1);
    prev[first]=-1;q.push_back(first);
    for(size_t h=0;h<q.size();++h){
        const int v=q[h],p=v==first?from:v/4,ori=v==first?0:((v>>1)&1),used=v==first?0:(v&1);
        const int k=v==first?support:base[p].h;
        ++work.states;
        for(int d=0;d<4;++d)for(int len=1;len<=k+1;++len){
            const int u=b.at[p][d][len];
            if(u<0)break;
            ++work.edges;
            if(u==boost.avoid||base[u].h+count>8)continue;
            const auto nori=ori^1;
            const int nxt=used||(p==boost.pos&&len==boost.old_h+2);
            const Jump op{p,k,d,len};
            if(u==to&&match[nori]){
                Route* r=nullptr;
                bool both=false;
                if(!out.any.found()){r=&out.any;both=nxt;}
                else if(nxt&&!out.boost.found())r=&out.boost;
                if(r){
                    r->len=depth[v]+1;r->path.push_back(op);
                    for(int z=v;z!=first;z=prev[z])r->path.push_back(way[z]);
                    std::reverse(r->path.begin(),r->path.end());
                    if(both)out.boost=*r;
                    if(boost.pos<0||out.boost.found())return out;
                }
            }
            // An intermediate nest cannot consume even one packet member.
            if(b.nest[u]==load.a[nori?0:count-1])continue;
            const int z=4*u+2*nori+nxt;
            if(prev[z]!=-2)continue;
            prev[z]=v;way[z]=op;depth[z]=depth[v]+1;q.push_back(z);
        }
    }
    return out;
}
}

using namespace std;
using namespace relay72;

using Tri=array<Run,3>;
struct Anchor{int donor,station,dir,dist,h;};
struct Episode{int l,r,help,cost;optional<Anchor> anchor;array<Route,3> route;};
struct Trace{int l,r,begin,end,donor=-1,station=-1,help=0;};
struct Replacement{
    Moves m;vector<Trace> phase,jobs;int l=0,r=0,gain=0;
};
inline int window_length(const Tri& x){return x[2].r-x[0].l;}
inline int pure_legs(const Tri& x){int z=0;for(auto r:x)z+=r.r-r.l;return z;}
bool apply_offset(State& s,const State& original,const Anchor&a){
    if(s[a.donor]!=original[a.donor]||s[a.station]!=original[a.station])return false;
    auto& d=s[a.donor];auto&t=s[a.station];
    if(d.h<=0||t.h!=a.h)return false;
    t.add(d.top());--d.h;return true;
}
bool apply_steps(const Board& b,State&s,const Moves& p,int del=-1){
    for(auto a:p){
        if(a.v==del||b.dst(a)==del||!jump(b,s,a))return false;
    }
    return true;
}
vector<int> distances(const Board&b,int start){
    vector<int> q{start},d(b.cells,inf/3);d[start]=0;
    for(size_t i=0;i<q.size();++i){
        int u=q[i];for(auto& x:b.at[u])if(x[1]>=0&&d[x[1]]==inf/3){
            d[x[1]]=d[u]+1;q.push_back(x[1]);
        }
    }
    return d;
}
vector<Tri> windows(const Board& b,const vector<Run>& runs){
    vector<Tri> z;
    for(int j=0;j+2<int(runs.size());++j){
        Tri q{runs[j],runs[j+1],runs[j+2]};
        if(window_length(q)<=46)z.push_back(q);
    }
    auto rank=[&](const Tri& q){
        int box=0;
        for(int i=0;i<3;++i)for(int j=0;j<i;++j)
            box+=abs(q[i].v/b.n-q[j].v/b.n)+abs(q[i].v%b.n-q[j].v%b.n);
        return tuple{2*pure_legs(q)-box,-window_length(q),-q[0].l};
    };
    sort(z.begin(),z.end(),[&](const auto&a,const auto&d){return rank(a)>rank(d);});
    vector<Tri> res;
    for(auto a:z){
        if(any_of(res.begin(),res.end(),[&](const auto& d){
            const int inter=min(a[2].r,d[2].r)-max(a[0].l,d[0].l);
            return inter*2>min(window_length(a),window_length(d));
        }))continue;
        res.push_back(a);if(res.size()==8)break;
    }
    return res;
}
struct Stats{
    Work work;
    int potential=0,offered=0,valid=0,episodes[4]={},improved[4]={},certified=0;
};
vector<Anchor> anchors(const Board& b,const Moves&m,const vector<State>& s,const Tri&t,Stats& stats){
    const auto& x=s[t[0].l];
    vector<char> donor_stable(b.cells,1),relay_stable(b.cells,1);
    for(int j=t[0].l;j<t[2].r;++j)
        donor_stable[m[j].v]=donor_stable[b.dst(m[j])]=0;
    for(int i=1;i<3;++i)for(int j=t[i-1].r;j<t[i].l;++j)
        relay_stable[m[j].v]=relay_stable[b.dst(m[j])]=0;
    for(auto g:t)relay_stable[g.v]=relay_stable[g.w]=0;
    // The donor is untouched by every old move. The relay may be visited
    // inside a replaced service, but must be identical at each boundary.
    for(int v=0;v<b.cells;++v)for(auto g:t)
        if(s[g.l][v]!=x[v]||s[g.r][v]!=x[v])relay_stable[v]=0;
    auto f=array{distances(b,t[0].v),distances(b,t[1].v),distances(b,t[2].v)};
    auto q=array{distances(b,t[0].w),distances(b,t[1].w),distances(b,t[2].w)};
    struct Scored{int rank[2];Anchor a;};vector<Scored> choices;
    for(int p=0;p<b.cells;++p){
        int h=x[p].h;
        if(!relay_stable[p]||b.nest[p]>=0||h<1||h>2)continue;
        int sd[3]={inf,inf,inf};
        for(int dir=0;dir<4;++dir){
            const int u=b.at[p][dir][h+2];if(u<0)continue;
            for(int i=0;i<3;++i)
                sd[i]=min(sd[i],f[i][p]+1+q[i][u]);
        }
        if(sd[0]==inf)continue;
        // This estimate only orders offers. It is neither a shortest packet
        // length nor a discard proof. Geometry is identical across arms.
        const int sum=sd[0]+sd[1]+sd[2],worst=max({sd[0],sd[1],sd[2]});
        for(int d=0;d<4;++d)for(int len=1;len<=h+1;++len){
            int donor=b.at[p][d][len];
            if(donor<0)break;
            if(!donor_stable[donor]||b.nest[donor]>=0||x[donor].h<len)continue;
            choices.push_back({{sum,worst},{donor,p,d^1,len,h}});
        }
    }
    stats.potential+=choices.size();
    sort(choices.begin(),choices.end(),[](auto x,auto y){
        return tie(x.rank[0],x.rank[1],x.a.dist,x.a.station,x.a.donor)<tie(y.rank[0],y.rank[1],y.a.dist,y.a.station,y.a.donor);
    });
    vector<Anchor> z;
    for(const auto&a:choices){
        int same=count_if(z.begin(),z.end(),[&](auto v){return v.station==a.a.station;});
        if(same>=2)continue;
        z.push_back(a.a);if(z.size()==12)break;
    }
    stats.offered+=z.size();
    return z;
}
struct Config {bool ready=false;array<Query,3> alt;array<Route,3> old_geometry;};
Config build_routes(const Board&b,const vector<State>& old,const Tri&t,
                    const Anchor&a,const array<Route,3>& orig,Stats& stats){
    Config out;auto before=old[t[0].l],verified=before;
    const Jump setup{a.donor,before[a.donor].h-1,a.dir,a.dist};
    const Jump restore{a.station,a.h,a.dir^1,a.dist};
    if(!jump(b,verified,setup))return out;
    auto pretend=before;
    if(!apply_offset(pretend,before,a)||pretend!=verified)return out;
    if(!jump(b,verified,restore)||verified!=before)return out;
    for(int i=0;i<3;++i){
        auto e=old[t[i].l],f=old[t[i].r];
        if(!apply_offset(e,before,a)||!apply_offset(f,before,a))return out;
        const auto z=packet(b,e,f,t[i].v,t[i].w,t[i].amount,{a.station,a.h,a.donor},stats.work);
        out.alt[i]=z;
        if(z.any.found()){
            auto independent=e;
            assert(apply_steps(b,independent,z.any.path,a.donor)&&independent==f);
        }
        if(z.boost.found()){
            auto independent=e;
            assert(apply_steps(b,independent,z.boost.path,a.donor)&&independent==f);
        }
        auto path=orig[i].path;
        bool ok=true;
        for(auto& x:path){
            x.k=e[x.v].h-t[i].amount;
            if(x.v==a.donor||b.dst(x)==a.donor||!jump(b,e,x)){ok=false;break;}
        }
        if(ok&&e==f)out.old_geometry[i]={int(path.size()),std::move(path)};
    }
    ++stats.valid;out.ready=true;
    return out;
}
optional<Episode> get_episode(const Config& c,int l,int r,int mask,
                                const Anchor&a,const array<Route,3>& orig){
    Episode z{l,r,mask,2,a,{}};
    const bool true_three=mask==7;
    for(int i=l;i<=r;++i){
        if(mask>>i&1){
            const auto path=true_three?c.alt[i].boost:c.alt[i].any;
            if(!path.found()||(true_three&&path.len>=orig[i].len))return nullopt;
            z.route[i]=path;z.cost+=path.len;
        }else{
            if(!c.old_geometry[i].found())return nullopt;
            z.route[i]=c.old_geometry[i];z.cost+=c.old_geometry[i].len;
        }
    }
    return z;
}
struct Study{
    array<int,4> cost{};
    array<vector<Episode>,4> plan;
};
Study study(const Board& b,const Moves& original,const vector<State>&s,const Tri&t,Stats& stats){
    array<Route,3> plain;
    vector<Episode> opts;
    for(int i=0;i<3;++i){
        plain[i]=packet(b,s[t[i].l],s[t[i].r],t[i].v,t[i].w,t[i].amount,{},stats.work).any;
        assert(plain[i].found()&&plain[i].len<=t[i].r-t[i].l);
        auto test=s[t[i].l];
        assert(apply_steps(b,test,plain[i].path)&&test==s[t[i].r]);
        Episode h{i,i,0,plain[i].len,nullopt,{}};h.route[i]=plain[i];
        opts.push_back(std::move(h));
    }
    for(const auto& a:anchors(b,original,s,t,stats)){
        const auto z=build_routes(b,s,t,a,plain,stats);
        if(!z.ready)continue;
        for(int l=0;l<3;++l)for(int r=l;r<3;++r){
            const int mask=(1<<l)|(1<<r);
            if(auto e=get_episode(z,l,r,mask,a,plain)){
                ++stats.episodes[popcount(unsigned(mask))];opts.push_back(std::move(*e));
            }
        }
        if(auto e=get_episode(z,0,2,7,a,plain)){
            ++stats.episodes[3];++stats.certified;opts.push_back(std::move(*e));
        }
    }
    Study out;
    for(int cap=0;cap<=3;++cap){
        array<int,4> dp{0,inf,inf,inf},prev{-1,-1,-1,-1},which{-1,-1,-1,-1};
        for(int i=0;i<3;++i)for(int j=0;j<int(opts.size());++j){
            const auto& e=opts[j];
            if(e.l!=i||popcount(unsigned(e.help))>cap)continue;
            const int h=e.r+1,price=dp[i]+e.cost;
            if(price<dp[h]){dp[h]=price;prev[h]=i;which[h]=j;}
        }
        assert(dp[3]<inf);out.cost[cap]=dp[3];
        for(int i=3;i;){out.plan[cap].push_back(opts[which[i]]);i=prev[i];}
        reverse(out.plan[cap].begin(),out.plan[cap].end());
        stats.improved[cap]+=dp[3]<pure_legs(t);
        if(cap)assert(out.cost[cap]<=out.cost[cap-1]);
    }
    return out;
}
Replacement compose(const Board& b,const Moves&m,const vector<State>& old,const Tri&t,const vector<Episode>& plan){
    Replacement out;out.l=t[0].l;out.r=t[2].r;
    State q=old[out.l];int cursor=out.l;
    auto add=[&](Jump x){assert(jump(b,q,x));out.m.push_back(x);};
    auto add_range=[&](int p,int r){for(int k=p;k<r;++k)add(m[k]);};
    for(const auto&e:plan){
        add_range(cursor,t[e.l].l);
        const Anchor* a=e.anchor?&*e.anchor:nullptr;
        const auto base=q;
        const int os=t[e.l].l,oe=t[e.r].r,bs=out.m.size();
        const int donor=a?a->donor:-1,station=a?a->station:-1;
        assert(q==old[os]);
        if(a)add({donor,q[donor].h-1,a->dir,a->dist});
        for(int i=e.l;i<=e.r;++i){
            if(i>e.l)add_range(t[i-1].r,t[i].l);
            const int begin=out.m.size();
            auto e0=old[t[i].l],e1=old[t[i].r];
            if(a){assert(apply_offset(e0,base,*a));assert(apply_offset(e1,base,*a));}
            assert(q==e0);
            for(auto x:e.route[i].path)add(x);
            assert(q==e1);
            out.jobs.push_back({t[i].l,t[i].r,begin,int(out.m.size()),donor,station,int(e.help>>i&1)});
        }
        if(a)add({station,a->h,a->dir^1,a->dist});
        assert(q==old[oe]);cursor=oe;
        out.phase.push_back({os,oe,bs,int(out.m.size()),donor,station,e.help});
    }
    assert(cursor==out.r&&q==old[out.r]);
    out.gain=out.r-out.l-int(out.m.size());
    return out;
}
Moves replace(const Moves& m,const Replacement& w){
    if(w.gain<=0)return m;
    Moves out(m.begin(),m.begin()+w.l);
    out.insert(out.end(),w.m.begin(),w.m.end());
    out.insert(out.end(),m.begin()+w.r,m.end());
    return out;
}
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=4)return 2;
    ifstream in(argv[1]),data(argv[2]);auto b=readBoard(in);auto m=readMoves(b,data);
    auto started=clock();auto old=snapshots(b,b.initial,m);assert(!remaining(old.back()));
    auto runs=service_runs(b,m,old);auto scope=windows(b,runs);Stats stats;
    array<Replacement,4> best;
    for(const auto&t:scope){
        auto out=study(b,m,old,t,stats);
        for(int cap=0;cap<=3;++cap)if(pure_legs(t)-out.cost[cap]>best[cap].gain){
            auto repl=compose(b,m,old,t,out.plan[cap]);
            assert(repl.gain==pure_legs(t)-out.cost[cap]);best[cap]=std::move(repl);
        }
    }
    cout<<"INFO "<<m.size()<<' '<<runs.size()<<' '<<scope.size()<<' '<<stats.potential<<' '<<stats.offered
        <<' '<<stats.valid<<' '<<stats.certified<<' '<<stats.work.graph<<' '<<stats.work.states<<' '<<stats.work.edges
        <<' '<<(clock()-started)*1000000LL/CLOCKS_PER_SEC<<'\n';
    for(int a=0;a<=3;++a){
        const auto &z=best[a];
        auto next=replace(m,z);auto verify=b.initial;
        assert(replay(b,verify,next)&&verify==old.back());
        ofstream out(string(argv[3])+"."+to_string(a));
        write(b,next,out);
        fprintf(stdout,"ARM %d %d %zu %d %d %d %d %zu %zu\n",a,z.gain,next.size(),stats.episodes[a],stats.improved[a],
                z.l,z.r,z.phase.size(),z.jobs.size());
        for(auto x:z.phase)cout<<"E "<<a<<' '<<x.l<<' '<<x.r<<' '<<x.begin+z.l<<' '<<x.end+z.l<<' '
            <<x.donor<<' '<<x.station<<' '<<x.help<<'\n';
        for(auto x:z.jobs)cout<<"R "<<a<<' '<<x.l<<' '<<x.r<<' '<<x.begin+z.l<<' '<<x.end+z.l<<' '
            <<x.donor<<' '<<x.station<<' '<<x.help<<'\n';
    }
    return 0;
}
