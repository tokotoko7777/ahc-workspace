namespace k4dual48 {
using namespace std;
using tetra48::I;using tetra48::V;
using Clock=chrono::steady_clock;
struct Plan{
    int N=20,K=4,H=1000,T=0,D=0,q=19,pours=0,used=0;
    vector<vector<int>> horiz,vert;
    vector<array<int,5>> ops;
    void pour(int r,int c,int k){ops.push_back({1,r,c,k,0});++pours;}
    void edge(int r,int c,int y,int x){ops.push_back({4,r,c,y,x});}
    void print(ostream& out)const{
        for(const auto& v:horiz)for(int i=0;i<int(v.size());++i)out<<v[i]<<(i+1==int(v.size())?'\n':' ');
        for(const auto& v:vert)for(int i=0;i<int(v.size());++i)out<<v[i]<<(i+1==int(v.size())?'\n':' ');
        for(auto [op,r,c,y,x]:ops){
            out<<op<<' '<<r<<' '<<c;
            if(op==1)out<<' '<<y;
            if(op==4)out<<' '<<y<<' '<<x;
            out<<'\n';
        }
    }
};
struct Pick{
    long long score=LLONG_MAX,us=0;
    int done=0,wraps=0,walls=0;
    Plan p;
};
struct Build{
    bool eligible=false;
    Pick q19,q38;
    long long prep_us=0,total_us=0;
};
static long long usec(Clock::time_point t,Clock::time_point e) {
    return chrono::duration_cast<chrono::microseconds>(e-t).count();
}
constexpr int sufficient(int h,int k){
    // U chunks <= (K+1)m; the terminal phase term 2b-g-a <= K.
    return 2*h+2*(k+1)*h+k;
}
template<class Solver>
Build construct(const Solver& s,Clock::time_point start,bool force){
    Build b;
    if(s.k!=4||s.t<sufficient(s.h,s.k))return b;
    const auto begin=Clock::now();
    b.eligible=true;
    assert(s.n==20&&s.h==1000);
    vector<V> goals(s.h);
    array<V,4> tube;
    const auto cv=[](const auto& x){
        return V{llround(x[0]*100000),llround(x[1]*100000),llround(x[2]*100000)};
    };
    for(int c=0;c<4;++c)tube[c]=cv(s.tube[c]);
    for(int i=0;i<s.h;++i)goals[i]=cv(s.target[i]);
    vector<pair<I,int>> direct(s.h,{LLONG_MAX,0});
    for(int i=0;i<s.h;++i)
        for(int c=0;c<4;++c){
            const auto r=tetra48::sub(tube[c],goals[i]);
            const auto e=tetra48::dot(r,r);
            if(e<direct[i].first)direct[i]={e,c};
        }
    const auto prepared=Clock::now();b.prep_us=usec(begin,prepared);
    const auto plan=[&](int q,Clock::time_point cutoff){
        const auto now=Clock::now();Pick ans;
        vector<path_cross48::Request> w;w.reserve(s.h);
        long double err=0;
        for(int i=0;i<s.h;++i){
            if(!(i&15)&&!force&&Clock::now()+chrono::milliseconds(4)>=cutoff)break;
            const auto a=tetra48::nearest<true,true>({q,{q,q,q,q},tube,goals[i]});
            assert(a.feasible()&&a.error<=direct[i].first*q*q);
            const bool improved=a.error<direct[i].first*q*q;
            if(improved)w.push_back({-1,{a.weight.begin(),a.weight.end()}});
            else w.push_back({direct[i].second,vector<int>(4,0)});
            err+=sqrtl(a.error);
        }
        ans.done=int(w.size());
        if(ans.done==s.h&&(force||Clock::now()+chrono::milliseconds(2)<cutoff)){
            auto& p=ans.p;
            p.N=s.n;p.K=s.k;p.H=s.h;p.T=s.t;p.D=s.d;p.q=q;
            const auto g=pathdose48::choose_layout(p.N,2*p.K,p.q);
            assert(int(g.paths.size())==2*p.K);
            const auto z=path_cross48::size_of(p.q,p.K,w);
            assert(z.ops<=sufficient(p.H,p.K)&&z.ops<=p.T);
            path_cross48::emit(p,z,g,w);
            ans.walls=z.ops-p.H-z.pours;ans.wraps=z.wraps;
            if(force||Clock::now()<=cutoff)
                ans.score=1+I(p.D)*(z.pours-p.H)+llround(1e4L*err/(q*1e5L));
        }
        ans.us=usec(now,Clock::now());return ans;
    };
    b.q19=plan(19,start+chrono::milliseconds(29));
    b.q38=plan(38,start+chrono::milliseconds(80));
    b.total_us=usec(begin,Clock::now());return b;
}
} // namespace k4dual48
