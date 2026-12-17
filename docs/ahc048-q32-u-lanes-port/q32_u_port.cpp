// AHC048 Q32 U-lanes: artificial-only port, not a production solver.
// Input is one of 3 explicit synthetic streams. Existing best is never mutated.
#pragma GCC optimize("O3")
#include <bits/stdc++.h>

namespace u32lane {
using I64=std::int64_t;
using U64=std::uint64_t;
using I128=__int128_t;
using Clock=std::chrono::steady_clock;
constexpr int N=20, Q=32, q=16, col=9, bus=col;
constexpr int Hedges=N*(N-1), Edges=2*Hedges;

enum Stage { Setup=0, Mix=1, Draw=2 };
constexpr std::array<const char*,3> stage_name={"setup","mix","draw"};
struct Stopped { Stage stage; };
struct Unavailable { std::string reason; };
void need(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Counts {
    U64 pair_cache=0, tri_cache=0, query=0, tri=0, cap_reject=0,
        bound_reject=0, bound_value=0, tail_reject=0, lines=0, candidates=0;
    U64 action=0, draw_rows=0, left=0, split=0, half=0, reset=0,
        initial_load=0, recharge=0, direct=0, serve=0, odd_visits=0;
    unsigned half_creates=0, half_releases=0, stock_units=0;
};
struct Budget {
    std::array<I64,3> fixed_limit={-1,-1,-1}; // synthetic fixed-work boundaries
    std::array<Clock::time_point,3> absolute_deadline={
        Clock::time_point::max(),Clock::time_point::max(),Clock::time_point::max()};
    std::array<U64,3> ticks={},clock_probes={};
    void work(Stage phase,bool boundary=false){
        const int k=int(phase);
        ++ticks[k];
        if(fixed_limit[k]>=0 && ticks[k]>U64(fixed_limit[k])) throw Stopped{phase};
        // Equal absolute epoch for the 3 stages, supplied by the caller.
        // Disabled by default and by all artificial modes. 64-work batching
        // is bounded here (one shallow, non-recursive unit per tick).
        if(absolute_deadline[k]!=Clock::time_point::max() &&
           (boundary || (ticks[k]&63)==1)){
            ++clock_probes[k];
            if(Clock::now()>=absolute_deadline[k]) throw Stopped{phase};
        }
    }
};

struct V {
    I64 x=0,y=0,z=0;
    V operator-(V w) const{return{x-w.x,y-w.y,z-w.z};}
    V operator+(V w) const{return{x+w.x,y+w.y,z+w.z};}
    V operator*(I64 a) const{return{x*a,y*a,z*a};}
};
I64 dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
I128 floordiv(I128 a,I128 positive){
    need(positive>0,"division denominator");
    I128 t=a/positive;
    if(a%positive<0)--t;
    return t;
}
int clamp128(I128 a,int lo,int hi){
    if(a<lo)return lo;
    if(a>hi)return hi;
    return int(a);
}
V read_v(){
    V a;
    need(bool(std::cin>>a.x>>a.y>>a.z),"coordinate record");
    need(0<=a.x&&a.x<=100000&&0<=a.y&&a.y<=100000&&0<=a.z&&a.z<=100000,"coordinate domain");
    return a;
}

struct Recipe {
    int n=0;
    std::array<int,3> k={-1,-1,-1}, w={-1,-1,-1};
};
Recipe normalized(std::array<int,3> k,std::array<int,3> w,int n){
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j) if(k[i]>k[j]){
        std::swap(k[i],k[j]);std::swap(w[i],w[j]);
    }
    return {n,k,w};
}
bool before(const Recipe& a,const Recipe& b){
    const auto ord=std::lexicographical_compare_three_way(
        a.k.begin(),a.k.begin()+a.n,b.k.begin(),b.k.begin()+b.n);
    if(ord!=0)return ord<0;
    return std::lexicographical_compare(a.w.begin(),a.w.begin()+a.n,b.w.begin(),b.w.begin()+b.n);
}
struct Pick{I64 d=std::numeric_limits<I64>::max();Recipe rec;};
void valid(const Recipe& r,int K,int grid){
    need(1<=r.n&&r.n<=3,"support arity");
    int sum=0;
    for(int i=0;i<r.n;++i){
        need(0<=r.k[i]&&r.k[i]<K&&1<=r.w[i]&&r.w[i]<=grid&&
             (!i||r.k[i-1]<r.k[i]),"weight/tube domain");
        sum+=r.w[i];
    }
    need(sum==grid,"non-unit recipe");
}
Recipe pure(int k,int grid){return{1,{k,-1,-1},{grid,-1,-1}};}

struct LineHits { int a=0,b=0,n=0; };
LineHits line(V w,V u,I64 uu,int lo,int hi){
    if(lo>hi)return{};
    if(!uu)return {lo,hi,1+(lo!=hi)};
    const I128 a=floordiv(-I128(dot(w,u)),uu);
    const int x=clamp128(a,lo,hi),y=clamp128(a+1,lo,hi);
    return {x,y,1+(x!=y)};
}
struct Interval{int lo=0,hi=-1;};
I128 quadratic(I128 a,I128 b,I128 c,int z){return (a*z+2*b)*z+c;}
Interval interval(I128 a,I128 b,I128 c,int lo,int hi,I128 cut,Counts& cnt,Budget& lim){
    if(lo>hi)return {};
    const auto ok=[&](int n){
        lim.work(Mix);
        ++cnt.bound_value;
        return quadratic(a,b,c,n)<=cut;
    };
    if(a==0){
        need(b==0,"nonconstant projection of parallel vector");
        return ok(lo)?Interval{lo,hi}:Interval{};
    }
    need(a>0,"negative Gram determinant");
    const I128 x=floordiv(-b,a);
    const int s=clamp128(x,lo,hi),t=clamp128(x+1,lo,hi);
    const int m=quadratic(a,b,c,s)<=quadratic(a,b,c,t)?s:t;
    if(!ok(m))return{};
    int left=lo,right=hi;
    if(!ok(lo)){
        int l=lo,r=m;
        while(r-l>1){
            const int h=(l+r)/2;
            if(ok(h))r=h;else l=h;
        }
        left=r;
    }
    if(!ok(hi)){
        int l=m,r=hi;
        while(r-l>1){
            const int h=(l+r)/2;
            if(ok(h))l=h;else r=h;
        }
        right=l;
    }
    return {left,right};
}
struct PairGeo { int i,j;V u;I64 uu; };
struct Side {
    int i=0,j=0,k=0;
    V v{},u{};
    I64 vv=0,vu=0,uu=0;
};
struct TriGeo{std::array<int,3> ids;std::array<Side,3> sides;};
struct Search {
    const std::vector<V>& p;
    int K,grid;
    std::vector<PairGeo> pairs;
    std::vector<TriGeo> tris;
    Search(const std::vector<V>& p_,int grid_,Budget& lim,Counts& cnt):
        p(p_),K(int(p.size())),grid(grid_) {
        lim.work(Setup,true);
        need(1<=K&&K<=20&&2<=grid&&grid<=Q,"search domain");
        pairs.reserve(K*(K-1)/2);
        tris.reserve(K*(K-1)*(K-2)/6);
        for(int i=0;i<K;++i)for(int j=i+1;j<K;++j){
            lim.work(Setup);
            const V u=p[i]-p[j];
            pairs.push_back({i,j,u,dot(u,u)});
            ++cnt.pair_cache;
            for(int k=j+1;k<K;++k){
                lim.work(Setup);
                TriGeo s{{i,j,k},{}};
                for(int a=0;a<3;++a){
                    const int ii=s.ids[a],jj=s.ids[a==0?1:0],kk=s.ids[a==2?1:2];
                    const V v=p[ii]-p[kk],w=p[jj]-p[kk];
                    s.sides[a]={ii,jj,kk,v,w,dot(v,v),dot(v,w),dot(w,w)};
                }
                tris.push_back(s);
                ++cnt.tri_cache;
            }
        }
    }

