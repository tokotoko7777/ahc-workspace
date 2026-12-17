#pragma GCC optimize("O3")
#define main initial_tributaries_program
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

using namespace std;
using namespace relay72;
constexpr int slots=24;
struct Cluster {
    int color=-1,home=-1,point=-1;
    int rank=INT_MIN;
    array<vector<int>,2> branch;
    vector<int> arena;
};
using Mat=vector<vector<int>>;
Mat distance_floor(const Board& b){
    Mat dd(b.cells,vector<int>(b.cells,inf));
    for(int s=0;s<b.cells;++s)if(b.open[s]){
        vector<int> q{s};auto&d=dd[s];d[s]=0;
        for(size_t h=0;h<q.size();++h){
            int p=q[h];for(auto& ray:b.at[p])if(ray[1]>=0&&d[ray[1]]==inf){
                d[ray[1]]=d[p]+1;q.push_back(ray[1]);
            }
        }
    }
    return dd;
}
bool belongs(const Cluster& c,int v){
    for(const auto& w:c.branch)if(find(w.begin(),w.end(),v)!=w.end())return true;
    return false;
}
vector<int> all_sites(const Cluster& c){
    auto q=c.branch[0];q.insert(q.end(),c.branch[1].begin(),c.branch[1].end());sort(q.begin(),q.end());return q;
}
void alternate_points(const Board&b,const Mat&dd,Cluster& best){
    if(best.color<0)return;
    const int n=best.branch[0].size()+best.branch[1].size();
    auto site=all_sites(best);
    vector<tuple<int,int,int>> cand;
    for(int p=0;p<b.cells;++p)if(b.open[p]&&b.nest[p]<0&&b.initial[p].h+n<=8&&!belongs(best,p)){
        if(dd[best.point][p]>4||dd[p][best.home]<2)continue;
        int cost=0;for(int v:site)cost+=dd[v][p]+dd[p][best.home]-dd[v][best.home];
        cand.emplace_back(cost,dd[best.point][p],p);
    }
    sort(cand.begin(),cand.end());best.arena.push_back(best.point);
    for(auto [a,z,p]:cand)if(p!=best.point){
        best.arena.push_back(p);if(best.arena.size()==12)break;
    }
}
Cluster choose(const Board& b,const Mat&dd){
    vector<vector<int>> sources(b.K);vector<int> home(b.K,-1);
    for(int p=0;p<b.cells;++p){
        if(b.nest[p]>=0)home[b.nest[p]]=p;
        if(b.initial[p].h)sources[b.initial[p].top()].push_back(p);
    }
    Cluster best;
    for(int p=0;p<b.cells;++p)if(b.open[p]&&b.nest[p]<0){
        for(int c=0;c<b.K;++c)if(home[c]>=0&&sources[c].size()>=6&&dd[p][home[c]]>=4&&dd[p][home[c]]<inf){
            const int end=home[c],tail=dd[p][end];
            array<vector<tuple<int,int,int>>,4> sites;
            for(int v:sources[c])if(v!=p&&dd[p][v]>=2&&dd[v][end]>=tail){
                const int detour=dd[p][v]+tail-dd[v][end];
                int first=-1;
                for(int d=0;d<4;++d){
                    const int q=b.at[p][d][1];
                    if(q>=0&&dd[q][v]==dd[p][v]-1){first=d;break;}
                }
                if(first>=0)sites[first].emplace_back(4*detour+dd[p][v],dd[p][v],v);
            }
            for(auto& s:sites)sort(s.begin(),s.end());
            for(int a=0;a<4;++a)for(int z=a+1;z<4;++z){
                if(sites[a].size()<3||sites[z].size()<3)continue;
                int A=min(4,int(sites[a].size())),Z=min(4,int(sites[z].size()));
                if(A+Z+b.initial[p].h>8){
                    if(A==4 && (Z!=4 || sites[a][3]>sites[z][3]))--A;
                    else --Z;
                }
                const int nn=A+Z;
                assert(A>=3&&Z>=3&&nn+b.initial[p].h<=8);
                int det=0,route=0;
                Cluster v{c,end,p,0,{},{}};
                for(int side=0;side<2;++side)for(int i=0;i<(side?Z:A);++i){
                    auto [cost,dist,x]=sites[side?z:a][i];
                    route+=dist;det+=(cost-dist)/4;
                    v.branch[side].push_back(x);
                }
                v.rank=5*tail+2*(nn-6)-(2*det+route)/nn;
                if(tie(v.rank,v.branch,v.point)>tie(best.rank,best.branch,best.point))best=std::move(v);
            }
        }
    }
    alternate_points(b,dd,best);
    return best;
}
using Order=vector<int>;
using Options=vector<pair<int,Order>>;
Options orders(const Mat&dd,Order q,int target){
    Options out;sort(q.begin(),q.end());
    do{
        int v=dd[q.back()][target];
        for(int i=1;i<int(q.size());++i)v+=dd[q[i-1]][q[i]];
        out.emplace_back(v,q);
    }while(next_permutation(q.begin(),q.end()));
    sort(out.begin(),out.end());return out;
}
struct Tape{array<Order,2> orders;int point;};
vector<Tape> branch_tape(const Cluster& c,const Mat& dd){
    auto a=orders(dd,c.branch[0],c.point),b=orders(dd,c.branch[1],c.point);
    vector<tuple<int,int,int>> ord;
    for(int i=0;i<int(a.size());++i)for(int j=0;j<int(b.size());++j){
        // Balance the ranking for a common fixed merge and separate home trips.
        int p=a[i].second.back(),q=b[j].second.back();
        const int hint=2*(a[i].first+b[j].first)-dd[p][c.point]-dd[q][c.point]+dd[p][c.home]+dd[q][c.home];
        ord.emplace_back(hint,i,j);
    }
    sort(ord.begin(),ord.end());
    vector<Tape> tape;
    for(int n=0;n<min(slots,int(ord.size()));++n){
        auto [cost,i,j]=ord[n];
        tape.push_back({{a[i].second,b[j].second},c.arena[n%c.arena.size()]});
    }
    return tape;
}
State boundary_target(const Board&b,const Cluster&x){
    auto s=b.initial;
    if(x.color>=0)for(int p:all_sites(x)){
        assert(s[p].h==1&&s[p].top()==x.color);s[p].h=0;
    }
    return s;
}
struct Detail{int joins=0,join_step=-1,first_end=-1,location=-1,legs=0;Work work;};
struct Result{bool ok=false;Moves seq;Detail d;};
bool leg(const Board& b,State& q,Moves& p,Detail& info,int from,int to,int amount,int avoid=-1){
    if(from==to||q[from].h<amount||q[to].h+amount>8)return false;
    Tower carried;
    auto g=q;
    int retain=q[from].h-amount;
    for(int j=retain;j<q[from].h;++j)carried.add(q[from].a[j]);
    g[from].h=retain;trim(g[from],b.nest[from]);
    for(int j=carried.h-1;j>=0;--j)g[to].add(carried.a[j]);
    trim(g[to],b.nest[to]);
    auto r=packet(b,q,g,from,to,amount,Boost{-1,0,-1,avoid},info.work).any;
    ++info.legs;
    if(!r.found())return false;
    assert(replay(b,q,r.path)&&q==g);
    p.insert(p.end(),r.path.begin(),r.path.end());return true;
}
bool gather(const Board& b,State&q,Moves&p,Detail& w,const Order&s,int color,int avoid=-1){
    assert(!s.empty());
    assert(q[s.front()].h==1&&q[s.front()].top()==color);
    for(int i=1;i<int(s.size());++i){
        assert(q[s[i]].h==1&&q[s[i]].top()==color);
        if(!leg(b,q,p,w,s[i-1],s[i],i,avoid))return false;
        for(int x=0;x<=i;++x)assert(q[s[i]].a[q[s[i]].h-1-x]==color);
    }
    return true;
}
bool equal_after_merge(const Board&b,const State&q,const Cluster&c,int p,int moved){
    // Prove the complete ordered tower includes exactly the original base
    // followed by the two pure packets. No mutating underfoot leftovers.
    Tower want=b.initial[p];for(int i=0;i<moved;++i)want.add(c.color);
    if(q[p]!=want)return false;
    for(int x=0;x<b.cells;++x)if(x!=p){
        if(belongs(c,x)){if(q[x].h)return false;}
        else if(q[x]!=b.initial[x])return false;
    }
    return true;
}
Result chain(const Board&b,const Cluster& c,const Order& q,const State& key){
    State s=b.initial;Result a;
    if(!gather(b,s,a.seq,a.d,q,c.color))return a;
    if(!leg(b,s,a.seq,a.d,q.back(),c.home,q.size()))return a;
    assert(s==key);a.ok=true;return a;
}
Result split(const Board&b,const Cluster& c,const Tape& q,int point,const State& key){
    State s=b.initial;Result a;
    a.d.location=point;
    const auto&A=q.orders[0];const auto&B=q.orders[1];
    const int aN=A.size(),bN=B.size();
    if(!gather(b,s,a.seq,a.d,A,c.color))return a;
    const int xa=(point>=0?point:c.home);
    if(!leg(b,s,a.seq,a.d,A.back(),xa,aN))return a;
    a.d.first_end=a.seq.size();
    auto afterA=b.initial;
    for(int x:A)afterA[x].h=0;
    if(point>=0)for(int i=0;i<aN;++i)afterA[point].add(c.color);
    assert(s==afterA);
    if(!gather(b,s,a.seq,a.d,B,c.color,point))return a;
    if(!leg(b,s,a.seq,a.d,B.back(),xa,bN,point))return a;
    if(point>=0){
        if(!equal_after_merge(b,s,c,point,aN+bN))return a;
        a.d.joins=1;a.d.join_step=a.seq.size();
        if(!leg(b,s,a.seq,a.d,point,c.home,aN+bN))return a;
    }
    assert(s==key);a.ok=true;return a;
}
// Same byte-for-byte suffix across all feasible prefixes in one case.
// Complete only single original slimes; support piles never get picked up.
Moves complete(const Board&b,const Mat& dd,State q){
    Moves p;
    vector<int> home(b.K,-1);
    for(int i=0;i<b.cells;++i)if(b.nest[i]>=0)home[b.nest[i]]=i;
    for(int i=0;i<b.cells;++i)if(q[i].h){
        int at=i,color=q[i].top(),end=home[color];
        assert(q[i].h==1&&end>=0);
        while(q[at].h&&at!=end){
            int d=0;while(d<4&&(b.at[at][d][1]<0||dd[b.at[at][d][1]][end]!=dd[at][end]-1))++d;
            assert(d<4);
            Jump z{at,q[at].h-1,d,1};
            int next=b.dst(z);assert(jump(b,q,z));p.push_back(z);at=next;
            if(at==end)break;
        }
    }
    assert(!remaining(q));
    return p;
}
Result separate_legal_prefix(const Board&b,const Mat&dd,const Cluster&c,const State&key){
    if(c.color<0)return {true,{},{}};
    auto s=key;
    for(int v:all_sites(c))s[v]=b.initial[v];
    vector<int> site=all_sites(c);
    Moves out;
    // Only the selected initial slimes are delivered; all others act as a
    // literal stationary background even when stepped on during this fallback.
    for(int v:site){
        int x=v;
        while(x!=c.home){
            int d=0;while(d<4&&(b.at[x][d][1]<0||dd[b.at[x][d][1]][c.home]!=dd[x][c.home]-1))++d;
            assert(d<4 && s[x].top()==c.color);
            Jump a{x,s[x].h-1,d,1};x=b.dst(a);assert(jump(b,s,a));out.push_back(a);
        }
    }
    assert(s==key);return {true,std::move(out),{}};
}
struct Collection {
    int count=0,valid=0,length=0,selected=-1;
    Work w;
    long long cpu_us=0;
    Result r;
    void offer(Result a,int j,std::clock_t t){
        ++count;cpu_us+=(clock()-t)*1000000LL/CLOCKS_PER_SEC;
        w.graph+=a.d.work.graph;w.states+=a.d.work.states;w.edges+=a.d.work.edges;
        if(!a.ok)return;
        ++valid;
        if(int(a.seq.size())<length){r=std::move(a);length=r.seq.size();selected=j;}
    }
};
struct Test{array<Collection,4> arm;State end;Moves suffix;int fallback;};
Test study(const Board&b,const Mat&dd,const Cluster&c){
    Test data;data.end=boundary_target(b,c);
    auto fb=separate_legal_prefix(b,dd,c,data.end);
    data.fallback=fb.seq.size();
    for(auto& r:data.arm){r.r=fb;r.length=fb.seq.size();}
    data.suffix=complete(b,dd,data.end);
    if(c.color<0)return data;
    auto l=orders(dd,all_sites(c),c.home);
    for(int j=0;j<min(slots,int(l.size()));++j){
        auto t=clock();
        auto r=chain(b,c,l[j].second,data.end);data.arm[0].offer(std::move(r),j,t);
    }
    auto x=branch_tape(c,dd);
    for(int j=0;j<int(x.size());++j)for(int a=1;a<4;++a){
        int point=a==1?-1:a==2?c.point:x[j].point;
        auto t=clock();
        auto r=split(b,c,x[j],point,data.end);data.arm[a].offer(std::move(r),j,t);
    }
    return data;
}
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=3)return 2;
    ifstream f(argv[1]);const auto b=readBoard(f);
    auto begin=clock();
    auto dd=distance_floor(b);auto c=choose(b,dd);
    auto data=study(b,dd,c);
    cout<<"INFO "<<c.color<<' '<<c.home<<' '<<c.point<<' '<<c.rank<<' '<<c.branch[0].size()<<' '<<c.branch[1].size()
        <<' '<<c.arena.size()<<' '<<data.suffix.size()<<' '<<data.fallback<<' '<<(clock()-begin)*1000000LL/CLOCKS_PER_SEC<<'\n';
    for(int i=0;i<2;++i){cout<<"BRANCH "<<i;for(int v:c.branch[i])cout<<' '<<v;cout<<'\n';}
    for(int arm=0;arm<4;++arm){
        const auto&a=data.arm[arm];const auto& r=a.r;
        auto run=r.seq;run.insert(run.end(),data.suffix.begin(),data.suffix.end());
        auto test=b.initial;assert(replay(b,test,r.seq)&&test==data.end);
        assert(replay(b,test,data.suffix)&&!remaining(test));
        ofstream serial(string(argv[2])+"."+to_string(arm));
        write(b,run,serial);
        cout<<"ARM "<<arm<<' '<<a.length<<' '<<run.size()<<' '<<a.count<<' '<<a.valid<<' '<<a.selected<<' '
            <<r.d.location<<' '<<r.d.first_end<<' '<<r.d.join_step<<' '<<r.d.joins<<' '
            <<a.w.graph<<' '<<a.w.states<<' '<<a.w.edges<<' '<<a.cpu_us<<'\n';
    }
    return 0;
}

