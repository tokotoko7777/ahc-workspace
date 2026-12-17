namespace light4_48 {
using namespace std;
using tetra48::I;using tetra48::V;using tetra48::W;
constexpr I S=100000;
constexpr int q0=19,q=95,M=5;
using Clock=chrono::steady_clock;
struct Plan{
    int N=20,K=4,H=1000,T=0,D=0,q=95,pours=0,used=0;
    vector<vector<int>> horiz,vert;
    vector<array<int,5>> ops;
    vector<array<uint8_t,95>> recipes;
    vector<int> count,ready;
    vector<bool> awake;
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
struct Recipe{W w{};V r{};int pure=-1;};
struct Candidate{
    long long score=LLONG_MAX;
    Plan plate;
};
struct Lift{
    Candidate coarse,adj;
    int requests=0,tries=0,accepted=0,mixed=0;
    long long prep_us=0,greedy_us=0,adj_us=0,emit_us=0,total_us=0;
};
static long long usec(Clock::time_point t,Clock::time_point e){
    return chrono::duration_cast<chrono::microseconds>(e-t).count();
}
static uint64_t rng(uint64_t& s){
    uint64_t z=(s+=0x9e3779b97f4a7c15ULL);
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;
    z=(z^(z>>27))*0x94d049bb133111ebULL;
    return z^(z>>31);
}
static V subtract_scaled(V pigment,V target,I denominator){
    for(int j=0;j<3;++j)pigment[j]=denominator*(pigment[j]-target[j]);
    return pigment;
}
static long long expected(const vector<Recipe>& rows,int D,int pours){
    long double e=0;
    for(const auto& z:rows)e+=sqrtl(tetra48::dot(z.r,z.r));
    return 1+1LL*D*(pours-int(rows.size()))+llround(e/(q*1.L*S)*1e4L);
}
static Plan translate(const vector<Recipe>& rows,int N,int K,int H,int T,int D,const pathdose48::Layout& layout,int wantpours,int wantops){
    Plan p;p.N=N;p.K=K;p.H=H;p.T=T;p.D=D;p.recipes.resize(H);
    for(int i=0;i<H;++i){
        const auto& a=rows[i];auto& b=p.recipes[i];
        if(a.pure>=0){b[0]=255;b[1]=uint8_t(a.pure);continue;}
        int j=0;for(int c=0;c<K;++c)for(int k=0;k<a.w[c];++k)b[j++]=uint8_t(c);
        assert(j==q);
    }
    const auto size=strip48::size_of(p,true,true);
    assert(size.ops<=T&&size.ops==wantops&&size.pours==wantpours&&int(layout.paths.size())==K);
    pathdose48::emit(p,size,layout);
    return p;
}
template<class Solver>
static Lift build(const Solver& p,Clock::time_point stop,bool force){
    const auto begin=Clock::now();
    Lift out;
    assert(p.n==20&&p.k==4&&p.h==1000);
    const auto time=[&](auto margin){return !force&&Clock::now()+margin>=stop;};
    if(time(chrono::milliseconds(23)))return out;
    array<V,4> tube;
    vector<V> target(p.h);
    const auto cv=[](const auto& a){V r{};for(int j=0;j<3;++j)r[j]=llround(a[j]*S);return r;};
    for(int c=0;c<4;++c)tube[c]=cv(p.tube[c]);
    vector<Recipe> original(p.h);
    for(int i=0;i<p.h;++i){
        auto& r=original[i];target[i]=cv(p.target[i]);I cost=LLONG_MAX;
        for(int c=0;c<4;++c){
            const auto x=subtract_scaled(tube[c],target[i],q);
            if(const auto e=tetra48::dot(x,x);e<cost){cost=e;r.r=x;r.pure=c;}
        }
    }
    const auto prepared=Clock::now();
    out.prep_us=usec(begin,prepared);
    int ops=2*p.h,pours=p.h;
    W u{};
    for(int i=0;i<p.h;++i){
        if((i&15)==0&&time(chrono::milliseconds(14)))break;
        tetra48::Input a;a.q=q0;a.tube=tube;a.goal=target[i];
        for(int c=0;c<4;++c)a.cap[c]=q0-u[c]%q0;
        auto x=tetra48::nearest<true,true>(a);
        assert(x.feasible()&&tetra48::legal(a,x.weight));
        ++out.requests;
        auto& r=original[i];
        if(x.error*M*M>=tetra48::dot(r.r,r.r))continue;
        int dops=-1,dpours=-1;
        for(int c=0;c<4;++c)if(x.weight[c]){
            const auto z=ahc::batch_draw(q0,u[c],x.weight[c]);
            assert(z.allowed);dops+=2-int(z.depleted)+2*int(z.new_batch)-int(u[c]==0);
            dpours+=int(z.new_batch);
        }
        if(ops+dops>p.t)continue;
        ops+=dops;pours+=dpours;++out.mixed;r.pure=-1;
        for(int c=0;c<4;++c){
            const int used=x.weight[c];u[c]+=used;
            r.w[c]=used*M;
        }
        for(int j=0;j<3;++j){
            r.r[j]=-q*target[i][j];
            for(int c=0;c<4;++c)r.r[j]+=r.w[c]*tube[c][j];
        }
        assert(tetra48::dot(r.r,r.r)==x.error*M*M);
    }
    const auto greedy_done=Clock::now();out.greedy_us=usec(prepared,greedy_done);
    // All unconstructed requests remain a fully legal direct color. Even a
    // partially built branch must beat the completed integer answer explicitly.
    if(time(chrono::milliseconds(8)))return out;
    auto improved=original;
    // An i,i+1 update cannot affect any starts except i+1. No Fenwick or mask.
    vector<W> phase(p.h);
    W r{};
    for(int i=0;i<p.h;++i){
        phase[i]=r;
        for(int c=0;c<4;++c){
            r[c]+=improved[i].w[c];assert(r[c]<=q);
            if(r[c]==q)r[c]=0;
        }
    }
    const auto take=[](int r0,int k){
        const int r=r0+k;
        return r<=q?(r==q?0:r):-1;
    };
    uint64_t state=0x98a60572bae3ef9ULL;
    for(int it=0;it<6000;++it){
        if(!(it&63)&&time(chrono::milliseconds(6)))break;
        rng(state);const uint64_t v=rng(state),w=rng(state);
        const int i=int(v%(p.h-1)),j=i+1;
        ++out.tries;
        auto& x=improved[i];auto& y=improved[j];
        if(x.pure>=0||y.pure>=0)continue;
        int pc=0;array<int,6> pair{};
        for(int a=0;a<4;++a)for(int b=a+1;b<4;++b)if(x.w[a]&&y.w[a]&&x.w[b]&&y.w[b])pair[pc++]=a*4+b;
        if(!pc)continue;
        const int A=pair[w%pc]/4,B=pair[w%pc]%4;
        const int lo=max({-4,1-x.w[A],1-y.w[B]}),hi=min({4,x.w[B]-1,y.w[A]-1});
        const auto ok=[&](int c,int d){
            const int after=take(phase[i][c],x.w[c]+d);
            return after>=0&&take(after,y.w[c]-d)>=0;
        };
        const V diff=tetra48::sub(tube[A],tube[B]);
        const auto score=[](const V& a,const V& b){return sqrtl(tetra48::dot(a,a))+sqrtl(tetra48::dot(b,b));};
        long double best=score(x.r,y.r);int pick=0;V a0{},b0{};
        for(int d=lo;d<=hi;++d){
            if(!d||!ok(A,d)||!ok(B,-d))continue;
            V a=x.r,b=y.r;
            for(int c=0;c<3;++c){a[c]+=d*diff[c];b[c]-=d*diff[c];}
            const auto e=score(a,b);
            if(e<best-1e-8L)best=e,pick=d,a0=a,b0=b;
        }
        if(!pick)continue;
        ++out.accepted;
        const auto change=[&](int c,int d){
            const int old_end=take(phase[j][c],y.w[c]);assert(old_end>=0);
            x.w[c]+=d;y.w[c]-=d;
            phase[j][c]=take(phase[i][c],x.w[c]);
            assert(x.w[c]>0&&y.w[c]>0&&phase[j][c]>=0&&take(phase[j][c],y.w[c])==old_end);
        };
        change(A,pick);change(B,-pick);
        x.r=a0;y.r=b0;
    }
    const auto adj_done=Clock::now();out.adj_us=usec(greedy_done,adj_done);
    if(time(chrono::milliseconds(3)))return out;
    const auto layout=pathdose48::choose_layout(p.n,p.k,q);
    if(int(layout.paths.size())!=p.k)return out;
    out.coarse.score=expected(original,p.d,pours);
    out.adj.score=expected(improved,p.d,pours);
    assert(out.adj.score<=out.coarse.score);
    out.coarse.plate=translate(original,p.n,p.k,p.h,p.t,p.d,layout,pours,ops);
    out.adj.plate=translate(improved,p.n,p.k,p.h,p.t,p.d,layout,pours,ops);
    const auto end=Clock::now();out.emit_us=usec(adj_done,end);out.total_us=usec(begin,end);
    if(!force&&end>stop){out.coarse.score=out.adj.score=LLONG_MAX;}
    return out;
}
} // namespace light4_48