    Pick one(V y,const std::array<int,20>& cap,Budget& lim,Counts& cnt) const {
        lim.work(Mix,true);
        ++cnt.query;
        Pick best;
        const auto consider=[&](const Recipe& r,V z){
            lim.work(Mix);
            ++cnt.candidates;
            const I64 d=dot(z,z);
            if(d<best.d || (d==best.d && before(r,best.rec)))best={d,r};
        };
        for(int i=0;i<K;++i){
            need(0<=cap[i]&&cap[i]<=grid,"query cap");
            consider(pure(i,grid),(p[i]-y)*grid);
        }
        for(const auto& e:pairs){
            lim.work(Mix);
            const auto [i,j,u,uu]=e;
            const int lo=std::max(1,grid-cap[j]),hi=std::min(cap[i],grid-1);
            if(lo>hi)continue;
            const V w=(p[j]-y)*grid;
            const auto h=line(w,u,uu,lo,hi);
            const auto eval=[&](int a){consider({2,{i,j,-1},{a,grid-a,-1}},w+u*a);};
            if(h.n)eval(h.a);
            if(h.n==2)eval(h.b);
        }
        for(const auto& t:tris){
            lim.work(Mix);
            ++cnt.tri;
            int idx=0;
            for(int j=1;j<3;++j)if(cap[t.ids[j]]<cap[t.ids[idx]])idx=j;
            const auto [i,j,k,v,u,vv,vu,uu]=t.sides[idx];
            const int lo=std::max(1,grid-cap[j]-cap[k]),hi=std::min(cap[i],grid-2);
            if(lo>hi || !cap[j] || !cap[k]){++cnt.cap_reject;continue;}
            const V w=(p[k]-y)*grid;
            const I64 wv=dot(w,v),wu=dot(w,u),ww=dot(w,w);
            const I128 a=uu?I128(vv)*uu-I128(vu)*vu:vv;
            const I128 b=uu?I128(wv)*uu-I128(wu)*vu:wv;
            const I128 c=uu?I128(ww)*uu-I128(wu)*wu:ww;
            const I128 den=uu?uu:1;
            const auto r=interval(a,b,c,lo,hi,I128(best.d)*den,cnt,lim);
            if(r.lo>r.hi){++cnt.bound_reject;continue;}
            for(int n=r.lo;n<=r.hi;++n){
                lim.work(Mix);
                if(quadratic(a,b,c,n)>I128(best.d)*den){++cnt.tail_reject;continue;}
                const int s0=std::max(1,grid-n-cap[k]),s1=std::min(cap[j],grid-n-1);
                if(s0>s1)continue;
                ++cnt.lines;
                const V z=w+v*n;
                const auto h=line(z,u,uu,s0,s1);
                const auto eval=[&](int m){
                    consider(normalized({i,j,k},{n,m,grid-n-m},3),z+u*m);
                };
                if(h.n)eval(h.a);
                if(h.n==2)eval(h.b);
            }
        }
        valid(best.rec,K,grid);
        return best;
    }
};

int xy(int r,int c){return r*N+c;}
struct Edge {int u=0,v=0;};
Edge make_edge(int u,int v){
    if(u>v)std::swap(u,v);
    need(0<=u&&v<N*N&& (v-u==N||(v-u==1&&u/N==v/N)),"edge adjacency");
    return {u,v};
}
int edge_index(Edge e){
    const int r=e.u/N,c=e.u%N;
    return e.v-e.u==N?Hedges+r*N+c:r*(N-1)+c;
}
struct Shape {
    std::array<std::array<int,18>,20> path={};
    std::array<Edge,20> gateL={},gateR={};
    std::bitset<Edges> initial;
    explicit Shape(Budget& lim){
        lim.work(Draw,true);
        for(int r=0;r+1<N;++r)initial.set(edge_index(make_edge(xy(r,col),xy(r+1,col))));
        for(int i=0;i<20;++i){
            lim.work(Draw);
            const int r=2*(i/2), c0=(i%2)?10:8,sign=(i%2)?1:-1;
            for(int j=0;j<9;++j){
                path[i][j]=xy(r,c0+sign*j);
                path[i][9+j]=xy(r+1,c0+sign*(8-j));
            }
            gateL[i]=make_edge(xy(r,col),path[i][0]);
            gateR[i]=make_edge(xy(r+1,col),path[i][17]);
            for(int j=0;j<17;++j)if(j!=q-1)initial.set(edge_index(e(i,j)));
            initial.set(edge_index(gateR[i]));
        }
        need(initial.count()==359,"initial wall shape");
    }
    Edge e(int k,int i) const{
        need(0<=k&&k<20&&0<=i&&i<17,"lane inner edge");
        return make_edge(path[k][i],path[k][i+1]);
    }
};
struct Lane {
    int a=0,b=-1;
    bool half_on=false;
    int full()const{return std::max(0,b-a+1);}
    int stock()const{return 2*full()+int(half_on);}
};
struct Action{int op,a,b=-1;};   // type1 b=tube, type4 b=cell
enum Wall{ Left,Split,Half,Reset };
struct Complete {
    std::string bytes;
    int H=0,V=0,operations=0,lines=0;
};
struct Builder {
    Budget& lim;
    Counts& cnt;
    Shape shape;
    std::bitset<Edges> open;
    std::array<Lane,20> s={};
    std::bitset<20> used;
    std::vector<Action> seq;
    int K,H,T,V=0,served=0;
    Builder(int K_,int H_,int T_,Budget& lim_,Counts& cnt_):
      lim(lim_),cnt(cnt_),shape(lim),open(shape.initial),K(K_),H(H_),T(T_){
        need(1<=K&&K<=N&&1<=H&&H<=1000&&T>=2*H&&T<=64000,"render domain");
        seq.reserve(std::min(T,2*H+15*H+3*K));
    }
    bool is_open(Edge e)const{return open.test(edge_index(e));}
    void add(Action a) {
        lim.work(Draw);
        if(int(seq.size())>=T)throw Unavailable{"operation_cap"};
        seq.push_back(a);
        ++cnt.action;
    }
    void toggle(Edge e,bool want,Wall why){
        need(is_open(e)!=want,"redundant toggle");
        add({4,e.u,e.v});
        open.set(edge_index(e),want);
        if(why==Left)++cnt.left;
        else if(why==Split)++cnt.split;
        else if(why==Half)++cnt.half;
        else ++cnt.reset;
    }
    void pour(int cell,int k){add({1,cell,k});++V;}
    void load(int k){
        lim.work(Draw);
        need(s[k].stock()==0,"refilling nonempty lane");
        const U64 before=cnt.reset;
        if(is_open(shape.gateL[k]))toggle(shape.gateL[k],false,Reset);
        const auto core=shape.e(k,q-1);
        if(is_open(core))toggle(core,false,Reset);
        for(int j=0;j<17;++j)if(j!=q-1 && !is_open(shape.e(k,j)))
            toggle(shape.e(k,j),true,Reset);
        need(cnt.reset-before<=(used.test(k)?3u:0u),"refill wall bound");
        if(used.test(k))++cnt.recharge;else ++cnt.initial_load;
        used.set(k);
        pour(shape.path[k][0],k);
        s[k]={0,q-1,false};
    }
    struct Attach{Edge e;Wall why;};
    void prepare(int k,int d,std::array<Attach,6>& pending,int& n){
        lim.work(Draw);
        auto& v=s[k];
        const int part=d/2;
        const auto schedule=[&](Edge e,Wall kind){
            need(n<int(pending.size()),"too many dose attachments");
            pending[n++]={e,kind};
        };
        if(d%2){
            ++cnt.odd_visits;
            if(v.half_on){
                schedule(shape.e(k,v.b+1),Half);
                ++cnt.half_releases;
                v.half_on=false;
            }else{
                const int b=v.b;
                need(v.a<=b&&b+2<18,"no full cell/dry split neighbor");
                toggle(shape.e(k,b+1),false,Split);
                if(v.a<b)toggle(shape.e(k,b-1),false,Split);
                toggle(shape.e(k,b),true,Split);
                toggle(shape.e(k,b),false,Split);
                schedule(shape.e(k,b+1),Split);
                --v.b;v.half_on=true;
                ++cnt.half_creates;
            }
        }
        need(part<=v.full(),"insufficient whole cells");
        if(part){
            const int end=v.a+part-1;
            if(end<v.b)toggle(shape.e(k,end),false,Left);
            schedule(v.a?shape.e(k,v.a-1):shape.gateL[k],Left);
            v.a+=part;
        }
    }
    void one(const Recipe& r){
        lim.work(Draw,true);
        valid(r,K,Q);
        need(served<H,"too many recipes");
        if(r.n==1){
            pour(bus,r.k[0]);
            ++cnt.direct;
        }else{
            for(int i=0;i<r.n;++i){
                const int rem=s[r.k[i]].stock();
                if(r.w[i]>(rem?rem:Q))throw Unavailable{"no_wrap"};
            }
            for(int i=0;i<r.n;++i)if(!s[r.k[i]].stock())load(r.k[i]);
            std::array<Attach,6> waiting={};int n=0;
            // Prepare every used color while the collector is still dry.
            for(int i=0;i<r.n;++i)prepare(r.k[i],r.w[i],waiting,n);
            for(int i=0;i<n;++i)toggle(waiting[i].e,true,waiting[i].why);
        }
        add({2,bus});
        ++served;
        ++cnt.serve;
    }
    Complete finish(){
        lim.work(Draw,true);
        need(served==H,"incomplete tape is not printable");
        const int m=H-int(cnt.direct);
        int total_stock=0,bits=0;
        for(int i=0;i<K;++i){total_stock+=s[i].stock();bits+=int(s[i].half_on);}
        cnt.stock_units=unsigned(total_stock);
        need(cnt.half_creates>=cnt.half_releases&&cnt.half_creates-cnt.half_releases==unsigned(bits)&&
             cnt.odd_visits==cnt.half_creates+cnt.half_releases&&cnt.odd_visits<=2*U64(m),"parity ledger");
        need((V-H)*Q==total_stock&&0<=V-H&&V-H<K,"pure stock conservation");
        need(cnt.reset<=3*cnt.recharge&&cnt.recharge<=U64(m)&&cnt.left<=6*U64(m)&&
             cnt.split<=5*cnt.half_creates&&cnt.half==cnt.half_releases,"wall category bound");
        need(int(seq.size())==H+V+int(cnt.left+cnt.split+cnt.half+cnt.reset) &&
             int(seq.size())<=2*H+15*m+3*K,"operation ledger");
        std::ostringstream o;
        for(int r=0;r<N;++r){
            lim.work(Draw);
            ++cnt.draw_rows;
            for(int c=0;c+1<N;++c)
                o<<int(!shape.initial.test(edge_index(make_edge(xy(r,c),xy(r,c+1)))))<<(c+2==N?'\n':' ');
        }
        for(int r=0;r+1<N;++r){
            lim.work(Draw);
            ++cnt.draw_rows;
            for(int c=0;c<N;++c)
                o<<int(!shape.initial.test(edge_index(make_edge(xy(r,c),xy(r+1,c)))))<<(c+1==N?'\n':' ');
        }
        for(const auto& a:seq){
            lim.work(Draw);
            ++cnt.draw_rows;
            o<<a.op<<' '<<a.a/N<<' '<<a.a%N;
            if(a.op==1)o<<' '<<a.b;
            if(a.op==4)o<<' '<<a.b/N<<' '<<a.b%N;
            o<<'\n';
        }
        lim.work(Draw,true);
        return {o.str(),H,V,int(seq.size()),39+int(seq.size())};
    }
};
Complete fixed_tape(const std::vector<Recipe>& r,int K,int T,Budget& lim,Counts& cnt){
    Builder g(K,int(r.size()),T,lim,cnt);
    for(const auto& x:r)g.one(x);
    return g.finish();
}
std::vector<Recipe> best_pure(const std::vector<V>& p,const std::vector<V>& y){
    std::vector<Recipe> out;
    for(V z:y){
        int best=0;
        I64 val=std::numeric_limits<I64>::max();
        for(int i=0;i<int(p.size());++i){
            const V w=z-p[i];const I64 d=dot(w,w);
            if(d<val){val=d;best=i;}
        }
        out.push_back(pure(best,Q));
    }
    return out;
}
struct Trial {
    std::optional<Complete> complete;
    std::vector<Recipe> chosen;
    std::string status="unknown";
    Budget budget;
    Counts counters;
};
Trial try_arm(const std::vector<V>& p,const std::vector<V>& y,int T,int grid,Budget lim){
    Trial z;
    z.budget=lim;
    try{
        need(grid==16||grid==32,"comparison grid");
        const int factor=Q/grid;
        const Search search(p,grid,z.budget,z.counters);
        std::vector<Recipe> tape;
        std::array<int,20> ready32={};
        tape.reserve(y.size());
        for(V v:y){
            std::array<int,20> cap={};
            for(int i=0;i<int(p.size());++i)cap[i]=(ready32[i]?ready32[i]:Q)/factor;
            auto r=search.one(v,cap,z.budget,z.counters).rec;
            for(int i=0;i<r.n;++i)r.w[i]*=factor;
            if(r.n>1)for(int i=0;i<r.n;++i){
                const int k=r.k[i],before=ready32[k]?ready32[k]:Q;
                need(before>=r.w[i],"search crosses a retained lot");
                ready32[k]=before-r.w[i];
            }
            tape.push_back(r);
        }
        z.complete=fixed_tape(tape,int(p.size()),T,z.budget,z.counters);
        need(z.counters.stock_units==std::accumulate(ready32.begin(),ready32.end(),0u),"search/render stock mismatch");
        z.chosen=std::move(tape);
        z.status="completed";
    }catch(const Stopped& e){z.status=std::string("stopped_")+stage_name[e.stage];}
    catch(const Unavailable& e){z.status=e.reason;}
    catch(const std::exception&){z.complete.reset();z.chosen.clear();z.status="candidate_invalid";}
    return z;
}
// The caller's completed incumbent is immutable. The artificial comparison
// shows the completed raw candidate if present, and never does score-based
// adoption. An eventual production caller must compare completed solutions.
const Complete& output_or_old(const Trial& z,const Complete& old){
    return z.complete?*z.complete:old;
}

bool good_name(const std::string& v){
    return !v.empty()&&v.size()<=64&&std::all_of(v.begin(),v.end(),[](unsigned char c){
        return std::isalnum(c)||c=='_'||c=='-';
    });
}
Recipe read_recipe(int K,int grid){
    Recipe r;
    need(bool(std::cin>>r.n)&&1<=r.n&&r.n<=3,"recipe record");
    for(int i=0;i<r.n;++i)need(bool(std::cin>>r.k[i]>>r.w[i]),"recipe field");
    valid(r,K,grid);return r;
}
void emit_rec(const char* tag,const std::string& name,I64 t,const Recipe& r){
    std::cout<<tag<<' '<<name<<' '<<t<<' '<<r.n;
    for(int i=0;i<r.n;++i)std::cout<<' '<<r.k[i]<<' '<<r.w[i];
    std::cout<<'\n';
}
void emit_trace(const std::string& name,const std::string& st,const Budget& b,const Counts& c){
    std::cerr<<"Q32_PORT "<<name<<" status="<<st
             <<" setup_ticks="<<b.ticks[Setup]<<" mix_ticks="<<b.ticks[Mix]
             <<" draw_ticks="<<b.ticks[Draw]<<" setup_clock="<<b.clock_probes[Setup]
             <<" mix_clock="<<b.clock_probes[Mix]<<" draw_clock="<<b.clock_probes[Draw]
             <<" pairs="<<c.pair_cache<<" tri_cache="<<c.tri_cache<<" queries="<<c.query<<" tri="<<c.tri
             <<" cap_reject="<<c.cap_reject<<" bound_reject="<<c.bound_reject
             <<" bound_values="<<c.bound_value<<" tail_reject="<<c.tail_reject
             <<" lines="<<c.lines<<" candidates="<<c.candidates
             <<" actions="<<c.action<<" render_rows="<<c.draw_rows
             <<" left="<<c.left<<" split="<<c.split<<" half="<<c.half<<" reset="<<c.reset
             <<" first_pours="<<c.initial_load<<" refills="<<c.recharge<<" direct="<<c.direct
             <<" served="<<c.serve<<" odd_visits="<<c.odd_visits
             <<" half_creates="<<c.half_creates<<" half_releases="<<c.half_releases
             <<" stock_units="<<c.stock_units<<'\n';
}
void emit_complete(const std::string& name,const std::string& status,const Complete& s,
                   int repeats){
    std::cout<<"BEGIN "<<name<<' '<<status<<' '<<s.H<<' '<<s.V<<' '<<s.operations<<' '
             <<s.lines<<' '<<repeats<<'\n'<<s.bytes<<"END "<<name<<'\n';
}
int main_input(){
    std::string tag;
    int group=0;
    need(bool(std::cin>>tag>>group)&&1<=group&&group<=256,"synthetic stream header");
    std::set<std::string> seen;
    for(int i=0;i<group;++i){
        std::string name; int K=0;
        need(bool(std::cin>>name>>K)&&good_name(name)&&seen.insert(name).second&&1<=K&&K<=20,"case header");
        if(tag=="Q32_U_NEAREST_V1"){
            int grid=0;
            need(bool(std::cin>>grid)&&2<=grid&&grid<=32,"projection grid");
            std::vector<V> p(K);
            for(auto& v:p)v=read_v();
            const V y=read_v();
            std::array<int,20> cap={};
            for(int j=0;j<K;++j)need(bool(std::cin>>cap[j]),"projection cap record");
            Budget b;
            Counts c;
            const Search z(p,grid,b,c);
            const auto r=z.one(y,cap,b,c);
            emit_rec("N",name,r.d,r.rec);
            emit_trace(name,"nearest",b,c);
        }else{
            int H=0,T=0;
            need(bool(std::cin>>H>>T)&&1<=H&&H<=1000&&2*H<=T&&T<=64000,"render header");
            if(tag=="Q32_U_TAPE_V1"){
                std::vector<Recipe> r;
                for(int j=0;j<H;++j)r.push_back(read_recipe(K,Q));
                Budget b;
                Counts c;
                try{
                    const auto s=fixed_tape(r,K,T,b,c);
                    emit_complete(name,"fixed",s,0);
                    emit_trace(name,"fixed",b,c);
                }catch(const Unavailable& e){
                    std::cout<<"REJECT "<<name<<' '<<e.reason<<'\n';
                    emit_trace(name,e.reason,b,c);
                }
            }else if(tag=="Q32_U_STUDY_V1"){
                int grid=0,oldmode=0;
                Budget b;
                need(bool(std::cin>>grid>>oldmode>>b.fixed_limit[Setup]>>b.fixed_limit[Mix]
                    >>b.fixed_limit[Draw]) &&(grid==16||grid==32)&&(oldmode==0||oldmode==1),"study parameters");
                for(auto x:b.fixed_limit)need(x>=-1,"work limit domain");
                std::vector<V> p(K),y(H);
                for(auto& v:p)v=read_v();
                for(auto& v:y)v=read_v();
                std::vector<Recipe> old_tape;
                if(oldmode)for(int j=0;j<H;++j)old_tape.push_back(read_recipe(K,Q));
                else old_tape=best_pure(p,y);
                Budget safe_b;
                Counts safe_c;
                const Complete old=fixed_tape(old_tape,K,T,safe_b,safe_c);
                const auto z=try_arm(p,y,T,grid,b);
                const auto& r=output_or_old(z,old);
                const auto& show=z.complete?z.chosen:old_tape;
                emit_complete(name,z.status,r,int(show.size()));
                for(int j=0;j<int(show.size());++j)emit_rec("R",name,j,show[j]);
                emit_trace(name,z.status,z.budget,z.counters);
            }else throw std::runtime_error("unknown synthetic stream");
        }
    }
    std::string extra;
    need(!(std::cin>>extra),"unexpected trailing record");
    return 0;
}
} // namespace u32lane

int main() try {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    return u32lane::main_input();
} catch(const u32lane::Unavailable& e){
    std::cerr<<"q32-port: incumbent unavailable: "<<e.reason<<'\n';
    return 2;
} catch(const std::exception& e){
    std::cerr<<"q32-port: "<<e.what()<<'\n';
    return 2;
}
