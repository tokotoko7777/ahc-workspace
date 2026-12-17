
namespace k5pilot48 {
using namespace std;
using Clock=chrono::steady_clock;
constexpr int H5=1000;
constexpr int K5=5;
constexpr int LIMIT=k4dual48::sufficient(H5,K5);
static_assert(LIMIT==14005);
struct Pick {
    long long score=LLONG_MAX,us=0;
    int done=0,ops=0,wraps=0;
    uint64_t hash=14695981039346656037ULL;
    k4dual48::Plan p;
};
struct Both {Pick q19,q38;long long us=0;};
inline uint64_t accumulate_hash(uint64_t x,const exact5grid::Ans& a) {
    x=(x^uint64_t(a.err))*1099511628211ULL;
    for(int w:a.w)x=(x^uint64_t(w))*1099511628211ULL;
    return x;
}
template<class Solver>
Both build(const Solver& s,Clock::time_point start,bool force) {
    assert(s.k==K5&&s.n==20&&s.h==H5&&s.t>=LIMIT);
    const auto tb=Clock::now();
    exact5grid::T t{};
    vector<exact5grid::V> goals(s.h);
    for(int i=0;i<5;++i)for(int c=0;c<3;++c)t[i][c]=llround(100000*s.tube[i][c]);
    for(int i=0;i<s.h;++i)for(int c=0;c<3;++c)goals[i][c]=llround(100000*s.target[i][c]);
    exact5grid::Bank bank(t);
    vector<exact5grid::Ans> warm;warm.reserve(s.h);
    const auto plan=[&](int q,Clock::time_point cut) {
        const auto st=Clock::now();Pick ans;
        vector<path_cross48::Request> w;w.reserve(s.h);
        long double err=0.;
        exact5grid::Counts counts;
        for(int i=0;i<s.h;++i) {
            if(!force&&!(i&7)&&Clock::now()+chrono::milliseconds(5)>=cut)break;
            exact5grid::Ans a;
            if(q==19){a=exact5grid::exact<2>(bank,goals[i],q,counts);warm.push_back(a);}
            else a=exact5grid::exact<4>(bank,goals[i],q,counts,int(warm.size())==s.h?&warm[i]:nullptr);
            ans.hash=accumulate_hash(ans.hash,a);
            const int n=count_if(a.w.begin(),a.w.end(),[](int x){return x>0;});
            if(n==1)w.push_back({int(find(a.w.begin(),a.w.end(),q)-a.w.begin()),vector<int>(5,0)});
            else w.push_back({-1,{a.w.begin(),a.w.end()}});
            err+=sqrtl(a.err)/(q*1e5L);
        }
        ans.done=int(w.size());
        if(ans.done==s.h&&(force||Clock::now()+chrono::milliseconds(3)<cut)) {
            auto& p=ans.p;p.N=s.n;p.K=s.k;p.H=s.h;p.T=s.t;p.D=s.d;p.q=q;
            const auto g=pathdose48::choose_layout(s.n,2*s.k,q);
            assert(int(g.paths.size())==2*s.k);
            const auto z=path_cross48::size_of(q,s.k,w);
            assert(z.ops<=LIMIT&&z.ops<=s.t&&z.pours<=s.h+4);
            path_cross48::emit(p,z,g,w);
            ans.ops=z.ops;ans.wraps=z.wraps;
            if(force||Clock::now()<=cut)
                ans.score=1+1LL*s.d*(z.pours-s.h)+llround(1e4L*err);
        }
        ans.us=k4dual48::usec(st,Clock::now());return ans;
    };
    Both b;
    b.q19=plan(19,start+chrono::milliseconds(100));
    b.q38=plan(38,start+chrono::milliseconds(160));
    b.us=k4dual48::usec(tb,Clock::now());
    return b;
}
static bool select(Both& b,int arm,long long old) {
    assert(arm>=1&&arm<=3);
    const auto& a=b.q19;const auto& d=b.q38;
    const auto& p=(arm==3&&d.score<a.score)?d:a;
    const bool ok=arm!=1&&p.score<old;
    cerr<<"K5PILOT arm "<<arm<<" old "<<old<<" q19 "<<a.score<<" q38 "<<d.score
        <<" n19 "<<a.done<<" n38 "<<d.done<<" w19 "<<a.hash<<" w38 "<<d.hash
        <<" ops19 "<<a.ops<<" ops38 "<<d.ops<<" pours19 "<<a.p.pours<<" pours38 "<<d.p.pours
        <<" wraps19 "<<a.wraps<<" wraps38 "<<d.wraps<<" us19 "<<a.us<<" us38 "<<d.us<<" build_us "<<b.us
        <<" chosen "<<(ok?p.p.q:0)<<" actual "<<(ok?p.score:old)<<'\n';
    if(ok)p.p.print(cout);
    return ok;
}
} // namespace k5pilot48
