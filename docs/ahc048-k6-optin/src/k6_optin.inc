// q30 older legitimate primary exact kernel/body: AHC048 K6 research.
// No other mode calls this namespace's construction function.
namespace k6pilot48 {
using namespace std;
using Clock=chrono::steady_clock;
constexpr int Q=30,K=6,N=20,H=1000;
constexpr int LIMIT=k4dual48::sufficient(H,K);
static_assert(LIMIT==16006);
inline bool eligible(int n,int k,int h,int t){return n==N&&k==K&&h==H&&t>=LIMIT;}

// For a nonconstant collinear tube set use endpoints only if the orthogonal
// projection of the goal is outside that segment (including its endpoints).
// Achieving a scalar endpoint can only use its duplicate tubes; all of the
// dose goes to the earliest label to preserve the original lexicographic tie.
struct Endpoints {
    k6::V anchor{},direction{};
    k6::I low=0,high=0;
    int first_low=0,first_high=0;
    bool line=true,point=true;
    explicit Endpoints(const k6::T& t):anchor(t[0]){
        for(int i=1;i<K;++i)if(t[i]!=anchor){direction=k6::minusv(t[i],anchor);point=false;break;}
        if(point)return;
        for(int i=0;i<K;++i){
            const auto v=k6::minusv(t[i],anchor);
            if(k6::cross(direction,v)!=k6::V{}){line=false;return;}
            const auto q=k6::dot(v,direction);
            if(q<low){low=q;first_low=i;}
            if(q>high){high=q;first_high=i;}
        }
    }
    int pure(k6::V g)const{
        if(!line)return -1;
        if(point)return 0;
        const auto a=k6::dot(k6::minusv(g,anchor),direction);
        return a<=low?first_low:a>=high?first_high:-1;
    }
};
struct Pick {
    long long score=LLONG_MAX;
    int done=0,operations=0,pours=0,wraps=0,shortcuts=0,spine=-1;
    uint64_t polls=0;
    string_view stop="before-plan";
    uint64_t hash=14695981039346656037ULL;
    k6::PlaneLog work;
    k4dual48::Plan plan;
    vector<k6::W> trace;
};
inline uint64_t fingerprint(uint64_t r,const k6::Ans& a){
    r=(r^uint64_t(a.e))*1099511628211ULL;
    for(int c:a.w)r=(r^uint64_t(c))*1099511628211ULL;
    return r;
}
template<class Solver>
Pick build(const Solver& s,Clock::time_point cut,bool force,bool trace,
           uint64_t node_limit=numeric_limits<uint64_t>::max()){
    assert(eligible(s.n,s.k,s.h,s.t));
    Pick z;
    const auto soon=[&](int margin){
        return !force&&Clock::now()+chrono::milliseconds(margin)>=cut;
    };
    if(soon(4)){z.stop="deadline-before-plan";return z;}
    const auto keep=[&](const k6::PlaneLog& log) {
        ++z.polls;
        if(k6::charge(log)>node_limit){z.stop="counter-cap";return false;}
        if(soon(4)){z.stop="deadline-during-plane";return false;}
        return true;
    };
    k6::T tubes{};
    const auto convert=[](const auto& x){
        k6::V v{};for(int j=0;j<3;++j){v[j]=llround(x[j]*100000);assert(0<=v[j]&&v[j]<=100000);}
        return v;
    };
    for(int c=0;c<K;++c)tubes[c]=convert(s.tube[c]);
    const Endpoints special(tubes);
    const auto geom=k6::prepare_plane(tubes);
    vector<path_cross48::Request> recipe;recipe.reserve(H);
    if(trace)z.trace.reserve(H);
    long double err=0.L;
    for(int i=0;i<H;++i){
        if(soon(4)){z.stop="deadline-before-target";break;}
        auto g=convert(s.target[i]);
        k6::Ans a;
        if(const int c=special.pure(g);c>=0){
            a.w[c]=Q;a.e=k6::err(k6::mul(k6::minusv(tubes[c],g),Q));++z.shortcuts;
        }else{
            auto exact=k6::plane_guarded(tubes,geom,g,Q,z.work,keep);
            if(!exact)break;
            a=*exact;
        }
        z.hash=fingerprint(z.hash,a);
        if(trace)z.trace.push_back(a.w);
        const auto pure=find(a.w.begin(),a.w.end(),Q);
        if(pure!=a.w.end())recipe.push_back({int(pure-a.w.begin()),vector<int>(K,0)});
        else recipe.push_back({-1,{a.w.begin(),a.w.end()}});
        err+=sqrtl(a.e)/(Q*1e5L);
    }
    z.done=int(recipe.size());
    if(z.done!=H)return z;
    if(soon(3)){z.stop="deadline-before-render";return z;}
    const auto layout=pathdose48::path_layout(N,2*K,Q,3);
    if(int(layout.paths.size())!=2*K)return z;
    const auto stat=path_cross48::size_of(Q,K,recipe);
    if(stat.ops>LIMIT||stat.ops>s.t||stat.pours>H+5)return z;
    auto& p=z.plan;
    p.N=N;p.K=K;p.H=H;p.T=s.t;p.D=s.d;p.q=Q;
    path_cross48::emit(p,stat,layout,recipe);
    z.operations=stat.ops;z.pours=stat.pours;z.wraps=stat.wraps;z.spine=layout.spine;
    if(!soon(0)){
        z.score=1+1LL*s.d*(stat.pours-H)+llround(1e4L*err);z.stop="complete";
    }else z.stop="deadline-after-render";
    return z;
}
inline bool select(const Pick& a,int arm,long long old,const string& prefix){
    assert(arm==1||arm==2);
    assert(!arm||old<LLONG_MAX); // existing legal fallback, even if this candidate is partial
    const bool complete=a.score<LLONG_MAX;
    if(complete&&!prefix.empty()){
        ofstream os(prefix+".k6.out");assert(os);a.plan.print(os);
        ofstream rx(prefix+".k6.dose");assert(rx&&a.trace.size()==H);
        rx<<H<<' '<<Q<<'\n';
        for(auto w:a.trace){for(int c=0;c<K;++c)rx<<w[c]<<(c+1==K?'\n':' ');}
    }
    const bool chosen=arm==2&&complete&&a.score<old;
    cerr<<"K6PILOT arm "<<arm<<" old "<<old<<" ready "<<complete<<" score "<<a.score
        <<" done "<<a.done<<" hash "<<a.hash<<" ops "<<a.operations<<" pours "<<a.pours
        <<" wraps "<<a.wraps<<" shortcuts "<<a.shortcuts<<" spine "<<a.spine
        <<" outer "<<a.work.outer<<" line "<<a.work.line_eval<<" leaf "<<a.work.points
        <<" charge "<<k6::charge(a.work)<<" polls "<<a.polls<<" stop "<<a.stop<<" chosen "<<(chosen?Q:0)<<" actual "<<(chosen?a.score:old)<<'\n';
    if(chosen)a.plan.print(cout);
    return chosen;
}
} // namespace k6pilot48
