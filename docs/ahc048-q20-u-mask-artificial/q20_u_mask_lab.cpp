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

// Isolated Q20 topology-only challenger. Original proof arithmetic is not edited.
namespace q20mask_lab {
namespace q=q20mass_lab;
using q::Cells; using q::Edges; using q::Graph; using q::N;
using q::Refuse; using q::Input; using q::Plan; using q::Event; using q::Tag;
using q::need;
constexpr int Bus=6,Lanes=27,Size=12,BusBase=46;
constexpr unsigned Inner=(1u<<11)-1,GateL=1u<<11,GateR=1u<<12;
constexpr unsigned InitialLane=(1u<<9)|GateL;  // closed walls in the local mask
struct End { int lane=-1,pos=-1; };
struct Arc { int lane=-1,bit=-1; };
struct Support {
    std::bitset<Edges> initial_wall;
    std::array<End,Cells> location{};
    std::array<Arc,Edges> arc{};
    std::bitset<Cells> hub;
    std::array<std::array<std::array<std::uint16_t,Size>,Size>,Lanes> minimum{};

    Support(){
        initial_wall.set();
        const auto mark=[&](int r,int c){hub.set(q::cell(r,c));};
        const auto fixed=[&](int a,int b){
            initial_wall.reset(q::edge(a,b));
        };
        for(int r=0;r<N;++r){
            mark(r,6);mark(r,13);
            if(r+1<N){
                fixed(q::cell(r,6),q::cell(r+1,6));
                fixed(q::cell(r,13),q::cell(r+1,13));
            }
        }
        for(int c=6;c<13;++c){mark(0,c);fixed(q::cell(0,c),q::cell(0,c+1));}
        need(hub.count()==BusBase,"shape_hub");
        const auto add_arc=[&](int a,int b,int lane,int bit){
            const int id=q::edge(a,b);
            need(arc[id].lane<0&&initial_wall.test(id),"shape_arc_ownership");
            arc[id]={lane,bit};
            if(!(InitialLane&(1u<<bit)))initial_wall.reset(id);
        };
        for(int lane=0;lane<Lanes;++lane){
            const int r=1+2*(lane/3),zone=lane%3;
            constexpr int starts[]={5,7,14};
            const int c=starts[zone],adjacent=zone==2?13:6,step=zone==0?-1:1;
            std::array<int,Size> lane_cells;
            for(int j=0;j<Size;++j){
                const int u=j<6?q::cell(r,c+step*j):q::cell(r+1,c+step*(11-j));
                lane_cells[j]=u;
                need(!hub.test(u)&&location[u].lane<0,"shape_cell_ownership");
                location[u]={lane,j};
            }
            for(int a=0;a<Size;++a){
                int rep=lane_cells[a];
                for(int b=a;b<Size;++b){
                    rep=std::min(rep,lane_cells[b]);
                    minimum[lane][a][b]=std::uint16_t(rep);
                }
            }
            for(int j=0;j<11;++j)add_arc(lane_cells[j],lane_cells[j+1],lane,j);
            add_arc(q::cell(r,adjacent),lane_cells[0],lane,11);
            add_arc(q::cell(r+1,adjacent),lane_cells[11],lane,12);
        }
        need(Edges-initial_wall.count()==342,"shape_initial_cardinality");
        need(std::count_if(arc.begin(),arc.end(),[](Arc a){return a.lane>=0;})==351,
             "shape_arc_cardinality");
    }
};

struct Piece { int id,cap; };
bool same(Piece a,Piece b) {return a.id==b.id&&a.cap==b.cap;}

int attached(unsigned bits) {
    const unsigned cut=bits&Inner;
    const bool L=!(bits&GateL),R=!(bits&GateR);
    if(!cut)return (L||R)?Size:0;
    const int prefix=1+int(std::countr_zero(cut));
    const int suffix=Size-int(std::bit_width(cut));
    return (L?prefix:0)+(R?suffix:0);
}
struct Delta {
    int tag=0;  // zero is graph-neutral, 1 merge, 2 split
    Event event{};
};
struct Mask {
    const Support& x;
    std::array<unsigned,Lanes> closed={};
    int bus_capacity=BusBase;

