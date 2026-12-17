// Isolated AHC048 artificial mass-certificate experiment; not a solver.
// Problem and official tool: https://atcoder.jp/contests/ahc048/tasks/ahc048_a
#pragma GCC optimize("O3","no-fast-math","fp-contract=off")
#include <bits/stdc++.h>
#include <bit>
#include <cfenv>
#include <cfloat>
#if defined(__FAST_MATH__)
#error "The floating certificate cannot be compiled under fast math."
#endif

namespace q20mass_lab {
using I=std::int64_t;
using U=std::uint64_t;
using W=unsigned __int128;
constexpr int N=20, Cells=N*N, Horizontal=N*(N-1), Edges=2*Horizontal, Q=20;
constexpr U SqrtScale=1000000000000ULL;
static_assert(sizeof(double)==8 && std::numeric_limits<double>::is_iec559 &&
              std::numeric_limits<double>::digits==53);
struct Refuse {const char* why;};
void need(bool yes,const char* why) {if(!yes) throw Refuse{why};}
struct Bounds { I lo,hi; };

[[gnu::noinline]] double add(double a,double b) {volatile double x=a+b;return x;}
[[gnu::noinline]] double sub(double a,double b) {volatile double x=a-b;return x;}
[[gnu::noinline]] double mul(double a,double b) {volatile double x=a*b;return x;}
[[gnu::noinline]] double div(double a,double b) {volatile double x=a/b;return x;}
constexpr double Inf=std::numeric_limits<double>::infinity();
constexpr double Eta=std::numeric_limits<double>::denorm_min(), Unit=0x1p-53;
U bits(double x) noexcept {return std::bit_cast<U>(x);}
void platform() {
    need(FLT_EVAL_METHOD==0&&std::fegetround()==FE_TONEAREST,"binary64_mode");
    need(bits(add(Eta,Eta))==2&&bits(mul(std::numeric_limits<double>::min(),0.5))==(U(1)<<51),
         "ftz_or_daz");
    need(add(1.,0x1p-53)==1. && add(1.,0x1.8p-52)==0x1.0000000000002p0,
         "nearest_even");
}
double low(double x) {need(std::isfinite(x),"finite_lo");return std::nextafter(x,-Inf);}
double high(double x) {need(std::isfinite(x),"finite_hi");return std::nextafter(x,Inf);}

struct R {double l=0,h=0;};
R pt(double x) noexcept {return{x,x};}
R intersect(R r,double l,double h) {
    r.l=std::max(l,r.l);r.h=std::min(h,r.h);need(r.l<=r.h,"range_empty");return r;
}
R rn_add(R a,R b) {return{add(a.l,b.l),add(a.h,b.h)};}
R rn_sub(R a,R b) {return{sub(a.l,b.h),sub(a.h,b.l)};}
R out_mul_pos(R a,R b) {
    need(0<=a.l&&0<=b.l,"positive_factor");
    if(a.h==0||b.h==0)return{};
    if(a.l==1&&a.h==1)return b;
    if(b.l==1&&b.h==1)return a;
    return{std::max(0.,low(mul(a.l,b.l))),high(mul(a.h,b.h))};
}
R rn_square(R a) {
    const double t=mul(a.l,a.l),b=mul(a.h,a.h);
    return{a.l<=0&&a.h>=0?0.:std::min(t,b),std::max(t,b)};
}

U isqrt(W n) {
    W l=0,h=W(1)<<64;
    while(h-l>1){
        const W q=(l+h)>>1;
        if(q*q<=n)l=q;else h=q;
    }
    return U(l);
}
double rnsqrt(double x) {
    need(x>=0&&std::isfinite(x),"sqrt_domain");
    if(x==0)return 0.;
    const U b=bits(x);
    const int ef=int((b>>52)&2047U);
    const U n=(b&((U(1)<<52)-1))+(ef?(U(1)<<52):0);
    const int e=ef?ef-1023-52:-1074;
    const int z=e+int(std::bit_width(n))-1;
    const int leading=z>=0?z/2:-((-z+1)/2);
    const int step=leading-52;
    const int shift=e-2*step;
    need(0<=shift&&shift<=105&&int(std::bit_width(n))+shift<=106,"sqrt_scale_domain");
    const W scaled=W(n)<<shift;
    U f=isqrt(scaled);
    const W mid=W(2)*f+1, boundary=mid*mid;
    if(scaled*4>boundary || (scaled*4==boundary && (f&1)))++f;
    // f is exact (at most 2^53), and scaled result is always normal here.
    return std::ldexp(double(f),step);
}
I round_nonneg(double x) {
    need(0<=x&&x<0x1p52,"final_round_domain");
    const double b=std::floor(x);
    return I(b)+I(sub(x,b)>=.5);
}

struct Pig {std::array<int,3> c{};};
struct Input {int k=0,h=0,t=0,d=0;std::vector<Pig> paints,targets;};
int number(std::istream& in,const char* why) {int x=0;need(bool(in>>x),why);return x;}
int component(std::string_view s) {
    need(s.size()==7&&(s[0]=='0'||s[0]=='1')&&s[1]=='.',"decimal_cmy");
    int z=s[0]-'0';
    for(unsigned i=2;i<7;++i){need('0'<=s[i]&&s[i]<='9',"decimal_digit");z=10*z+(s[i]-'0');}
    need(0<=z&&z<=100000,"cmy_domain");return z;
}
Input input(std::istream& in) {
    need(number(in,"size")==N,"size");
    Input a;
    a.k=number(in,"K");a.h=number(in,"H");a.t=number(in,"T");a.d=number(in,"D");
    need(4<=a.k&&a.k<=20&&1<=a.h&&a.h<=1000&&2*a.h<=a.t&&a.t<=64000&&10<=a.d&&a.d<=10000,"input_range");
    a.paints.resize(a.k);a.targets.resize(a.h);
    const auto read_points=[&](auto& t){
        for(auto& p:t)for(int& v:p.c){std::string s;need(bool(in>>s),"cmy_record");v=component(s);}
    };
    read_points(a.paints);read_points(a.targets);
    std::string spare;need(!(in>>spare),"input_trailing");
    return a;
}
int cell(int r,int c) {need(0<=r&&r<N&&0<=c&&c<N,"cell");return r*N+c;}
int read_cell(std::istream& in) {const int a=number(in,"row"),b=number(in,"col");return cell(a,b);}
int edge(int u,int v) {
    if(u>v)std::swap(u,v);
    const int r=u/N,c=u%N;
    if(v-u==N)return Horizontal+r*N+c;
    need(v-u==1&&u/N==v/N,"nonadjacent_wall");
    return r*(N-1)+c;
}

struct Graph {
    std::bitset<Edges> wall;
    std::array<int,Cells> rep{},cap{};
    void bfs() {
        rep.fill(-1);cap.fill(0);
        std::array<int,Cells> q;
        for(int x=0;x<Cells;++x) {
            if(rep[x]>=0)continue;
            int size=0;q[size++]=x;rep[x]=x;
            for(int l=0;l<size;++l){
                const int u=q[l],r=u/N,c=u%N;
                const auto add_next=[&](int v){
                    if(rep[v]<0&&!wall.test(edge(u,v))) {rep[v]=x;q[size++]=v;}
                };
                if(r>0)add_next(u-N);
                if(r+1<N)add_next(u+N);
                if(c>0)add_next(u-1);
                if(c+1<N)add_next(u+1);
            }
            cap[x]=size;
        }
    }
};
enum class Tag { Pour,Serve,Join,Split };
struct Event {Tag op;int a,b,c,n1,n2,t;};
struct Plan { int O=0;std::array<int,Cells> final_cap;std::vector<Event> ev; };
Plan read_board(std::string_view raw,const Input& in) {
    Graph G;
    std::istringstream s{std::string(raw)};
    for(int i=0;i<Edges;++i){const int x=number(s,"wall_token");need(x==0||x==1,"wall_bit");G.wall.set(i,x==1);}
    G.bfs();Plan p;p.ev.reserve(in.t);int op=0;
    for(;;){
        s>>std::ws;
        if(s.peek()==std::char_traits<char>::eof())break;
        op=number(s,"operation_token");
        need(++p.O<=in.t,"operation_cap");
        const int u=read_cell(s),a=G.rep[u];
        if(op==1) {
            const int k=number(s,"tube");
            need(0<=k&&k<in.k,"tube_domain");
            p.ev.push_back({Tag::Pour,a,k,G.cap[a],0,0,p.O});
        } else if(op==2) {
            p.ev.push_back({Tag::Serve,a,0,0,0,0,p.O});
        } else if(op==4) {
            const int v=read_cell(s),b=G.rep[v];
            const int prev=G.cap[a]+(a==b?0:G.cap[b]);
            G.wall.flip(edge(u,v));G.bfs();
            const int A=G.rep[u],B=G.rep[v];
            if(a!=b&&A==B){
                need(G.cap[A]==prev,"wrong_join_capacity");
                p.ev.push_back({Tag::Join,a,b,A,prev,0,p.O});
            }else if(a==b&&A!=B){
                need(G.cap[A]+G.cap[B]==prev,"wrong_split_capacity");
                p.ev.push_back({Tag::Split,a,A,B,G.cap[A],G.cap[B],p.O});
            }
        } else {
            need(false,"discard_or_unknown");
        }
    }
    need(s.eof(),"output_trailing");
    p.final_cap=G.cap;
    return p;
}

using Stock=std::array<int,20>;
int units(const Stock& p) {return std::accumulate(p.begin(),p.end(),0);}
struct Ideal {int H=0,V=0,O=0;Bounds score{-1,-1};};
Ideal integer_proof(const Plan& p,const Input& in) {
    Ideal z;z.O=p.O;
    std::array<Stock,Cells> v{};Stock used{},served{};
    W sum_lo=0,sum_hi=0;
    for(const auto& x:p.ev) {
        auto a=v[x.a];
        if(x.op==Tag::Pour) {
            need(!units(a),"integer_not_dry");
            need(x.c>=1,"integer_cap_after_injection");
            v[x.a][x.b]=Q;++used[x.b];++z.V;
        } else if(x.op==Tag::Serve) {
            need(z.H<in.h&&units(a)==Q,"integer_serve_units");
            I s=0;
            for(int u=0;u<3;++u){
                I t=-I(Q)*in.targets[z.H].c[u];
                for(int k=0;k<in.k;++k)t+=I(a[k])*in.paints[k].c[u];
                s+=t*t;
            }
            need(0<=s&&s<=12000000000000LL,"integer_distance_range");
            const W scaled=W(s)*SqrtScale*SqrtScale;
            const U f=isqrt(scaled);
            sum_lo+=f;sum_hi+=W(f)+(W(f)*f!=scaled);
            for(int k=0;k<in.k;++k)served[k]+=a[k];
            v[x.a]={};++z.H;
        } else if(x.op==Tag::Join) {
            auto b=v[x.b];
            v[x.a]={};v[x.b]={};
            for(int k=0;k<in.k;++k)a[k]+=b[k];
            need(units(a)<=Q*x.n1,"integer_join_capacity");
            v[x.c]=a;
        } else {
            need(std::count_if(a.begin(),a.end(),[](int w){return w>0;})<=1,"split_nonpure");
            Stock l{},r{};
            for(int k=0;k<in.k;++k){
                const int n=a[k]*x.n1,d=x.n1+x.n2;
                need(n%d==0,"split_quantum");
                l[k]=n/d;r[k]=a[k]-l[k];
            }
            need(units(l)<=Q*x.n1&&units(r)<=Q*x.n2,"integer_split_capacity");
            v[x.a]={};v[x.b]=l;v[x.c]=r;
        }
    }
    need(z.H==in.h&&z.V>=z.H,"integer_service_count");
    Stock remaining{};
    for(int i=0;i<Cells;++i)if(p.final_cap[i]){
        need(units(v[i])<=p.final_cap[i]*Q,"integer_final_capacity");
        for(int k=0;k<in.k;++k)remaining[k]+=v[i][k];
    }
    for(int k=0;k<in.k;++k)need(used[k]*Q==served[k]+remaining[k],"integer_mass_ledger");
    const W denom=W(200)*SqrtScale;
    const I base=1+I(in.d)*(z.V-z.H);
    z.score={base+I((sum_lo+denom/2)/denom),
             base+I((sum_hi+denom/2-(sum_hi!=sum_lo))/denom)};
    return z;
}

using RGB=std::array<R,3>;
struct Well {double v=0.;RGB m={};};
R flux_copy(double v,double w,R m) {
    need(0<=v&&0<=w,"machine_signed_volume");
    if(w==0)return{};
    need(v>0,"machine_positive_child_of_zero");
    if(v<0x1.999999999999ap-6)return{0.,w};
    // v is a known binary64 >= 1/40; this is ratio of exact volumes, not a 0-crossing envelope.
    const auto q=div(w,v);
    return intersect(out_mul_pos(m,{std::max(0.,low(q)),high(q)}),0.,w);
}
R blend_mass(double S,R a,R b) {
    need(S>=0,"machine_negative_sum");
    if(S==0)return{};
    const auto n=intersect(rn_add(a,b),0.,S);
    if(S==1||n.h==0||n.l==S)return n;
    const double u_hi=n.h==0?0.:high(mul(Unit,n.h));
    const double t_hi=high(mul(Eta,S));
    const double eps=high(add(u_hi,t_hi));
    return intersect({low(sub(n.l,eps)),high(add(n.h,eps))},0.,S);
}
Well copy_colour(Well z,double v) {
    Well w{v,{}};
    for(int u=0;u<3;++u)w.m[u]=flux_copy(z.v,v,z.m[u]);
    return w;
}
RGB pigments(const Pig& p,bool include_generator) {
    RGB out{};
    for(int j=0;j<3;++j){
        const double x=div(p.c[j],100000.);
        const double y=include_generator?mul(p.c[j],1e-5):x;
        need(0<=x&&x<=1&&0<=y&&y<=1,"machine_pigment_range");
        out[j]={std::min(x,y),std::max(x,y)};
    }
    return out;
}
struct Machine {
    int V=0,H=0;
    Bounds score{-1,-1};
    R scaled;
    bool tick40=false,second=false;
    double v40=0;
    RGB second_colour={};
};
Machine machine_proof(const Plan& plan,const Input& in,bool both) {
    std::array<Well,Cells> v{};
    std::vector<RGB> c,y;
    for(const auto& a:in.paints)c.push_back(pigments(a,both));
    for(const auto& a:in.targets)y.push_back(pigments(a,both));
    const double threshold=sub(1.,1e-6);
    Machine z;R sigma;
    for(const auto& x:plan.ev) {
        const auto a=v[x.a];
        if(x.op==Tag::Pour) {
            need(0<=a.v&&a.v<=.5,"machine_inlet_not_dry");
            const double cap=x.c,w=sub(cap,a.v),gain=std::min(1.,w);
            need(gain>=0,"machine_negative_gain");
            const double S=add(a.v,gain);
            const double vol=w<=1?cap:S;
            need(vol==S&&vol>=1.,"machine_capped_denominator");
            Well b{vol,{}};
            for(int j=0;j<3;++j)b.m[j]=blend_mass(S,a.m[j],out_mul_pos(pt(gain),c[x.b][j]));
            v[x.a]=b;++z.V;
        } else if(x.op==Tag::Serve) {
            need(a.v>=threshold&&z.H<in.h,"machine_serve_threshold");
            RGB colour;
            std::array<R,3> d;
            for(int j=0;j<3;++j){
                // True c is a binary64; RN is monotone and RN(c)==c.
                colour[j]=intersect({div(a.m[j].l,a.v),div(a.m[j].h,a.v)},0.,1.);
                d[j]=rn_square(rn_sub(colour[j],y[z.H][j]));
            }
            const auto r=rn_add(rn_add(d[0],d[1]),d[2]);
            sigma=rn_add(sigma,{rnsqrt(r.l),rnsqrt(r.h)});
            v[x.a]=copy_colour(a,std::max(0.,sub(a.v,1.)));
            if(z.H==1) {z.second=true;z.second_colour=colour;}
            if(x.t==40){z.tick40=true;z.v40=v[x.a].v;}
            ++z.H;
        } else if(x.op==Tag::Join) {
            const Well b=v[x.b];
            v[x.a]={};v[x.b]={};
            Well m{add(a.v,b.v),{}};
            for(int j=0;j<3;++j)m.m[j]=blend_mass(m.v,a.m[j],b.m[j]);
            v[x.c]=m;
        } else {
            const double denom=x.n1+x.n2;
            const double L=div(mul(a.v,x.n1),denom),R0=div(mul(a.v,x.n2),denom);
            v[x.a]={};v[x.b]=copy_colour(a,L);v[x.c]=copy_colour(a,R0);
        }
    }
    need(z.H==in.h,"machine_service_count");
    const I base=1+I(in.d)*(z.V-z.H);
    z.scaled={mul(sigma.l,10000.),mul(sigma.h,10000.)};
    z.score={base+round_nonneg(z.scaled.l),base+round_nonneg(z.scaled.h)};
    return z;
}
} // namespace q20mass_lab

