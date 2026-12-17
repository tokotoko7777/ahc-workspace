// Separate real-format Q20 selective-four fixed-work research. Not for submission.
// 27 U-shaped lanes, full two-lot crossing, shared Q10(even) and Q20 physics.
#pragma GCC optimize("O3")
#include <bits/stdc++.h>

namespace q20pool {
using I64=std::int64_t;
using U64=std::uint64_t;
using I128=__int128_t;
constexpr int N=20, Q=20, q=10, bus=6, MaxLanes=27;
constexpr int Hedges=N*(N-1), Edges=2*Hedges;
enum Phase { Setup, Mix, Draw };
struct Unavailable { std::string reason; };
void need(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Budget {
    std::array<U64,3> ticks={};
    struct CapEvidence {
        int opcode=-1,wall=-1,cell=-1,ops=-1;
        int served=0,poured=0,left=0,split=0,release=0,reset=0,pad=0;
        int reserved_wraps=0,reserved_visits=0;
    } cap;
    // Pure fixed-work accounting. No time source and no timed cutoff.
    void work(Phase p,bool=false){++ticks[p];}
};
struct Counts {
    U64 pair_cache=0, tri_cache=0, query=0, tri=0, cap_reject=0,
        bound_reject=0, bound_value=0, tail_reject=0, lines=0, candidates=0;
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
    std::array<int,4> k={-1,-1,-1,-1}, w={-1,-1,-1,-1};
};
Recipe normalized(std::array<int,3> k,std::array<int,3> w,int n){
    for(int i=0;i<n;++i)for(int j=i+1;j<n;++j) if(k[i]>k[j]){
        std::swap(k[i],k[j]);std::swap(w[i],w[j]);
    }
    return {n,{k[0],k[1],k[2],-1},{w[0],w[1],w[2],-1}};
}
bool before(const Recipe& a,const Recipe& b){
    const auto ord=std::lexicographical_compare_three_way(
        a.k.begin(),a.k.begin()+a.n,b.k.begin(),b.k.begin()+b.n);
    if(ord!=0)return ord<0;
    return std::lexicographical_compare(a.w.begin(),a.w.begin()+a.n,b.w.begin(),b.w.begin()+b.n);
}
struct Pick{I64 d=std::numeric_limits<I64>::max();Recipe rec;};
void valid(const Recipe& r,int K,int grid){
    need(1<=r.n&&r.n<=4,"support arity");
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
    std::array<std::array<int,12>,MaxLanes> path={};
    std::array<Edge,MaxLanes> gateL={},gateR={};
    std::bitset<Edges> initial;
    explicit Shape(Budget& count){
        count.work(Draw);
        for(int r=0;r+1<N;++r)for(int c:{6,13})
            initial.set(edge_index(make_edge(xy(r,c),xy(r+1,c))));
        for(int c=6;c<13;++c)initial.set(edge_index(make_edge(xy(0,c),xy(0,c+1))));
        for(int i=0;i<MaxLanes;++i){
            count.work(Draw);
            const int r=1+2*(i/3),z=i%3;
            const int c0=z==0?5:z==1?7:14,c=z==2?13:6,sign=z==0?-1:1;
            for(int k=0;k<6;++k){
                path[i][k]=xy(r,c0+sign*k);
                path[i][6+k]=xy(r+1,c0+sign*(5-k));
            }
            gateL[i]=make_edge(xy(r,c),path[i][0]);
            gateR[i]=make_edge(xy(r+1,c),path[i][11]);
            for(int j=0;j<11;++j)if(j!=q-1)initial.set(edge_index(e(i,j)));
            initial.set(edge_index(gateR[i]));
        }
        need(initial.count()==342,"initial wall shape");
    }
    Edge e(int i,int j) const{
        need(0<=i&&i<MaxLanes&&0<=j&&j<11,"inner U path edge");
        return make_edge(path[i][j],path[i][j+1]);
    }
};
struct Lane {
    int a=0,b=-1,lot=0,color=-1;
    bool h=false;
    int full() const{return std::max(0,b-a+1);}
    int stock() const{return 2*full()+int(h);}
};
struct Action {int op,a,b=-1;};
struct Load {int offset,tag,color,slot;};
struct Dose {int tag,color,slot,units;};
struct Keep {int color,tag,slot,units;};
struct Cup {
    int begin=0,attach=-1,serve=0;
    Recipe recipe;
    std::vector<Dose> draws;
    std::vector<int> retired;
    std::vector<Keep> left;
};
struct Motion {
    int mixed=0,direct=0,w=0,retired=0,first=0,reload=0,peak=0,max_wrap=0,four=0,support=0;
    int left=0,split=0,release=0,reset=0,pad=0,visits=0,mixed_pours=0;
    int half_made=0,half_used=0;
};
struct Finished {
    std::string bytes;
    int H=0,V=0,O=0,ending_units=0,conservative_O=0;
    Motion m;
    std::vector<Load> loads;
    std::vector<Cup> trace;
};
enum Wall { Left,Split,Release,Reset,Padding };

class Pool {
  public:
    Pool(int K_,int H_,int T_,int n_,Budget& work,int pad):
      count(work),shape(count),open(shape.initial),K(K_),H(H_),T(T_),S(n_) {
        need(1<=K&&K<=20&&1<=H&&H<=1000&&2*H<=T&&T<=64000&&
             1<=S&&S<=MaxLanes&&0<=pad&&pad<=T+1,"fixed domain");
        active.fill(-1);
        ops.reserve(std::min(T,2*H+22*H+3*K+pad));
        trace.reserve(H);
        loads.reserve(H+K);
        // Two mutually isolated dry cells outside every productive component.
        // Synthetic-only padding exercises exact output cap, never a solver move.
        const auto sp=make_edge(xy(19,0),xy(19,1));
        for(int i=0;i<pad;++i)flip(sp,!opened(sp),Padding);
    }

    void one(const Recipe& r){
        count.work(Draw);
        valid(r,K,Q);
        need(int(trace.size())<H,"too many deliveries");
        Cup cup;
        cup.begin=int(ops.size());
        cup.recipe=r;
        for(int i=0;i<r.n;++i)delivered[r.k[i]]+=r.w[i];
        if(r.n==1){
            pour(bus,r.k[0]);
            ++m.direct;
        }else{
            ++m.mixed;m.four+=(r.n==4);m.support+=r.n;
            int nwrap=0;
            for(int i=0;i<r.n;++i) {
                const int c=r.k[i],d=r.w[i],old=active[c];
                if(old<0){
                    const int new_id=load(c);
                    active[c]=new_id;
                    cup.draws.push_back({s[new_id].lot,c,new_id,d});
                }else if(d<=s[old].stock()){
                    cup.draws.push_back({s[old].lot,c,old,d});
                }else{
                    const int r0=s[old].stock();
                    need(r0>0,"assigned slot empty");
                    cup.draws.push_back({s[old].lot,c,old,r0});
                    // Cannot reuse the old slot during this cup. The old stock
                    // will enter the collector only after all preparation.
                    const int new_id=load(c);
                    active[c]=new_id;
                    cup.draws.push_back({s[new_id].lot,c,new_id,d-r0});
                    ++nwrap;
                }
            }
            m.w+=nwrap;
            m.max_wrap=std::max(m.max_wrap,nwrap);
            m.visits+=int(cup.draws.size());
            int peak=0;
            for(int i=0;i<S;++i)peak+=(s[i].lot!=0);
            need(peak<=K+r.n&&peak<=S,"pre-cup slot bound");
            m.peak=std::max(m.peak,peak);
            std::array<Attach,16> pending={};
            int n=0;
            for(const auto& x:cup.draws)prepare(x.slot,x.units,pending,n);
            need(n<=14,"proved pending-attachment bound");
            cup.attach=int(ops.size());
            for(int i=0;i<n;++i)flip(pending[i].e,true,pending[i].type);
        }
        cup.serve=int(ops.size());
        append({2,bus});
        for(int i=0;i<S;++i){
            if(s[i].lot && !s[i].stock()) {
                cup.retired.push_back(s[i].lot);
                if(active[s[i].color]==i)active[s[i].color]=-1;
                s[i].color=-1;
                s[i].lot=0;
            }
        }
        m.retired+=int(cup.retired.size());
        int leftovers=0;
        for(int i=0;i<S;++i)leftovers+=(s[i].lot!=0);
        for(int k=0;k<K;++k)if(active[k]>=0){
            const int i=active[k];
            need(s[i].color==k&&s[i].lot!=0&&s[i].stock()>0&&s[i].stock()<Q,
                 "ending color slot/stock");
            cup.left.push_back({k,s[i].lot,i,s[i].stock()});
        }
        need(leftovers==int(cup.left.size()),"multiple live lots after a cup");
        trace.push_back(std::move(cup));
    }

    Finished finish(){
        count.work(Draw);
        need(int(trace.size())==H,"incomplete candidate cannot be serialized");
        int stock=0,bits=0,remain=0;
        std::array<int,20> tail={};
        for(int c=0;c<K;++c)if(active[c]>=0){
            const auto& l=s[active[c]];
            stock+=l.stock();bits+=int(l.h);++remain;
            tail[c]=l.stock();
        }
        for(int c=0;c<K;++c)
            need(Q*poured[c]==delivered[c]+tail[c],"per-color supply/demand conservation");
        need((V-H)*Q==stock && 0<=V-H&&V-H<K && m.mixed_pours==m.retired+remain,
             "material/leftover ledger");
        need(m.w<=m.retired&&m.retired<=m.mixed,"whole trajectory batch count");
        need(m.half_made-m.half_used==bits&&bits<=K&&m.half_made+m.half_used<=2*m.mixed+2*m.four+2*m.w,
             "whole trajectory half count");
        need(m.support<=3*m.mixed+m.four&&m.visits==m.support+m.w&&m.left<=2*m.visits-m.retired&&
             m.split<=5*m.half_made&&m.release==m.half_used&&m.reset<=3*m.reload&&m.reload<=m.mixed,
             "per-kind wall count");
        const int bound=2*H+15*m.mixed+8*m.four+3*K+7*m.w;
        need(int(ops.size())==H+V+m.left+m.split+m.release+m.reset+m.pad&&
             int(ops.size())<=bound+m.pad && int(ops.size())<=T,"operation bound");
        // Budget failure always occurs against the real operation stream
        // before a candidate is materialized. There is no partial stdout.
        std::ostringstream out;
        for(int r=0;r<N;++r){
            count.work(Draw);
            for(int c=0;c+1<N;++c)
                out<<int(!shape.initial.test(edge_index(make_edge(xy(r,c),xy(r,c+1)))))<<(c+2==N?'\n':' ');
        }
        for(int r=0;r+1<N;++r){
            count.work(Draw);
            for(int c=0;c<N;++c)
                out<<int(!shape.initial.test(edge_index(make_edge(xy(r,c),xy(r+1,c)))))<<(c+1==N?'\n':' ');
        }
        for(auto a:ops){
            count.work(Draw);
            out<<a.op<<' '<<a.a/N<<' '<<a.a%N;
            if(a.op==1)out<<' '<<a.b;
            if(a.op==4)out<<' '<<a.b/N<<' '<<a.b%N;
            out<<'\n';
        }
        return {out.str(),H,V,int(ops.size()),stock,bound,m,std::move(loads),std::move(trace)};
    }

  private:
    struct Attach {Edge e;Wall type;};
    Budget& count;
    Shape shape;
    std::bitset<Edges> open;
    std::array<Lane,MaxLanes> s={};
    std::bitset<MaxLanes> used;
    std::array<int,20> active={},poured={},delivered={};
    std::vector<Action> ops;
    std::vector<Load> loads;
    std::vector<Cup> trace;
    int K,H,T,S,V=0,tag=1;
    Motion m;

    bool opened(Edge e) const{return open.test(edge_index(e));}
    void append(Action a,int wall=-1) {
        count.work(Draw);
        if(int(ops.size())>=T){
            count.cap={a.op,wall,a.a,int(ops.size()),int(trace.size()),V,
                       m.left,m.split,m.release,m.reset,m.pad,m.w,m.visits};
            throw Unavailable{"operation_cap"};
        }
        ops.push_back(a);
    }
    void flip(Edge e,bool to,Wall why){
        need(opened(e)!=to,"redundant wall");
        append({4,e.u,e.v},int(why));open.set(edge_index(e),to);
        if(why==Left)++m.left;
        else if(why==Split)++m.split;
        else if(why==Release)++m.release;
        else if(why==Reset)++m.reset;
        else ++m.pad;
    }
    void pour(int i,int c){
        need(0<=c&&c<K,"pour color");
        append({1,i,c});
        ++V;++poured[c];
    }
    int load(int c){
        count.work(Draw);
        int i=0;
        while(i<S && s[i].lot)++i;
        if(i==S)throw Unavailable{"insufficient_slots"};
        need(!s[i].stock(),"unused slot still has material");
        const int was=m.reset;
        const auto g=shape.gateL[i],edge_q=shape.e(i,q-1);
        if(opened(g))flip(g,false,Reset);
        if(opened(edge_q))flip(edge_q,false,Reset);
        for(int j=0;j<11;++j)if(j!=q-1&&!opened(shape.e(i,j)))flip(shape.e(i,j),true,Reset);
        need(m.reset-was<=(used.test(i)?3:0),"slot reset wall count");
        if(used.test(i))++m.reload;else ++m.first;
        used.set(i);
        s[i]={0,q-1,tag++,c,false};
        loads.push_back({int(ops.size()),s[i].lot,c,i});
        pour(shape.path[i][0],c);
        ++m.mixed_pours;
        return i;
    }
    void prepare(int i,int d,std::array<Attach,16>& wait,int& n){
        count.work(Draw);
        auto& u=s[i];
        need(0<d&&d<=u.stock(),"draw crosses an unpartitioned lot");
        const auto attach=[&](Edge e,Wall kind){
            need(n<int(wait.size()),"too many pending doses");
            wait[n++]={e,kind};
        };
        if(d%2) {
            if(u.h){
                attach(shape.e(i,u.b+1),Release);
                u.h=false;
                ++m.half_used;
            }else{
                const int b=u.b;
                need(u.a<=b&&b+2<12,"dry tail invariant");
                flip(shape.e(i,b+1),false,Split);
                if(u.a<b)flip(shape.e(i,b-1),false,Split);
                flip(shape.e(i,b),true,Split);
                flip(shape.e(i,b),false,Split);
                attach(shape.e(i,b+1),Split);
                --u.b;u.h=true;
                ++m.half_made;
            }
        }
        const int part=d/2;
        need(part<=u.full(),"insufficient coarse cells");
        if(part){
            const int end=u.a+part-1;
            if(end<u.b)flip(shape.e(i,end),false,Left);
            attach(u.a?shape.e(i,u.a-1):shape.gateL[i],Left);
            u.a+=part;
        }
    }
};

Finished render(const std::vector<Recipe>& tape,int K,int T,int slots,Budget& work,int pad=0){
    Pool p(K,int(tape.size()),T,slots,work,pad);
    for(const auto& r:tape)p.one(r);
    return p.finish();
}
std::vector<Recipe> direct_tape(const std::vector<V>& colors,const std::vector<V>& y){
    std::vector<Recipe> out;
    for(V t:y){
        int k=0;
        auto d=std::numeric_limits<I64>::max();
        for(int i=0;i<int(colors.size());++i){
            const V z=colors[i]-t;
            const I64 e=dot(z,z);
            if(e<d){d=e;k=i;}
        }
        out.push_back(pure(k,Q));
    }
    return out;
}
std::vector<Recipe> nearest_tape(const std::vector<V>& colors,const std::vector<V>& y,
                                int grid,Budget& b,Counts& p){
    need(grid==10||grid==20,"comparison grid");
    const Search index(colors,grid,b,p);
    std::array<int,20> caps={};caps.fill(grid);
    std::vector<Recipe> out;out.reserve(y.size());
    for(V v:y){
        auto rec=index.one(v,caps,b,p).rec;
        for(int i=0;i<rec.n;++i)rec.w[i]*=Q/grid;
        out.push_back(rec);
    }
    return out;
}
struct Outcome {
    std::optional<Finished> raw;
    std::string status="unknown";
    Budget b;
    Counts s;
};
Outcome study(const std::vector<V>& colors,const std::vector<V>& y,int T,int grid,int pad){
    Outcome out;
    try{
        const auto tape=nearest_tape(colors,y,grid,out.b,out.s);
        out.raw=render(tape,int(colors.size()),T,MaxLanes,out.b,pad);
        out.status="complete";
    }catch(const Unavailable& e){out.status=e.reason;}
    catch(const std::runtime_error&){out.raw.reset();out.status="candidate_invalid";}
    return out;
}
// Only use the candidate if complete and in-cap. No score-based adoption in
// this artificial study. Caller-provided completed old output is immutable.
const Finished& chosen(const Outcome& fresh,const Finished& old){
    return fresh.raw?*fresh.raw:old;
}

Recipe read_recipe(int K){
    Recipe x;
    need(bool(std::cin>>x.n)&&1<=x.n&&x.n<=3,"invalid recipe");
    for(int j=0;j<x.n;++j)need(bool(std::cin>>x.k[j]>>x.w[j]),"recipe field");
    valid(x,K,Q);
    return x;
}
bool good_name(const std::string& v){
    return !v.empty()&&v.size()<=64&&std::all_of(v.begin(),v.end(),[](unsigned char a){
        return std::isalnum(a)||a=='_'||a=='-';
    });
}
void trace_stats(const std::string& name,const std::string& status,const Budget& b,const Counts& p){
    std::cerr<<"Q20_U "<<name<<" status="<<status<<" setup="<<b.ticks[Setup]
             <<" mix="<<b.ticks[Mix]<<" draw="<<b.ticks[Draw]
             <<" queries="<<p.query<<" candidates="<<p.candidates<<" tri="<<p.tri
             <<" bound_values="<<p.bound_value<<" cap_reject="<<p.cap_reject
             <<" pair_cache="<<p.pair_cache<<" tri_cache="<<p.tri_cache<<'\n';
}
void report(const std::string& name,const std::string& status,const Finished& x){
    const auto& m=x.m;
    std::cout<<"BEGIN "<<name<<' '<<status<<' '<<x.H<<' '<<x.V<<' '<<x.O<<' '
             <<39+x.O<<' '<<x.loads.size()<<' '<<x.trace.size()<<' '<<x.ending_units
             <<' '<<x.conservative_O<<' '<<m.pad<<'\n'<<x.bytes<<"END "<<name<<'\n';
    for(const auto& a:x.loads)std::cout<<"LOAD "<<name<<' '<<a.offset<<' '<<a.tag<<' '<<a.color<<' '<<a.slot<<'\n';
    for(int i=0;i<int(x.trace.size());++i){
        const auto& t=x.trace[i];
        std::cout<<"CUP "<<name<<' '<<i<<' '<<t.begin<<' '<<t.attach<<' '<<t.serve<<' '
                 <<t.recipe.n<<' '<<t.draws.size()<<' '<<t.retired.size()<<' '<<t.left.size();
        for(int j=0;j<t.recipe.n;++j)std::cout<<' '<<t.recipe.k[j]<<' '<<t.recipe.w[j];
        for(const auto& d:t.draws)std::cout<<' '<<d.tag<<' '<<d.color<<' '<<d.slot<<' '<<d.units;
        for(int k:t.retired)std::cout<<' '<<k;
        for(const auto& k:t.left)std::cout<<' '<<k.color<<' '<<k.tag<<' '<<k.slot<<' '<<k.units;
        std::cout<<'\n';
    }
    std::cout<<"MOTION "<<name<<' '<<m.mixed<<' '<<m.direct<<' '<<m.w<<' '<<m.retired<<' '
             <<m.first<<' '<<m.reload<<' '<<m.peak<<' '<<m.max_wrap<<' '
             <<m.left<<' '<<m.split<<' '<<m.release<<' '<<m.reset<<' '<<m.visits<<' '
             <<m.mixed_pours<<' '<<m.half_made<<' '<<m.half_used<<'\n';
}

int streams(){
    std::string tag;
    int C=0;
    need(bool(std::cin>>tag>>C)&&1<=C&&C<=256,"artificial header");
    need(tag=="Q20_WRAP_TAPE_V1"||tag=="Q20_WRAP_STUDY_V1","artificial stream tag");
    std::set<std::string> used;
    for(int z=0;z<C;++z){
        std::string name;int K=0,H=0,T=0;
        need(bool(std::cin>>name>>K>>H>>T)&&good_name(name)&&used.insert(name).second&&
             1<=K&&K<=20&&1<=H&&H<=1000&&2*H<=T&&T<=64000,"artificial case header");
        if(tag=="Q20_WRAP_TAPE_V1"){
            int slots=0,pad=0;
            need(bool(std::cin>>slots>>pad)&&1<=slots&&slots<=MaxLanes&&0<=pad&&pad<=T+1,
                 "synthetic slots/padding");
            std::vector<Recipe> tape;
            for(int i=0;i<H;++i)tape.push_back(read_recipe(K));
            Budget b;
            try {
                const auto x=render(tape,K,T,slots,b,pad);
                report(name,"fixed",x);
                trace_stats(name,"fixed",b,Counts{});
            }catch(const Unavailable& e){
                std::cout<<"REJECT "<<name<<' '<<e.reason<<'\n';
                trace_stats(name,e.reason,b,Counts{});
            }
        }else{
            int grid=0,pad=0,oldmode=0;
            need(bool(std::cin>>grid>>pad>>oldmode)&&(grid==10||grid==20)&&
                 0<=pad&&pad<=T+1&&(oldmode==0||oldmode==1),"artificial study header");
            std::vector<V> colors(K),y(H);
            for(auto& v:colors)v=read_v();
            for(auto& v:y)v=read_v();
            std::vector<Recipe> seed;
            if(oldmode)for(int i=0;i<H;++i)seed.push_back(read_recipe(K));
            else seed=direct_tape(colors,y);
            Budget safe;
            const Finished old=render(seed,K,T,MaxLanes,safe,0);
            const auto out=study(colors,y,T,grid,pad);
            report(name,out.status,chosen(out,old));
            trace_stats(name,out.status,out.b,out.s);
        }
    }
    std::string trailing;
    need(!(std::cin>>trailing),"trailing tokens");
    return 0;
}
// Insert inside q20pool after read_recipe/good_name. Artificial-only.
using U128=__uint128_t;
using Quad=std::array<int,4>;
struct FourCounts {
    U64 quads=0,abands=0,a_reject=0,as=0,b_reject=0,lines=0,points=0;
};
V cross4(V a,V b){
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
I128 len4(V a){return I128(a.x)*a.x+I128(a.y)*a.y+I128(a.z)*a.z;}
Interval proj4(V w,V v,V u,int lo,int hi,I64 cut,Counts& c,Budget& b){
    const I64 uu=dot(u,u),vv=dot(v,v),wv=dot(w,v),ww=dot(w,w);
    const I64 vu=dot(v,u),wu=dot(w,u);
    if(!uu)return interval(vv,wv,ww,lo,hi,cut,c,b);
    return interval(I128(vv)*uu-I128(vu)*vu,I128(wv)*uu-I128(vu)*wu,
                    I128(ww)*uu-I128(wu)*wu,lo,hi,I128(cut)*uu,c,b);
}

std::vector<Quad> full4(int K){
    std::vector<Quad> qv;
    for(int a=0;a<K;++a)for(int b=a+1;b<K;++b)
        for(int c=b+1;c<K;++c)for(int d=c+1;d<K;++d)qv.push_back({a,b,c,d});
    return qv;
}
std::vector<Quad> local4(const std::vector<V>& p,V y,const Recipe& seed){
    const int K=int(p.size());
    if(K<4)return {};
    std::vector<int> ids(K);
    std::iota(ids.begin(),ids.end(),0);
    std::sort(ids.begin(),ids.end(),[&](int i,int j){
        return std::pair{dot(p[i]-y,p[i]-y),i}<std::pair{dot(p[j]-y,p[j]-y),j};
    });
    std::array<int,3> anchor={-1,-1,-1};
    int n=seed.n;
    need(1<=n&&n<=3,"old recipe arity");
    std::copy_n(seed.k.begin(),n,anchor.begin());
    for(int i:ids){
        if(n==3)break;
        if(std::find(anchor.begin(),anchor.end(),i)==anchor.end())anchor[n++]=i;
    }
    std::vector<Quad> out;
    for(int i=0;i<K;++i)if(std::find(anchor.begin(),anchor.end(),i)==anchor.end()){
        Quad z={anchor[0],anchor[1],anchor[2],i};
        std::sort(z.begin(),z.end());out.push_back(z);
    }
    const int m=std::min(K,6);
    for(int a=0;a<m;++a)for(int b=a+1;b<m;++b)
        for(int c=b+1;c<m;++c)for(int d=c+1;d<m;++d){
            Quad z={ids[a],ids[b],ids[c],ids[d]};
            std::sort(z.begin(),z.end());out.push_back(z);
        }
    std::sort(out.begin(),out.end());
    out.erase(std::unique(out.begin(),out.end()),out.end());
    need(out.size()<=32,"fixed local catalogue");
    return out;
}

Pick nearest4(const std::vector<V>& p,V y,Pick best,const std::vector<Quad>& supports,
              Budget& lim,Counts& work,FourCounts& c){
    // Equal-distance four never replaces the complete three-colour reference.
    // Inside the strict-improvement four class use the old index/weight tie key.
    if(!best.d)return best;
    for(const auto& ids:supports){
        ++c.quads;lim.work(Mix);
        const auto [i,j,k,l]=ids;
        const V base=(p[l]-y)*Q,A=p[i]-p[l],B=p[j]-p[l],C=p[k]-p[l];
        const V normal=cross4(B,C);
        const I128 norm=len4(normal);
        Interval ar;
        if(norm){
            const I128 u=dot(normal,A),w=dot(normal,base);
            ar=interval(u*u,u*w,w*w,1,Q-3,I128(best.d)*norm,work,lim);
        }else{
            const V span=dot(B,B)?B:C;
            ar=proj4(base,A,span,1,Q-3,best.d,work,lim);
        }
        ++c.abands;
        if(ar.lo>ar.hi){++c.a_reject;continue;}
        const auto cc=dot(C,C);
        for(int a=ar.lo;a<=ar.hi;++a){
            const V wa=base+A*a;
            ++c.as;
            const auto br=proj4(wa,B,C,1,Q-a-2,best.d,work,lim);
            if(br.lo>br.hi){++c.b_reject;continue;}
            for(int b=br.lo;b<=br.hi;++b){
                ++c.lines;lim.work(Mix);
                const V wab=wa+B*b;
                const auto nearest=line(wab,C,cc,1,Q-a-b-1);
                const auto try_c=[&](int z){
                    ++c.points;lim.work(Mix);
                    const V t=wab+C*z;
                    const auto square=dot(t,t);
                    const Recipe cand={4,ids,{a,b,z,Q-a-b-z}};
                    if(square<best.d||(square==best.d&&best.rec.n==4&&before(cand,best.rec))){
                        best={square,cand};
                    }
                };
                if(nearest.n)try_c(nearest.a);
                if(nearest.n==2)try_c(nearest.b);
            }
        }
    }
    valid(best.rec,int(p.size()),Q);
    return best;
}

} // namespace q20pool


// Included by the byte-pinned assembler, not a timed production submission.
namespace q20fixed {
using namespace q20pool;

I64 cmy_token(){
    std::string s;
    need(bool(std::cin>>s)&&s.size()==7&&(s[0]=='0'||s[0]=='1')&&s[1]=='.',
         "need official five-decimal CMY");
    I64 x=s[0]-'0';
    for(int j=2;j<7;++j){
        need('0'<=s[j]&&s[j]<='9',"invalid CMY digit");
        x=10*x+s[j]-'0';
    }
    need(0<=x&&x<=100000,"CMY outside [0,1]");
    return x;
}
V texel(){return {cmy_token(),cmy_token(),cmy_token()};}

void audit_trace(const Finished& x,const Outcome& trial,int grid,int K,int T,int D) {
    const auto& m=x.m;
    const auto& b=trial.b;
    const auto& s=trial.s;
    std::cerr<<"Q20_FIXED status="<<trial.status
             <<" output="<<(trial.raw?"candidate":"pure_fallback")
             <<" grid="<<grid<<" K="<<K<<" H="<<x.H<<" T="<<T<<" D="<<D
             <<" V="<<x.V<<" O="<<x.O<<" end="<<x.ending_units
             <<" bound="<<x.conservative_O<<" loads="<<x.loads.size()
             <<" cups="<<x.trace.size()<<" slots=27"
             <<" wraps="<<m.w<<" retired="<<m.retired<<" max_wrap="<<m.max_wrap
             <<" max_slots="<<m.peak<<" mixed="<<m.mixed<<" direct="<<m.direct
             <<" first_slots="<<m.first<<" reused_slots="<<m.reload
             <<" left="<<m.left<<" split="<<m.split<<" release="<<m.release<<" reset="<<m.reset
             <<" visits="<<m.visits<<" mixed_pours="<<m.mixed_pours
             <<" half_made="<<m.half_made<<" half_used="<<m.half_used
             <<" pad="<<m.pad<<'\n';
    std::cerr<<"WORK setup="<<b.ticks[Setup]<<" mix="<<b.ticks[Mix]<<" draw="<<b.ticks[Draw]
             <<" queries="<<s.query<<" candidates="<<s.candidates<<" tri="<<s.tri
             <<" lines="<<s.lines<<" bound_values="<<s.bound_value
             <<" cap_reject="<<s.cap_reject<<" bound_reject="<<s.bound_reject
             <<" tail_reject="<<s.tail_reject<<" pair_cache="<<s.pair_cache
             <<" tri_cache="<<s.tri_cache<<" clock_probes=0\n";
    const auto& h=b.cap;
    std::cerr<<"CAP opcode="<<h.opcode<<" wall="<<h.wall<<" cell="<<h.cell
             <<" O="<<h.ops<<" H="<<h.served<<" V="<<h.poured
             <<" left="<<h.left<<" split="<<h.split<<" release="<<h.release
             <<" reset="<<h.reset<<" pad="<<h.pad
             <<" reserved_wraps="<<h.reserved_wraps<<" reserved_visits="<<h.reserved_visits<<'\n';
    for(const auto& a:x.loads)
        std::cerr<<"LOAD "<<a.offset<<' '<<a.tag<<' '<<a.color<<' '<<a.slot<<'\n';
    for(int j=0;j<int(x.trace.size());++j){
        const auto& t=x.trace[j];
        std::cerr<<"CUP "<<j<<' '<<t.begin<<' '<<t.attach<<' '<<t.serve<<' '
                 <<t.recipe.n<<' '<<t.draws.size()<<' '<<t.retired.size()<<' '<<t.left.size();
        for(int i=0;i<t.recipe.n;++i)std::cerr<<' '<<t.recipe.k[i]<<' '<<t.recipe.w[i];
        for(const auto& a:t.draws)
            std::cerr<<' '<<a.tag<<' '<<a.color<<' '<<a.slot<<' '<<a.units;
        for(int a:t.retired)std::cerr<<' '<<a;
        for(const auto& a:t.left)
            std::cerr<<' '<<a.color<<' '<<a.tag<<' '<<a.slot<<' '<<a.units;
        std::cerr<<'\n';
    }
}

} // namespace q20fixed

// Q20 support-4 real-format, fixed-work, unsubmitted research entry.
namespace q20fourfixed {
using namespace q20pool;

struct Foot {
    int H=0,V=0,M=0,F=0,B=0,E=0,peak=0,pending=0,reuse=0;
    int left=0,split=0,release=0,low=0,high=0;
};

Foot full_foot(const std::vector<Recipe>& tape,int K){
    Foot f;
    f.H=int(tape.size());
    std::array<int,MaxLanes> volume={};
    std::array<int,20> active={},poured={},supplied={};
    std::bitset<MaxLanes> used;
    active.fill(-1);
    for(const auto& rec:tape){
        valid(rec,K,Q);
        for(int i=0;i<rec.n;++i)supplied[rec.k[i]]+=rec.w[i];
        if(rec.n==1){++f.V;++poured[rec.k[0]];continue;}
        ++f.M;f.F+=(rec.n==4);
        std::array<int,8> slot={},pigment={},amount={};
        int n=0;
        const auto store_draw=[&](int c,int j,int u){
            need(0<=n&&n<8&&0<u&&u<=volume[j],"dry dose capacity");
            pigment[n]=c;slot[n]=j;amount[n++]=u;
        };
        for(int i=0;i<rec.n;++i){
            const int c=rec.k[i];
            int u=rec.w[i],old=active[c];
            if(old>=0){
                need(0<volume[old]&&volume[old]<Q,"dry old lot");
                if(u<=volume[old]){store_draw(c,old,u);continue;}
                store_draw(c,old,volume[old]);u-=volume[old];++f.B;
            }
            int j=0;
            while(j<MaxLanes&&volume[j])++j;
            need(j<MaxLanes,"dry no spare slot");
            f.reuse+=used.test(j);
            used.set(j);volume[j]=Q;active[c]=j;
            ++f.V;++poured[c];
            store_draw(c,j,u);
        }
        const int peak=int(std::count_if(volume.begin(),volume.end(),[](int x){return x>0;}));
        need(peak<=K+rec.n,"dry peak legality");
        f.peak=std::max(f.peak,peak);
        int pending=0;
        for(int d=0;d<n;++d){
            const int j=slot[d],c=pigment[d],u=amount[d],r=volume[j];
            int coarse=r/2;
            if(u%2){
                ++pending;
                if(r%2)++f.release;
                else {f.split+=4+(coarse>1);--coarse;}
            }
            const int part=u/2;
            need(0<u&&u<=r&&part<=coarse,"dry component amount");
            if(part){++pending;f.left+=1+(part<coarse);}
            volume[j]-=u;
            if(!volume[j]){
                ++f.E;
                if(active[c]==j)active[c]=-1;
            }
        }
        need(pending<=14,"dry pending upper");
        f.pending=std::max(f.pending,pending);
    }
    for(int c=0;c<K;++c){
        const int remain=active[c]>=0?volume[active[c]]:0;
        need(Q*poured[c]==supplied[c]+remain&&0<=remain&&remain<Q,"dry per-color supply");
    }
    f.low=f.H+f.V+f.left+f.split+f.release;
    f.high=f.low+3*f.reuse;
    need(f.H<=f.V&&f.V-f.H<K&&f.B<=f.E&&f.E<=f.M&&f.reuse<=f.E,"dry whole tape");
    return f;
}

int pending_high(const Finished& f){
    int z=0;
    for(const auto& t:f.trace)if(t.attach>=0)z=std::max(z,t.serve-t.attach);
    return z;
}
void check_exact(const Foot& f,const Finished& x,int T){
    const auto& m=x.m;
    need(x.H==f.H&&x.V==f.V&&m.mixed==f.M&&m.four==f.F&&m.w==f.B&&m.retired==f.E&&
         m.peak==f.peak&&m.reload==f.reuse&&m.left==f.left&&m.split==f.split&&m.release==f.release&&
         pending_high(x)==f.pending&&m.reset>=0&&x.O==f.low+m.reset&&
         x.O<=f.high&&x.O<=T&&x.O<=x.conservative_O&&m.pad==0,"dry prediction vs exact walls");
}
I64 squared_four(const std::vector<V>& p,V y,const Recipe& r){
    V z=y*(-Q);
    for(int i=0;i<r.n;++i)z=z+p[r.k[i]]*r.w[i];
    return dot(z,z);
}
constexpr I64 RootScale=1000000000000LL;
struct Roots {I128 low=0,hi=0;};
Roots roots_of(I64 squared){
    const U128 test=U128(squared)*RootScale*RootScale;
    U64 lo=0,hi=U64(1)<<63;
    need(U128(hi)*hi>test,"sqrt domain");
    while(hi-lo>1){
        const U64 m=lo+(hi-lo)/2;
        if(U128(m)*m<=test)lo=m;else hi=m;
    }
    return {I128(lo),I128(lo)+(U128(lo)*lo!=test)};
}
std::pair<I64,I64> full_cost(Roots r,int H,int V0,int D){
    constexpr I64 d=200*RootScale;
    const I64 mat=1+I64(D)*(V0-H);
    return {mat+I64((r.low+d/2)/d),mat+I64((r.hi+d/2-(r.low!=r.hi))/d)};
}
U64 fnv_board(const std::string& s) {
    U64 f=14695981039346656037ULL;
    for(unsigned char ch:s){f^=ch;f*=1099511628211ULL;}
    return f;
}

struct Proposal {
    int i;I64 orig;
    Pick answer;
    std::size_t catalogue=0;
    FourCounts work;
    U64 bound=0;
};
struct Try {
    int p=0,changes=0;
    const char* reason="empty";
    Foot foot;
    std::pair<I64,I64> cost={-1,-1};
    int O=-1,reset=-1;
    U64 fnv=0,draw=0;
    Budget::CapEvidence cap;
};
void try_line(const Try& a){
    const auto& f=a.foot;
    const auto& x=a.cap;
    std::cerr<<"TRY4 prefix="<<a.p<<" changes="<<a.changes<<" reason="<<a.reason
             <<" V="<<f.V<<" M="<<f.M<<" F="<<f.F<<" B="<<f.B<<" E="<<f.E
             <<" peak="<<f.peak<<" pending="<<f.pending<<" reuse="<<f.reuse
             <<" left="<<f.left<<" split="<<f.split<<" release="<<f.release
             <<" lower="<<f.low<<" upper="<<f.high<<" cost_lo="<<a.cost.first
             <<" cost_hi="<<a.cost.second<<" exact_O="<<a.O<<" reset="<<a.reset
             <<" board_fnv="<<a.fnv<<" draw="<<a.draw
             <<" cap_opcode="<<x.opcode<<" cap_wall="<<x.wall<<" cap_cell="<<x.cell
             <<" cap_O="<<x.ops<<" cap_H="<<x.served<<" cap_V="<<x.poured
             <<" cap_left="<<x.left<<" cap_split="<<x.split<<" cap_release="<<x.release
             <<" cap_reset="<<x.reset<<" cap_wraps="<<x.reserved_wraps
             <<" cap_visits="<<x.reserved_visits<<'\n';
}
void print_recipe4(const Recipe& r){
    std::cerr<<' '<<r.n;
    for(int j=0;j<r.n;++j)std::cerr<<' '<<r.k[j]<<' '<<r.w[j];
}
int run(int argc,char** argv){
    need(argc==3&&std::string_view(argv[1])=="--max-cups","usage: q20_four_fixed --max-cups 0|64|256|512|1000");
    const std::string_view m=argv[2];
    need(m=="0"||m=="64"||m=="256"||m=="512"||m=="1000","only frozen arm caps");
    const int max_cups=m=="0"?0:m=="64"?64:m=="256"?256:m=="512"?512:1000;
    int n=0,K=0,H=0,T=0,D=0;
    need(bool(std::cin>>n>>K>>H>>T>>D)&&n==20&&1<=K&&K<=20&&
         1<=H&&H<=1000&&2*H<=T&&T<=64000&&10<=D&&D<=10000,"fixed scoreboard input domain");
    std::vector<V> p(K),y(H);
    for(auto& a:p)a=q20fixed::texel();
    for(auto& a:y)a=q20fixed::texel();
    std::string extra;
    need(!(std::cin>>extra),"excess input");
    Budget pure_budget;
    const Finished pure_result=render(direct_tape(p,y),K,T,MaxLanes,pure_budget,0);
    Outcome old;
    std::vector<Recipe> base_tape;
    std::string_view state="baseline_unavailable";
    try{
        base_tape=nearest_tape(p,y,20,old.b,old.s);
        old.raw=render(base_tape,K,T,MaxLanes,old.b,0);
        check_exact(full_foot(base_tape,K),*old.raw,T);
        old.status="complete";
    }catch(const Unavailable& e){
        old.raw.reset();old.status=e.reason;
    }catch(const std::runtime_error&){
        old.raw.reset();old.status="candidate_invalid";
    }
    const auto& base=chosen(old,pure_result);
    std::pair<I64,I64> base_cost={-1,-1},best_cost={-1,-1};
    std::vector<Proposal> props;
    std::vector<Try> tried;
    Counts dot_work;Budget four_work;
    std::optional<Finished> best_result;
    int best_prefix=0,best_changes=0;
    if(old.raw){
        state="retained";
        try{
            std::vector<int> order(H);
            std::iota(order.begin(),order.end(),0);
            std::vector<I64> d3(H);
            std::vector<Roots> orig(H);
            Roots total;
            for(int i=0;i<H;++i){
                d3[i]=squared_four(p,y[i],base_tape[i]);orig[i]=roots_of(d3[i]);
                total.low+=orig[i].low;total.hi+=orig[i].hi;
            }
            base_cost=best_cost=full_cost(total,H,base.V,D);
            std::sort(order.begin(),order.end(),[&](int a,int b){return std::pair{-d3[a],a}<std::pair{-d3[b],b};});
            for(int r=0;r<std::min(max_cups,H)&&d3[order[r]]>0;++r){
                const int i=order[r];auto cat=local4(p,y[i],base_tape[i]);
                FourCounts c;const auto prev=dot_work.bound_value;
                const auto x=nearest4(p,y[i],{d3[i],base_tape[i]},cat,four_work,dot_work,c);
                props.push_back({i,d3[i],x,cat.size(),c,dot_work.bound_value-prev});
            }

            // Ascending powers of two plus the last actual checked prefix if truncated.
            // All packages are compared to the immutable three-color reference, not last accepted.
            std::vector<int> schedule;
            if(!props.empty()){
                for(int j=1;j<int(props.size());j*=2)schedule.push_back(j);
                schedule.push_back(int(props.size()));
            }
            auto trial_tape=base_tape;
            int next=0,changes=0,seen=0;
            for(int cap0:schedule){
                Try tr;tr.p=cap0;
                while(next<cap0){
                    const auto& x=props[next++];
                    if(x.answer.d>=x.orig)continue;
                    need(x.answer.rec.n==4,"unchanged old support");
                    trial_tape[x.i]=x.answer.rec;
                    const auto to=roots_of(x.answer.d);
                    total.low+=to.low-orig[x.i].low;total.hi+=to.hi-orig[x.i].hi;
                    ++changes;
                }
                tr.changes=changes;
                if(changes==seen){tr.reason=changes?"duplicate":"empty";tried.push_back(tr);continue;}
                seen=changes;
                tr.foot=full_foot(trial_tape,K);
                need(tr.foot.F==changes,"unproposed four support");
                tr.cost=full_cost(total,H,tr.foot.V,D);
                if(tr.foot.low>T)tr.reason="coarse_over_T";
                else if(base_cost.first!=base_cost.second||tr.cost.first!=tr.cost.second)
                    tr.reason="ambiguous_round";
                else if(tr.cost.first>=base_cost.first)tr.reason="not_strict";
                else {
                    Budget work;
                    std::optional<Finished> fresh;
                    try{
                        fresh=render(trial_tape,K,T,MaxLanes,work,0);
                    }catch(const Unavailable& e){
                        need(e.reason=="operation_cap"&&tr.foot.high>T&&work.cap.ops==T,"inconsistent operation cut");
                        tr.reason="exact_over_T";tr.cap=work.cap;
                    }
                    tr.draw=work.ticks[Draw];
                    if(fresh){
                        check_exact(tr.foot,*fresh,T);
                        tr.reason="exact_complete";tr.O=fresh->O;tr.reset=fresh->m.reset;
                        tr.fnv=fnv_board(fresh->bytes);
                        if(tr.cost.first<best_cost.first){
                            best_cost=tr.cost;best_prefix=cap0;best_changes=changes;
                            best_result=std::move(fresh);
                        }
                    }
                }
                tried.push_back(tr);
            }
            if(best_result)state="selected";
            else if(!changes)state="no_strict_colour";
        }catch(const std::exception&){
            state="candidate_integrity_guard";
            best_result.reset();best_cost=base_cost;best_prefix=best_changes=0;
        }
    }
    const auto& final=best_result?*best_result:base;
    need(final.H==H&&final.O<=T&&final.m.pad==0,"only complete safe output");
    std::cout<<final.bytes;
    q20fixed::audit_trace(final,old,20,K,T,D);
    std::cerr<<"FOUR_FIXED state="<<state<<" requested="<<max_cups<<" searched="<<props.size()
             <<" prefix="<<best_prefix<<" changes="<<best_changes<<" rounds="<<tried.size()
             <<" base_fnv="<<fnv_board(base.bytes)<<" final_fnv="<<fnv_board(final.bytes)
             <<" base_V="<<base.V<<" base_O="<<base.O<<" base_lo="<<base_cost.first<<" base_hi="<<base_cost.second
             <<" final_lo="<<best_cost.first<<" final_hi="<<best_cost.second
             <<" probe_mix="<<four_work.ticks[Mix]<<" poly="<<dot_work.bound_value
             <<" clock_probes=0"<<'\n';
    for(int i=0;i<int(base.trace.size());++i){
        std::cerr<<"BASECUP4 "<<i;print_recipe4(base.trace[i].recipe);std::cerr<<'\n';
    }
    for(int j=0;j<int(props.size());++j){
        const auto& x=props[j];
        std::cerr<<"PROBE4 "<<j<<' '<<x.i<<' '<<x.orig<<' '<<x.answer.d<<' '
                 <<x.catalogue<<' '<<x.work.quads<<' '<<x.work.lines<<' '<<x.work.points<<' '<<x.bound;
        print_recipe4(x.answer.rec);std::cerr<<'\n';
    }
    for(const auto& a:tried)try_line(a);
    return 0;
}
} // namespace q20fourfixed

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    return q20fourfixed::run(argc,argv);
} catch(const q20pool::Unavailable& e){
    std::cerr<<"Q20_FOUR_FIXED_ERROR no finished legal fallback: "<<e.reason<<'\n';
    return 2;
} catch(const std::exception& e){
    std::cerr<<"Q20_FOUR_FIXED_ERROR "<<e.what()<<'\n';
    return 2;
}