    explicit Mask(const Support& a):x(a){
        closed.fill(InitialLane);
        bus_capacity+=Lanes*attached(InitialLane);
    }
    Piece at(int u) const{
        if(x.hub.test(u))return{Bus,bus_capacity};
        const auto e=x.location[u];
        if(e.lane<0)return{u,1};
        const unsigned state=closed[e.lane],cut=state&Inner;
        const unsigned below=(1u<<e.pos)-1,above=cut&~below;
        const int lo=int(std::bit_width(cut&below));
        const int hi=above?int(std::countr_zero(above)):11;
        if((lo==0&&!(state&GateL))||(hi==11&&!(state&GateR)))return{Bus,bus_capacity};
        return{int(x.minimum[e.lane][lo][hi]),hi-lo+1};
    }
    Delta toggle(int u,int v,int t) {
        const int id=q::edge(u,v);
        constexpr int PaddingA=19*N,PaddingB=PaddingA+1;
        const auto e=x.arc[id];
        if(e.lane<0){
            if(id==q::edge(PaddingA,PaddingB))throw Refuse{"shape_padding_off"};
            throw Refuse{"shape_wall_off"};
        }
        const Piece a=at(u),b=at(v);
        unsigned& state=closed[e.lane];
        const bool opening=bool(state&(1u<<e.bit));
        bus_capacity-=attached(state);
        state^=1u<<e.bit;
        bus_capacity+=attached(state);
        need(BusBase<=bus_capacity&&bus_capacity<=BusBase+Lanes*Size,"mask_bus_cap_range");
        const Piece A=at(u),B=at(v);
        if(opening) {
            need(same(A,B),"mask_open_post_connected");
            if(a.id==b.id){
                need(same(a,A)&&same(b,B),"mask_neutral_open_delta");
                return{};
            }
            need(A.cap==a.cap+b.cap,"mask_join_mass");
            return{1,{Tag::Join,a.id,b.id,A.id,A.cap,0,t}};
        }
        need(same(a,b),"mask_close_pre_connected");
        if(A.id==B.id){
            need(same(a,A)&&same(b,B),"mask_neutral_close_delta");
            return{};
        }
        need(a.cap==A.cap+B.cap,"mask_split_mass");
        return{2,{Tag::Split,a.id,A.id,B.id,A.cap,B.cap,t}};
    }
    std::array<int,Cells> capacities() const {
        std::array<int,Cells> a{};
        for(int u=0;u<Cells;++u){
            const auto p=at(u);
            if(a[p.id])need(a[p.id]==p.cap,"mask_duplicate_size");
            a[p.id]=p.cap;
        }
        return a;
    }
};

struct Diagnostic {
    int checked=0;
    int neutral_open=0,neutral_close=0,joins=0,splits=0;
    int initial_bus=0,largest_bus=0;
};

void agree_all(const Graph& full,const Mask& f,Diagnostic& d) {
    const auto cap=f.capacities();
    need(full.cap==cap,"bfs_all_capacity");
    for(int u=0;u<Cells;++u){
        const auto a=f.at(u);
        need(a.id==full.rep[u]&&a.cap==full.cap[full.rep[u]],"bfs_all_cell_mapping");
    }
    ++d.checked;
}

Plan plan_mask(std::string_view raw,const Input& in,Diagnostic* audit=nullptr) {
    const Support shape;
    Mask f(shape);
    Plan p;p.ev.reserve(in.t);
    std::istringstream s{std::string(raw)};
    std::optional<Graph> full;
    if(audit)full.emplace();
    for(int i=0;i<Edges;++i){
        const int x=q::number(s,"wall_token");
        need(x==0||x==1,"wall_bit");
        need(x==int(shape.initial_wall.test(i)),"shape_initial_mismatch");
        if(full)full->wall.set(i,x==1);
    }
    if(full) {
        full->bfs();
        audit->initial_bus=audit->largest_bus=f.bus_capacity;
        agree_all(*full,f,*audit);
    }
    for(;;){
        s>>std::ws;
        if(s.peek()==std::char_traits<char>::eof())break;
        const int op=q::number(s,"operation_token");
        need(++p.O<=in.t,"operation_cap");
        const int u=q::read_cell(s);
        const Piece a=f.at(u);
        if(op==1) {
            const int color=q::number(s,"tube");
            need(0<=color&&color<in.k,"tube_domain");
            const auto x=shape.location[u];
            need(u==Bus||(x.lane>=0&&x.pos==0),"shape_pour_off");
            need(u==Bus||a.id!=Bus,"shape_head_to_bus");
            p.ev.push_back({Tag::Pour,a.id,color,a.cap,0,0,p.O});
        }else if(op==2){
            need(u==Bus,"shape_serve_off");
            p.ev.push_back({Tag::Serve,a.id,0,0,0,0,p.O});
        }else if(op==4){
            const int v=q::read_cell(s);
            const int id=q::edge(u,v);
            const auto z=f.toggle(u,v,p.O);
            if(z.tag)p.ev.push_back(z.event);
            if(full){
                if(z.tag==1)++audit->joins;
                else if(z.tag==2)++audit->splits;
                else if(full->wall.test(id))++audit->neutral_open;
                else ++audit->neutral_close;
                full->wall.flip(id);
                full->bfs();
            }
        }else {
            throw Refuse{"discard_or_unknown"};
        }
        if(full){
            audit->largest_bus=std::max(audit->largest_bus,f.bus_capacity);
            agree_all(*full,f,*audit);
        }
    }
    need(s.eof(),"output_trailing");
    p.final_cap=f.capacities();
    return p;
}

void agree_plan(const Plan& a,const Plan& b) {
    need(a.O==b.O&&a.final_cap==b.final_cap&&a.ev.size()==b.ev.size(),"bfs_plan_scope");
    for(std::size_t j=0;j<a.ev.size();++j) {
        const auto& x=a.ev[j];const auto& y=b.ev[j];
        need(std::tie(x.op,x.a,x.b,x.c,x.n1,x.n2,x.t)==std::tie(y.op,y.a,y.b,y.c,y.n1,y.n2,y.t),
             "bfs_plan_event");
    }
}
} // namespace q20mask_lab