#undef main
namespace full_load {
struct Reach {
    bool enabled=false;
    std::vector<int> distance;
    bool possibly(int p) const {
        if(!enabled)return true;
        assert(0<=p&&p<int(distance.size()));
        return distance[p]>=0;
    }
};
inline Reach precheck(const relay72::Board& b,const relay72::State& after_selected,int home,int amount){
    if(amount!=relay72::height_limit)return {};
    assert(int(after_selected.size())==b.cells&&0<=home&&home<b.cells&&b.open[home]);
    Reach r{true,std::vector<int>(b.cells,-1)};
    // The ordinary input always has an empty nest. Keeping this case
    // specified makes the precheck safe on a generic frozen boundary too.
    if(after_selected[home].h)return r;
    std::vector<int> q{home};r.distance[home]=0;
    for(std::size_t i=0;i<q.size();++i){
        const int p=q[i];
        for(auto& ray:b.at[p]){
            const int w=ray[1];
            if(w>=0&&!after_selected[w].h&&r.distance[w]<0){
                r.distance[w]=r.distance[p]+1;
                q.push_back(w);
            }
        }
    }
    return r;
}
}

struct Fixed {Collection value;int skipped=0;long long guard_us=0;};
Fixed evaluate(const Board&b,const Cluster&c,const State&key,const vector<Tape>&plans,
               const Collection& fixed, bool preflight){
    Fixed answer;
    answer.value.r=fixed.r;answer.value.length=fixed.length;
    full_load::Reach optimistic;
    if(preflight){
        auto t=clock();optimistic=full_load::precheck(b,key,c.home,all_sites(c).size());
        answer.guard_us=(clock()-t)*1000000LL/CLOCKS_PER_SEC;
    }
    for(int i=0;i<int(plans.size());++i){
        const auto& x=plans[i];
        if(!optimistic.possibly(x.point)){++answer.skipped;continue;}
        auto t=clock();
        auto r=split(b,c,x,x.point,key);
        answer.value.offer(std::move(r),i,t);
    }
    return answer;
}
bool same(const Moves& a,const Moves& b){
    if(a.size()!=b.size())return false;
    for(int i=0;i<int(a.size());++i)
        if(tie(a[i].v,a[i].k,a[i].dir,a[i].len)!=tie(b[i].v,b[i].k,b[i].dir,b[i].len))return false;
    return true;
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=3)return 2;
    ifstream inp(argv[1]);
    auto b=readBoard(inp);auto dd=distance_floor(b);auto c=choose(b,dd);
    auto key=boundary_target(b,c);auto suffix=complete(b,dd,key);
    Collection initial;
    initial.r=separate_legal_prefix(b,dd,c,key);initial.length=initial.r.seq.size();
    vector<Tape> options;
    if(c.color>=0){
        options=branch_tape(c,dd);
        for(int i=0;i<int(options.size());++i){
            auto t=clock();
            auto r=split(b,c,options[i],-1,key);
            initial.offer(std::move(r),i,t);
        }
    }
    auto A=evaluate(b,c,key,options,initial,false);
    auto B=evaluate(b,c,key,options,initial,true);
    assert(A.value.length==B.value.length&&A.value.valid==B.value.valid&&same(A.value.r.seq,B.value.r.seq));
    cout<<"INFO "<<all_sites(c).size()<<' '<<options.size()<<' '<<suffix.size()<<'\n';
    auto report=[&](int arm,const Collection& v,int skipped,long long us){
        cout<<"ARM "<<arm<<' '<<v.length<<' '<<v.count<<' '<<v.valid<<' '<<skipped<<' '
            <<v.w.graph<<' '<<v.w.states<<' '<<v.w.edges<<' '<<v.cpu_us<<' '<<us<<'\n';
        auto s=b.initial;assert(replay(b,s,v.r.seq)&&s==key&&replay(b,s,suffix)&&!remaining(s));
        ofstream writeTo(string(argv[2])+"."+to_string(arm));
        write(b,v.r.seq,writeTo);write(b,suffix,writeTo);
    };
    report(0,initial,0,0); report(1,A.value,A.skipped,A.guard_us);report(2,B.value,B.skipped,B.guard_us);
    return 0;
}
