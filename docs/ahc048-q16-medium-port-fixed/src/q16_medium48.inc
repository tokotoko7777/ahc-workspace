// AHC048 q16 pool. Independent of old solver components; append before main.
#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <new>
#include <string_view>
#include <utility>
#include <vector>

namespace q16medium48 {
using Clock=std::chrono::steady_clock;
using I=std::int64_t;
using U=std::uint64_t;
using X=__uint128_t;
using P=std::array<int,3>;
constexpr int N=20,Q=16,CAP=23,HK=1000;
constexpr I INF=std::numeric_limits<I>::max();
constexpr int LOW=14000,HIGH=24000;
constexpr auto SLICE=std::chrono::milliseconds(100),MARGIN=std::chrono::milliseconds(80);
static_assert(20+23*16==388 && 10*HK+2*(20-1)==10038);

inline bool eligible(int n,int k,int h,int t) {
    return n==N && 15<=k && k<=20 && h==HK && LOW<=t && t<HIGH;
}
inline Clock::time_point stop_at(Clock::time_point global,Clock::time_point now) {
    return std::min(global-MARGIN,now+SLICE);
}
struct Stop{const char* why;};
constexpr inline void need(bool pred,const char* why){if(!pred)throw Stop{why};}
struct Watch {
    Clock::time_point cut;
    bool live;
    U limit=std::numeric_limits<U>::max(),charge=0,polls=0;
    constexpr void poll(const char* w) {
        ++polls;
        if(charge>=limit || (live && Clock::now()>=cut))throw Stop{w};
    }
    constexpr void tick(const char* w) {
        if((++charge&4095)==0)poll(w);
    }
};
constexpr U HS=14695981039346656037ULL;
constexpr inline void mix(U& h,U a){h=(h^a)*1099511628211ULL;}

struct Recipe {
    P p{};
    std::array<std::uint8_t,6> term{};
    std::uint8_t n=0;
    constexpr int col(int i)const{return term[2*i];}
    constexpr int w(int i)const{return term[2*i+1];}
};
constexpr inline bool tie_less(const Recipe& a,const Recipe& b){
    return a.n!=b.n?a.n<b.n:a.term<b.term;
}
constexpr inline Recipe make_recipe(const std::vector<P>& tube,std::initializer_list<std::pair<int,int>> a){
    Recipe r;int last=-1,sum=0;
    for(auto [c,w]:a){
        need(r.n<3 && last<c && c<int(tube.size()) && 0<w && w<=Q,"recipe");
        const int j=2*r.n++;r.term[j]=c;r.term[j+1]=w;sum+=w;last=c;
        for(int i=0;i<3;++i)r.p[i]+=w*tube[c][i];
    }
    need(sum==Q,"recipe-volume");return r;
}
constexpr std::size_t points(int k){return k+15*k*(k-1)/2+105*k*(k-1)*(k-2)/6;}

struct Node{int l=0,r=0,a=-1,b=-1;P lo{},hi{};};
struct KD {
    std::vector<Recipe> items;
    std::vector<Node> node;
    Watch& ran;
    int root=-1;
    std::size_t mesh=0;
    constexpr KD(const std::vector<P>& tube,Watch& w):ran(w) {
        const int k=tube.size();items.reserve(points(k));
        auto add=[&](std::initializer_list<std::pair<int,int>> ts) {
            ran.tick("deadline-recipes");
            items.push_back(make_recipe(tube,ts));
        };
        for(int i=0;i<k;++i)add({{i,Q}});
        for(int i=0;i<k;++i)for(int j=i+1;j<k;++j)for(int a=1;a<Q;++a)
            add({{i,a},{j,Q-a}});
        for(int i=0;i<k;++i)for(int j=i+1;j<k;++j)for(int z=j+1;z<k;++z)
            for(int a=1;a+1<Q;++a)for(int b=1;a+b<Q;++b)
                add({{i,a},{j,b},{z,Q-a-b}});
        mesh=items.size();need(mesh==points(k),"mesh-count");
        ran.poll("deadline-before-sort");
        std::sort(items.begin(),items.end(),[&](const Recipe& a,const Recipe& b) {
            ran.tick("deadline-sort");
            return a.p!=b.p?a.p<b.p:tie_less(a,b);
        });
        items.erase(std::unique(items.begin(),items.end(),[&](const Recipe& a,const Recipe& b){
            ran.tick("deadline-dedup");
            return a.p==b.p;
        }),items.end());
        ran.poll("deadline-before-tree");
        node.reserve(items.size()/6+3);
        root=build(0,static_cast<int>(items.size()));
        ran.poll("deadline-after-tree");
    }
    constexpr int build(int l,int r){
        need(l<r,"tree-empty");
        Node n{l,r,-1,-1,items[l].p,items[l].p};
        for(int x=l+1;x<r;++x){
            ran.tick("deadline-tree-bounds");
            for(int j=0;j<3;++j){
                n.lo[j]=std::min(n.lo[j],items[x].p[j]);n.hi[j]=std::max(n.hi[j],items[x].p[j]);
            }
        }
        const int id=node.size();node.push_back(n);
        if(r-l<=24)return id;
        int axis=0;
        for(int j=1;j<3;++j)if(n.hi[j]-n.lo[j]>n.hi[axis]-n.lo[axis])axis=j;
        const int m=l+(r-l)/2;
        std::nth_element(items.begin()+l,items.begin()+m,items.begin()+r,[&](const Recipe& a,const Recipe& b){
            ran.tick("deadline-tree-partition");
            return a.p[axis]!=b.p[axis]?a.p[axis]<b.p[axis]:a.p<b.p;
        });
        const int a=build(l,m),b=build(m,r);
        node[id].a=a;node[id].b=b;return id;
    }
    static constexpr I dist(const P& a,const P& b){
        I z=0;for(int j=0;j<3;++j){const I d=I(a[j])-b[j];z+=d*d;}return z;
    }
    constexpr I bound(int i,const P& x)const{
        const auto& n=node[i];P p{};
        for(int j=0;j<3;++j)p[j]=std::clamp(x[j],n.lo[j],n.hi[j]);
        return dist(x,p);
    }
    constexpr void offer(int i,int& best,I& d,const P& x)const{
        const I z=dist(x,items[i].p);
        if(z<d||(z==d&&(best<0||tie_less(items[i],items[best]))))d=z,best=i;
    }
    constexpr void search(int i,I b,const P& x,int& best,I& d)const {
        if(b>d)return; // A tie can change the material path, so ties are not pruned.
        ran.tick("deadline-query");
        auto& n=node[i];
        if(n.a<0){
            for(int j=n.l;j<n.r;++j){ran.tick("deadline-query-leaf");offer(j,best,d,x);}
            return;
        }
        int a=n.a,c=n.b;I aa=bound(a,x),cc=bound(c,x);
        if(aa>cc){std::swap(aa,cc);std::swap(a,c);}
        search(a,aa,x,best,d);search(c,cc,x,best,d);
    }
    constexpr Recipe closest(P x)const {
        for(int& a:x)a*=Q;
        int i=-1;I d=INF;search(root,bound(root,x),x,i,d);
        need(i>=0,"query-empty");return items[i];
    }
    constexpr Recipe scan(P x)const {
        for(int& a:x)a*=Q;
        int i=-1;I d=INF;
        for(int j=0;j<int(items.size());++j)offer(j,i,d,x);
        need(i>=0,"scan-empty");return items[i];
    }
};

using Cell=std::uint16_t;
constexpr Cell id(int r,int c){return r*N+c;}
constexpr int r_of(Cell x){return x/N;}
constexpr int c_of(Cell x){return x%N;}
constexpr bool adjacent(Cell a,Cell b) {
    return (r_of(a)==r_of(b)&&(a+1==b||b+1==a))||(c_of(a)==c_of(b)&&(a+N==b||b+N==a));
}
struct Geometry{
    std::array<Cell,N> bus{};
    std::array<std::array<Cell,Q>,CAP> rail{};
};
constexpr Geometry make_geometry(){
    Geometry g{};
    for(int r=0;r<N;++r)g.bus[r]=id(r,3);
    for(int band=0;band<3;++band)for(int j=0;j<Q;++j){
        const int a=j/3,b=j%3;
        g.rail[band][j]=id(6*band+a,a%2?b:2-b);
    }
    for(int r=0;r<N;++r)for(int j=0;j<Q;++j)g.rail[3+r][j]=id(r,4+j);
    return g;
}
constexpr auto G=make_geometry();
constexpr bool verify_geo(){
    std::array<bool,N*N> seen{};int used=0;
    for(Cell a:G.bus){if(seen[a])return false;seen[a]=true;++used;}
    for(int i=1;i<N;++i)if(!adjacent(G.bus[i-1],G.bus[i]))return false;
    for(auto r:G.rail){
        if(!adjacent(r[0],G.bus[r_of(r[0])]))return false;
        for(int j=0;j<Q;++j){
            if(seen[r[j]]||(j&&!adjacent(r[j-1],r[j])))return false;
            seen[r[j]]=true;++used;
        }
    }
    return used==388;
}
static_assert(verify_geo());

struct Op{std::uint8_t type;Cell a,b;};
struct Board{
    std::array<std::array<std::uint8_t,N-1>,N> v{};
    std::array<std::array<std::uint8_t,N>,N-1> h{};
    std::vector<Op> ops;
    constexpr void fill(){
        for(auto& a:v)a.fill(1);
        for(auto& a:h)a.fill(1);
    }
    constexpr void clear(Cell a,Cell b){
        need(adjacent(a,b),"wall-edge");
        if(r_of(a)==r_of(b))v[r_of(a)][std::min(c_of(a),c_of(b))]=0;
        else h[std::min(r_of(a),r_of(b))][c_of(a)]=0;
    }
    constexpr void add(Cell x,int c){ops.push_back({1,x,Cell(c)});}
    constexpr void serve(){ops.push_back({2,G.bus[0],0});}
    constexpr void flip(Cell a,Cell b){
        need(adjacent(a,b),"operation-edge");ops.push_back({4,a,b});
    }
    constexpr U hash()const{
        U z=HS;
        for(auto& x:v)for(auto b:x)mix(z,b);
        for(auto& x:h)for(auto b:x)mix(z,b);
        for(auto o:ops){mix(z,o.type);mix(z,o.a);mix(z,o.b);}
        return z;
    }
    void print(std::ostream& out)const{
        auto walls=[&](const auto& a){
            for(const auto& r:a)for(std::size_t i=0;i<r.size();++i)
                out<<int(r[i])<<(i+1==r.size()?'\n':' ');
        };
        walls(v);walls(h);
        for(auto [t,a,b]:ops) {
            out<<int(t)<<' '<<r_of(a)<<' '<<c_of(a);
            if(t==1)out<<' '<<b;
            if(t==4)out<<' '<<r_of(b)<<' '<<c_of(b);
            out<<'\n';
        }
    }
};

struct Ledger{
    int P=0,B=0,V=0,Vmix=0,H=0,T=0,K=0,R=0,C=0,F=0,O=0,left=0,pure=0;
};
constexpr inline Ledger accounts(int K,int T,const std::vector<Recipe>& tape,Watch& watch){
    Ledger z{};z.H=tape.size();z.T=T;z.K=K;
    std::array<int,20> rem{};
    int live=0;
    for(const auto& a:tape){
        watch.tick("deadline-accounts");
        if(a.n==1){++z.pure;continue;}
        need(a.n==2||a.n==3,"support");
        int pending=0,total=0;
        for(int j=0;j<a.n;++j) {
            const int k=a.col(j),w=a.w(j);
            need(k<K&&0<w&&w<Q&&(j==0||a.col(j-1)<k),"mixed-term");
            total+=w;
            pending+=w>rem[k];
        }
        need(total==Q,"mixed-volume");
        z.P=std::max(z.P,live+pending);
        z.Vmix+=pending;
        for(int j=0;j<a.n;++j) {
            const int k=a.col(j),w=a.w(j),s=rem[k];
            z.C+=1+int(0<s&&s<w);
            z.F+=0<s&&s<=w;
            rem[k]=(s+Q-w)%Q;
            live+=int(rem[k]>0)-int(s>0);
        }
    }
    for(int r:rem)z.left+=r;
    z.V=z.Vmix+z.pure;
    need(z.left==Q*(z.V-z.H)&&z.Vmix==z.F+live,"material-account");
    need(0<=z.P&&z.P<=std::min(CAP,K+3),"peak");
    const int base=z.H+z.V+2*z.C-z.F;
    need(T>=base,"base-T-unavailable");
    z.B=std::max(z.P,z.Vmix-(T-base));
    need(z.B<=CAP,"body-capacity-unavailable");
    z.R=std::max(0,z.Vmix-z.B);z.O=base+z.R;
    need(z.O<=T&&(z.H!=HK||z.O<=10038),"operation-bound");
    if(z.H==HK&&T>=LOW)need(z.B==z.P,"large-T-expected-min-body");
    return z;
}

constexpr inline Board emit(const std::vector<Recipe>& tape,const Ledger& z,Watch& watch){
    Board b;b.fill();b.ops.reserve(z.O);
    for(int j=1;j<N;++j)b.clear(G.bus[j-1],G.bus[j]);
    for(int l=0;l<z.B;++l)for(int j=1;j<Q;++j)b.clear(G.rail[l][j-1],G.rail[l][j]);
    std::array<int,20> color_rail{};color_rail.fill(-1);
    std::array<int,CAP> offset{};
    std::uint32_t free=(1u<<z.B)-1,virgin=free;
    constexpr Cell bus=G.bus[0];
    int peak=0,pours=0,ret=0,chunks=0,wallcuts=0,full=0,step=0;
    for(const auto& a:tape){
        if((step++&15)==0)watch.poll("deadline-render");
        if(a.n==1){
            need(a.col(0)<z.K&&a.w(0)==Q,"pure-dose");
            b.add(bus,a.col(0));++pours;b.serve();continue;
        }
        std::array<int,3> pending{-1,-1,-1};
        for(int j=0;j<a.n;++j){
            const int k=a.col(j),old=color_rail[k],want=a.w(j);
            const int ready=old<0?0:Q-offset[old];
            if(want<=ready)continue;
            need(free!=0,"render-capacity");
            const auto newborn=free&virgin;
            const int l=std::countr_zero(newborn?newborn:free);
            const auto bit=std::uint32_t(1)<<l;
            free^=bit;pending[j]=l;
            const Cell x=G.rail[l][0];
            if(newborn)virgin^=bit;
            else{
                need(offset[l]==Q,"refill-is-not-dry");
                b.flip(G.bus[r_of(x)],x);++ret;
            }
            offset[l]=0;b.add(x,k);++pours;
        }
        peak=std::max(peak,z.B-std::popcount(free));
        std::uint32_t release=0;
        for(int j=0;j<a.n;++j){
            const int k=a.col(j);
            int want=a.w(j);
            while(want){
                if(color_rail[k]<0){
                    need(pending[j]>=0,"missing-pending-dose");
                    color_rail[k]=std::exchange(pending[j],-1);
                }
                const int l=color_rail[k],s=offset[l],use=std::min(Q-s,want),e=s+use;
                need(use>0&&e<=Q,"dose-position");
                const auto& r=G.rail[l];
                if(e<Q){b.flip(r[e-1],r[e]);++wallcuts;}
                b.flip(s?r[s-1]:G.bus[r_of(r[0])],r[s]);++chunks;
                offset[l]=e;want-=use;
                if(e==Q){
                    color_rail[k]=-1;const auto bit=1u<<l;
                    need(!(release&bit)&&!(free&bit),"double-release");
                    release|=bit;++full;
                }
            }
            need(pending[j]<0,"unused-pending-dose");
        }
        b.serve();
        free|=release; // Do not reuse any cross-color second lane before this serve.
    }
    int left=0;for(int c:color_rail)if(c>=0)left+=Q-offset[c];
    need(left==z.left&&peak==z.P&&pours==z.V&&ret==z.R&&chunks==z.C&&
         wallcuts==z.C-z.F&&full==z.F&&int(b.ops.size())==z.O,"physical-account");
    watch.poll("deadline-after-render");return b;
}

struct Round {
    static constexpr U S=100000000ULL,DEN=10ULL*Q*S;
    U low=0,high=0;
    constexpr void add(I squared){
        need(squared>=0,"negative-square");
        const X a=X(squared)*S*S;
        U k=0;
        if consteval {
            for(int i=63;i>=0;--i){
                const U v=k|(U(1)<<i);
                if(X(v)*v<=a)k=v;
            }
        } else {
            k=static_cast<U>(std::sqrt(static_cast<long double>(a)));
        }
        while(X(k)*k>a)--k;
        while(X(k+1)*(k+1)<=a)++k;
        low+=k;high+=k+(X(k)*k!=a);
    }
    // If one root is not an exact integer at this scale, the sum is strictly below high.
    constexpr std::pair<I,I> bounds()const{
        return {static_cast<I>((2*low+DEN)/(2*DEN)),
                static_cast<I>((2*high+DEN-(low<high))/(2*DEN))};
    }
};
static_assert(2ULL*HK*(3ULL*Q*100000*Round::S)+Round::DEN < std::numeric_limits<U>::max());
struct Pick{
    bool ready=false;
    int done=0;
    I cost=INF,lo=INF,hi=INF;
    U mesh=0,unique=0,charge=0,polls=0,rhash=HS,bhash=0;
    const char* stop="before-plan";
    Ledger stock{};
    Board board{};
};
constexpr inline void check_tape(const std::vector<Recipe>& t,const std::vector<P>& goal,Round& e,U& hash,Watch& w){
    need(t.size()==goal.size()&&t.size()<=HK,"tape-length");
    for(std::size_t i=0;i<t.size();++i){
        if((i&31)==0)w.poll("deadline-round");
        P p=goal[i];for(int& v:p)v*=Q;
        e.add(KD::dist(t[i].p,p));
        const auto& a=t[i];mix(hash,a.n);
        for(int j=0;j<a.n;++j){mix(hash,a.col(j));mix(hash,a.w(j));}
    }
}
constexpr inline void finish(Pick& z,int k,int T,int D,const std::vector<P>& goal,
                   const std::vector<Recipe>& t,Watch& w){
    Round r;
    check_tape(t,goal,r,z.rhash,w);
    z.stock=accounts(k,T,t,w);
    w.poll("deadline-before-render");
    auto b=emit(t,z.stock,w);
    const auto [a,c]=r.bounds();
    const I base=1+I(D)*(z.stock.V-z.stock.H);
    z.lo=base+a;z.hi=base+c;
    need(a==c,"score-rounding-ambiguous");
    z.bhash=b.hash();
    w.poll("deadline-final");
    z.board=std::move(b);z.cost=z.lo;z.ready=true;z.stop="complete";
}
inline Pick solve(int K,int T,int D,const std::vector<P>& tube,const std::vector<P>& goal,
                  Watch& watch,std::vector<Recipe>* save_tape=nullptr,int brute_first=0){
    Pick z;
    try{
        watch.poll("deadline-before-plan");
        need(K==int(tube.size())&&1<=K&&K<=20&&!goal.empty()&&goal.size()<=HK,"case-shape");
        std::vector<Recipe> tape;tape.reserve(goal.size());
        {
            KD kd(tube,watch);z.mesh=kd.mesh;z.unique=kd.items.size();
            for(const auto& goal:goal){
                if((z.done&15)==0)watch.poll("deadline-target");
                const auto x=kd.closest(goal);
                if(z.done<brute_first){
                    const auto y=kd.scan(goal);
                    need(x.p==y.p&&x.term==y.term&&x.n==y.n,"KD-versus-scan");
                }
                tape.push_back(x);++z.done;
            }
        }
        finish(z,K,T,D,goal,tape,watch);
        if(save_tape&&z.ready)*save_tape=std::move(tape);
    }catch(const Stop& e){z.stop=e.why;}
    catch(const std::bad_alloc&){z.stop="allocation";}
    z.charge=watch.charge;z.polls=watch.polls;
    return z;
}
template<class Solver>
Pick bounded(const Solver& s,Clock::time_point cut,bool fixed){
    const auto cv=[](const auto& a){
        P x{};
        for(int j=0;j<3;++j)x[j]=std::llround(a[j]*100000);
        return x;
    };
    Pick empty;
    if(!fixed && Clock::now()+std::chrono::milliseconds(3)>=cut){
        empty.stop="deadline-no-slot";return empty;
    }
    try{
        std::vector<P> tube,target;tube.reserve(s.k);target.reserve(s.h);
        for(const auto& x:s.tube)tube.push_back(cv(x));
        for(const auto& x:s.target)target.push_back(cv(x));
        Watch guard{cut,!fixed};
        return solve(s.k,s.t,s.d,tube,target,guard);
    }catch(const std::bad_alloc&){empty.stop="allocation-input";return empty;}
}
constexpr inline bool choose(const Pick& a,int arm,I old){
    return arm==2&&a.ready&&a.cost<old;
}
inline bool select(const Pick& a,int arm,I old,std::ostream& out,std::ostream& diag){
    const bool take=choose(a,arm,old);
    diag<<"Q16MEDIUM arm "<<arm<<" ready "<<a.ready<<" done "<<a.done
        <<" stop "<<a.stop<<" mesh "<<a.mesh<<" unique "<<a.unique<<" charge "<<a.charge<<" polls "<<a.polls
        <<" P "<<a.stock.P<<" B "<<a.stock.B<<" V "<<a.stock.V<<" O "<<a.stock.O<<" left "<<a.stock.left
        <<" score "<<a.cost<<" lower "<<a.lo<<" upper "<<a.hi<<" recipe "<<a.rhash<<" output "<<a.bhash
        <<" old "<<old<<" chosen "<<take<<" actual "<<(take?a.cost:old)<<'\n';
    if(take)a.board.print(out);
    return take;
}
} // namespace q16medium48