namespace q20mask_lab {

q::Inspection inspect_mask(const Input& in,std::string_view raw,Diagnostic* d=nullptr,Plan* plan=nullptr) {
    q::Inspection r;
    try {
        r.phase="topology";
        const auto p=plan_mask(raw,in,d);
        if(plan)*plan=p;
        r.phase="integer";
        r.ideal=q::integer_proof(p,in);
        r.phase="parsed";
        r.parsed=q::machine_proof(p,in,false);
        r.phase="both";
        r.both=q::machine_proof(p,in,true);
        need(r.ideal.H==r.parsed.H&&r.ideal.H==r.both.H&&
             r.ideal.V==r.parsed.V&&r.ideal.V==r.both.V,"proof_count_divergence");
        r.complete=true;r.phase="publish";r.reason="ready";
    }catch(const Refuse& e){r.reason=e.why;}
    catch(const std::bad_alloc&){r.reason="artificial_allocation";}
    catch(const std::exception&){r.reason="unexpected_exception";}
    return r;
}
bool range(q::Bounds a,q::Bounds b){return a.lo==b.lo&&a.hi==b.hi;}
bool rbits(q::R a,q::R b){return q::bits(a.l)==q::bits(b.l)&&q::bits(a.h)==q::bits(b.h);}
void unchanged_machine(const q::Machine& a,const q::Machine& b) {
    need(a.V==b.V&&a.H==b.H&&range(a.score,b.score)&&rbits(a.scaled,b.scaled)&&
         a.tick40==b.tick40&&q::bits(a.v40)==q::bits(b.v40)&&a.second==b.second,
         "unchanged_machine_output");
    for(int j=0;j<3;++j)need(rbits(a.second_colour[j],b.second_colour[j]),"unchanged_second_colour");
}
struct Checked { Plan p;Diagnostic d;q::Inspection proof; };

Checked positive(std::string_view label,const Input& in,std::string_view raw) {
    Checked out;
    out.proof=inspect_mask(in,raw,&out.d,&out.p);
    const auto old_plan=q::read_board(raw,in);
    agree_plan(out.p,old_plan);
    const auto old=q::inspect(in,raw);
    const auto& z=out.proof;
    need(z.complete&&old.complete&&z.ideal.H==old.ideal.H&&z.ideal.V==old.ideal.V&&
         z.ideal.O==old.ideal.O&&range(z.ideal.score,old.ideal.score),
         "unchanged_integer_proof");
    unchanged_machine(z.parsed,old.parsed);
    unchanged_machine(z.both,old.both);
    need(out.d.checked==out.p.O+1,"step_count");
    int walls=out.d.joins+out.d.splits+out.d.neutral_open+out.d.neutral_close;
    need(walls==out.p.O-z.ideal.V-z.ideal.H,"wall_event_count");
    std::cout<<"CASE "<<label<<" O="<<z.ideal.O<<" V="<<z.ideal.V<<" H="<<z.ideal.H
             <<" frames="<<out.d.checked<<" checked_cells="<<out.d.checked*Cells
             <<" integer_lo="<<z.ideal.score.lo<<" integer_hi="<<z.ideal.score.hi
             <<" parsed_lo="<<z.parsed.score.lo<<" parsed_hi="<<z.parsed.score.hi
             <<" both_lo="<<z.both.score.lo<<" both_hi="<<z.both.score.hi
             <<" join="<<out.d.joins<<" split="<<out.d.splits<<" neutral_open="<<out.d.neutral_open
             <<" neutral_close="<<out.d.neutral_close<<" hub0="<<out.d.initial_bus
             <<" hub_max="<<out.d.largest_bus<<" official=0\n";
    return out;
}

Input case_mixed6() {
    Input in;
    in.k=4;in.h=6;in.t=1000;in.d=120;
    in.paints={{{0,0,0}},{{100000,0,0}},{{0,100000,0}},{{0,0,100000}}};
    in.targets={{{50000,35000,0}},{{30000,50000,0}},{{65000,0,25000}},
                {{5000,45000,0}},{{0,0,100000}},{{50000,30000,0}}};
    return in;
}
std::string prefix(std::string_view raw) {
    std::size_t j=0;
    for(int row=0;row<39;++row){
        j=raw.find('\n',j);
        need(j!=std::string_view::npos,"fixture_wall_header");
        ++j;
    }
    return std::string(raw.substr(0,j));
}
std::string toggled_header(const std::string& head) {
    std::istringstream f(head);
    std::array<int,Edges> walls={};
    for(int& w:walls)w=q::number(f,"fixture_wall_header");
    const int a=q::edge(q::cell(0,6),q::cell(1,6));
    const int b=q::edge(q::cell(0,0),q::cell(0,1));
    need(walls[a]==0&&walls[b]==1,"fixture_count_preserving_mutation");
    std::swap(walls[a],walls[b]);
    std::ostringstream o;
    for(int i=0;i<Edges;++i){
        const int col=i<q::Horizontal?i%(N-1):(i-q::Horizontal)%N;
        const int width=i<q::Horizontal?N-1:N;
        o<<walls[i]<<(col+1==width?'\n':' ');
    }
    return o.str();
}
const std::string TinyServe="1 0 6 0\n2 0 6\n";

void all_checks(const std::string& authentic) {
    const auto six=positive("saved_mixed6",case_mixed6(),authentic);
    need(six.p.O==74&&six.proof.ideal.V==8&&six.proof.both.score.lo==241&&six.proof.both.score.hi==241,
         "saved_mixed6_expected");

    const std::string head=prefix(authentic);
    Input one=case_mixed6();one.h=1;one.t=100;
    one.targets={one.paints[0]};
    // Independently named physical edges in lane 0, not consumed from Support.
    constexpr std::string_view Right="4 2 5 2 6\n",Left="4 1 5 1 6\n";
    constexpr std::string_view Gap="4 2 3 2 4\n",Turn="4 1 0 2 0\n";
    std::string cycle=head;
    for(auto s:{Gap,Left,Turn,Right,Right,Turn,Left,Gap})cycle+=s;
    cycle+=TinyServe;
    const auto circ=positive("cycle_two_gates",one,cycle);
    const auto& cd=circ.d;
    need(cd.neutral_open==2&&cd.neutral_close==2&&cd.joins==2&&cd.splits==2&&
         cd.initial_bus==100&&cd.largest_bus==110&&circ.p.final_cap[6]==100,
         "explicit_cycle_expected");

    constexpr std::array<std::string_view,6> select{
        Gap,Turn,Left,Right,"4 2 8 2 9\n","4 1 6 1 7\n"
    };
    std::bitset<64> seen;seen.set(0);
    std::string subset=head;
    unsigned last=0;
    for(unsigned j=1;j<=64;++j) {
        const unsigned a=j==64?0:(j^(j>>1));
        need(std::popcount(a^last)==1,"synthetic_gray");
        subset+=select[std::countr_zero(a^last)];
        seen.set(a);last=a;
    }
    subset+=TinyServe;
    need(seen.count()==64&&last==0,"synthetic_all_subsets");
    const auto seq=positive("two_lanes_gray64",one,subset);
    need(seq.p.O==66&&seq.p.final_cap==circ.p.final_cap&&seq.d.splits==seq.d.joins&&
         seq.d.neutral_open+seq.d.neutral_close>0,"synthetic_subset_expected");

    // Artificial strict-improvement control; no real output is published.
    const std::string old=q::plain(19,19,1);
    const auto old_pf=q::inspect(one,old);
    need(old_pf.complete&&q::math_and_source_agree(old_pf)&&old_pf.both.score.lo==10001,
         "old_synthetic_certificate");
    const auto strict=q::toy_compare(old,cycle,circ.proof,old_pf.both.score,true,true);
    need(strict.bytes==&cycle&&std::string_view(strict.reason)=="strict_artificial",
         "positive_guard_control");

    struct Negative {const char* label;std::string data;const char* reason;int cap=100;};
    const std::vector<Negative> neg={
        {"initial_same_count",toggled_header(head)+TinyServe,"shape_initial_mismatch"},
        {"padding",head+"4 19 0 19 1\n"+TinyServe,"shape_padding_off"},
        {"permanent_bus",head+"4 0 6 1 6\n"+TinyServe,"shape_wall_off"},
        {"out_of_lane",head+"4 0 0 0 1\n"+TinyServe,"shape_wall_off"},
        {"nonadjacent",head+"4 0 0 0 2\n"+TinyServe,"nonadjacent_wall"},
        {"serve_off",head+"1 0 6 0\n2 1 6\n","shape_serve_off"},
        {"pour_off",head+"1 19 19 0\n2 0 6\n","shape_pour_off"},
        {"head_aliased_hub",head+std::string(Left)+"1 1 5 0\n2 0 6\n","shape_head_to_bus"},
        {"empty_serve",head+"2 0 6\n","integer_serve_units"},
        {"not_dry",head+"1 0 6 0\n1 0 6 0\n2 0 6\n","integer_not_dry"},
        {"operation_cap",head+TinyServe+std::string(Gap),"operation_cap",2},
    };
    for(const auto& n:neg){
        auto protocol=one;protocol.t=n.cap;
        const auto valid_old=q::inspect(protocol,old);
        need(valid_old.complete&&q::math_and_source_agree(valid_old)&&
             range(valid_old.both.score,old_pf.both.score),"old_valid_under_refused_input_cap");
        const auto y=inspect_mask(protocol,n.data);
        const auto chosen=q::toy_compare(old,n.data,y,old_pf.both.score,true,true);
        need(!y.complete&&std::string_view(y.reason)==n.reason&&chosen.bytes==&old&&
             *chosen.bytes==old&&n.data!=old&&std::string_view(chosen.reason)==n.reason,
             "negative_keeps_old");
        std::cout<<"REJECT "<<n.label<<" phase="<<y.phase<<" reason="<<y.reason<<" old_kept=1\n";
    }
    std::cout<<"TOPOLOGY_SELFTEST positives=3 step_frames="<<six.d.checked+circ.d.checked+seq.d.checked
             <<" subsets=64 neutral_explicit=4 old_kept="<<neg.size()
             <<" positive_control=1 adopted=0 official=0\n";
}

} // namespace q20mask_lab

int main(int argc,char** argv) try {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    q20mass_lab::need(argc==3&&std::string_view(argv[1])=="test","artificial_usage");
    q20mass_lab::platform();
    q20mask_lab::all_checks(q20mass_lab::bytes(argv[2]));
    return 0;
} catch(const q20mass_lab::Refuse& e) {
    std::cerr<<"Q20_MASK_ABORT "<<e.why<<'\n';return 2;
} catch(const std::exception& e) {
    std::cerr<<"Q20_MASK_ABORT "<<e.what()<<'\n';return 2;
}
