#pragma once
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
struct Boost{int pos=-1,old_h=0,avoid=-1,forbidIntermediate=-1;};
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
            if(u==boost.avoid||(u==boost.forbidIntermediate&&u!=to)||base[u].h+count>8)continue;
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