namespace q20mass_lab {
enum class Force { None,Parse,Integer,Parsed,Both,Publish,Allocation };
struct Inspection {
    const char* phase="none";
    const char* reason="not_started";
    bool complete=false;
    Ideal ideal;
    Machine parsed,both;
};
void interrupt(Force want,Force at) {if(want==at)throw Refuse{"artificial_stop"};}
Inspection inspect(const Input& in,std::string_view raw,Force stop=Force::None) {
    Inspection z;
    try {
        z.phase="parse";interrupt(stop,Force::Parse);
        const auto p=read_board(raw,in);
        z.phase="integer";interrupt(stop,Force::Integer);
        z.ideal=integer_proof(p,in);
        z.phase="parsed";interrupt(stop,Force::Parsed);
        z.parsed=machine_proof(p,in,false);
        z.phase="both";interrupt(stop,Force::Both);
        if(stop==Force::Allocation)throw std::bad_alloc{};
        z.both=machine_proof(p,in,true);
        need(z.ideal.H==z.parsed.H&&z.ideal.H==z.both.H&&
             z.ideal.V==z.parsed.V&&z.ideal.V==z.both.V,"cross_model_counts");
        z.phase="publish";interrupt(stop,Force::Publish);
        z.reason="ready";z.complete=true;
    }catch(const Refuse& e){z.reason=e.why;}
    catch(const std::bad_alloc&){z.reason="artificial_allocation";}
    catch(const std::exception&){z.reason="unexpected_exception";}
    return z;
}
bool math_and_source_agree(const Inspection& z) {
    return z.complete&&z.ideal.score.lo==z.ideal.score.hi&&
           z.both.score.lo==z.both.score.hi&&z.ideal.score.lo==z.both.score.lo;
}
struct Choice { const std::string* bytes;const char* reason; };
Choice toy_compare(const std::string& old,const std::string& candidate,const Inspection& z,
                   Bounds pinned_old,bool have_old_proof,bool source_pin_for_test) {
    if(!z.complete)return{&old,z.reason};
    if(!have_old_proof||pinned_old.lo!=pinned_old.hi)return{&old,"old_unproved"};
    if(!source_pin_for_test)return{&old,"source_unpinned"};
    if(!math_and_source_agree(z))return{&old,"ambiguous_or_different"};
    if(z.both.score.hi>=pinned_old.lo)return{&old,"not_strict"};
    // This branch tests the transaction only; audit main never emits a board.
    return{&candidate,"strict_artificial"};
}
std::string bytes(const char* path) {
    std::ifstream f(path,std::ios::binary);need(bool(f),"read_file");
    return std::string(std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>());
}
std::string plain(int r,int c,int color) {
    std::ostringstream s;
    for(int i=0;i<N;++i)for(int j=0;j<N-1;++j)s<<'1'<<(j==N-2?'\n':' ');
    for(int i=0;i<N-1;++i)for(int j=0;j<N;++j)s<<'1'<<(j==N-1?'\n':' ');
    s<<"1 "<<r<<' '<<c<<' '<<color<<"\n2 "<<r<<' '<<c<<'\n';
    return s.str();
}
int selftest() {
    platform();
    need(bits(rnsqrt(2.))==0x3ff6a09e667f3bcdULL&&rnsqrt(Eta)==0x1p-537&&
         rnsqrt(1.)==1.&&rnsqrt(0.)==0.&&rnsqrt(4.)==2.,"integer_sqrt_checks");
    need(isqrt(W(1)<<126)==(U(1)<<63)&&isqrt(~W(0))==~U(0)&&isqrt(0)==0,"isqrt_extreme");
    need(round_nonneg(1.5)==2&&round_nonneg(std::nextafter(1.5,0.))==1,"positive_half_round");
    Input in;
    in.k=4;in.h=1;in.t=100;in.d=10;
    in.paints={{{0,0,0}},{{100000,0,0}},{{0,100000,0}},{{0,0,100000}}};
    in.targets={in.paints[0]};
    const auto candidate=plain(0,0,0),old_tie=plain(19,19,0),old_worse=plain(19,19,1);
    const auto f=inspect(in,candidate),t=inspect(in,old_tie),w=inspect(in,old_worse);
    need(candidate!=old_tie&&candidate!=old_worse&&math_and_source_agree(f)&&
         math_and_source_agree(t)&&math_and_source_agree(w)&&
         f.both.score.lo==1&&t.both.score.lo==1&&w.both.score.lo==10001,"transaction_fixtures");
    auto same=[&](const std::string& before,const Inspection& after,Bounds b,bool established,
                  bool model_pin,const char* why){
        const auto x=toy_compare(before,candidate,after,b,established,model_pin);
        need(x.bytes==&before&&*x.bytes==before&&std::string_view(x.reason)==why,"old_buffer_retention");
    };
    same(old_tie,f,t.both.score,true,true,"not_strict");
    same(old_worse,f,w.both.score,true,false,"source_unpinned");
    same(old_worse,f,w.both.score,false,true,"old_unproved");
    for(const auto at:{Force::Parse,Force::Integer,Force::Parsed,Force::Both,Force::Publish,Force::Allocation}){
        const auto u=inspect(in,candidate,at);
        need(!u.complete,"forced_stage_missing");
        same(old_worse,u,w.both.score,true,true,at==Force::Allocation?"artificial_allocation":"artificial_stop");
    }
    const auto malformed=inspect(in,candidate+"999999999999999999999");
    need(!malformed.complete&&std::string_view(malformed.reason)=="operation_token","trailing_integer_overflow");
    same(old_worse,malformed,w.both.score,true,true,"operation_token");
    auto bad=in;bad.t=1;
    const auto exhausted=inspect(bad,candidate);
    need(!exhausted.complete&&std::string_view(exhausted.reason)=="operation_cap","actual_O_cap");
    same(old_worse,exhausted,w.both.score,true,true,"operation_cap");
    auto half=in;half.targets={{{15,0,0}}};
    const auto ambiguous=inspect(half,candidate);
    need(ambiguous.complete&&ambiguous.ideal.score.lo==3&&ambiguous.ideal.score.hi==3&&
         ambiguous.parsed.score.lo==2&&ambiguous.parsed.score.hi==2&&
         ambiguous.both.score.lo==2&&ambiguous.both.score.hi==3,"half_boundary_scope");
    // Changed target has its own synthetic fallback (colour1 in one cell).
    const auto half_buffer=plain(19,19,2);
    const auto half_old=inspect(half,half_buffer);
    need(math_and_source_agree(half_old),"half_old_certificate");
    same(half_buffer,ambiguous,half_old.both.score,true,true,"ambiguous_or_different");
    const auto strict=toy_compare(old_worse,candidate,f,w.both.score,true,true);
    need(strict.bytes==&candidate&&std::string_view(strict.reason)=="strict_artificial",
         "strict_model_positive_control");
    std::cout<<"SELFTEST old_kept=12 strict_model_control=1 phase_cuts=5 allocation=1 "
               "isqrt_u128=ok fp_rne=ok half_refused=1 no_deployment=1\n";
    return 0;
}
void print(const Inspection& z) {
    const auto& a=z.ideal;const auto& p=z.parsed;const auto& b=z.both;
    std::cout<<"Q20_CPP"
        <<" complete="<<z.complete<<" phase="<<z.phase<<" reason="<<z.reason
        <<" O="<<a.O<<" V="<<a.V<<" H="<<a.H
        <<" ideal_lo="<<a.score.lo<<" ideal_hi="<<a.score.hi
        <<" parsed_lo="<<p.score.lo<<" parsed_hi="<<p.score.hi
        <<" both_lo="<<b.score.lo<<" both_hi="<<b.score.hi
        <<" parsed_scaled_lbits="<<bits(p.scaled.l)<<" parsed_scaled_hbits="<<bits(p.scaled.h)
        <<" both_scaled_lbits="<<bits(b.scaled.l)<<" both_scaled_hbits="<<bits(b.scaled.h)
        <<" t40_seen="<<p.tick40<<" t40_vbits="<<bits(p.v40)<<" second="<<p.second
        <<" agree_model="<<math_and_source_agree(z)<<" official_pin=0 adopted=0";
    for(int j=0;j<3;++j)
        std::cout<<" second_lbits"<<j<<'='<<bits(p.second_colour[j].l)
                 <<" second_hbits"<<j<<'='<<bits(p.second_colour[j].h);
    std::cout<<'\n';
}
} // namespace q20mass_lab

int main(int argc,char** argv) try {
    namespace lab=q20mass_lab;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    lab::platform();
    if(argc==2&&std::string_view(argv[1])=="selftest")return lab::selftest();
    lab::need(argc==4&&std::string_view(argv[1])=="audit","usage_audit_or_selftest");
    std::ifstream s(argv[2]);lab::need(bool(s),"input_file");
    const auto in=lab::input(s);
    const auto raw=lab::bytes(argv[3]);
    lab::print(lab::inspect(in,raw));
    return 0;
} catch(const q20mass_lab::Refuse& e) {
    std::cerr<<"Q20_CPP_ABORT "<<e.why<<'\n';return 2;
} catch(const std::exception& e) {
    std::cerr<<"Q20_CPP_ABORT "<<e.what()<<'\n';return 2;
}
