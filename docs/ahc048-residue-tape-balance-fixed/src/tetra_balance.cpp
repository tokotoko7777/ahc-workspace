#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include <time.h>
#include "tetra48.hpp"
#include "qbatch_mask.hpp"
using namespace std;
using namespace tetra48;
using batch_mask::Tree;
constexpr I S=100000;
constexpr int Q=95,LIFT=5;
static_assert(Q==19*LIFT);
static V readv(istream& in){
    V x{};
    for(auto& z:x){
        string s;assert(in>>s);auto p=s.find('.');
        if(p==string::npos){z=stoll(s)*S;assert(0<=z&&z<=S);continue;}
        string b=s.substr(p+1);assert(1<=b.size()&&b.size()<=5);
        while(b.size()<5)b.push_back('0');
        z=stoll(s.substr(0,p))*S+stoll(b);assert(0<=z&&z<=S);
    }
    return x;
}
static double cpu(){
    timespec t{};clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);
    return t.tv_sec+t.tv_nsec*1e-9;
}
struct Fenwick{
    vector<int> t;
    explicit Fenwick(int n):t(n+1){}
    void add(int i,int d){for(++i;i<int(t.size());i+=i&-i)t[i]+=d;}
    int before(int i)const{int s=0;for(;i;i-=i&-i)s+=t[i];return s;}
};
struct Row{W w{};int type=0,pure=0;V target{},r{};};
static V residual(const Row& a,const array<V,4>& tube){
    V ret{};
    for(int d=0;d<3;++d){
        ret[d]=-Q*a.target[d];
        if(a.type)ret[d]+=Q*tube[a.pure][d];
        else for(int c=0;c<4;++c)ret[d]+=a.w[c]*tube[c][d];
    }
    return ret;
}
struct Stats{
    long double cmye=0;
    int ops=0,pours=0,toggles=0,left=0,mixed=0;
    W u{},v{},stock{};
    friend bool operator==(const Stats&,const Stats&)=default;
    I cost(int D)const{return 1+I(D)*(pours-1000)+llround(cmye*1e4L);}
};
static Stats scanall(const vector<Row>& a,const array<V,4>& tube){
    Stats z;const int h=a.size();z.ops=h;
    for(const auto& t:a){
        const auto re=residual(t,tube);assert(re==t.r);
        z.cmye+=sqrtl(dot(re,re))/(Q*1.L*S);
        if(t.type){++z.pours;assert(accumulate(t.w.begin(),t.w.end(),0)==0);continue;}
        ++z.mixed;assert(accumulate(t.w.begin(),t.w.end(),0)==Q);
        for(int c=0;c<4;++c){
            const int k=t.w[c],r=z.u[c]%Q;
            assert(0<=k&&k<=Q-r);
            z.u[c]+=k;z.v[c]+=k>0;z.stock[c]=z.u[c]%Q;
        }
    }
    for(int c=0;c<4;++c)if(z.u[c]){
        const int A=(z.u[c]+Q-1)/Q,E=z.u[c]/Q;
        z.pours+=A;z.toggles+=2*z.v[c]-E+A-1;z.left+=A*Q-z.u[c];
    }
    z.ops+=z.pours+z.toggles;
    assert(z.left==Q*(z.pours-h));return z;
}
struct Counts{
    uint64_t proposed=0,bothmix=0,eligible=0,deltas=0,ok=0,pair_good=0,accept=0,i_len=0;
    long double gain=0;
};
static uint64_t rng(uint64_t& s){
    uint64_t z=(s+=0x9e3779b97f4a7c15ULL);
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;
    z=(z^(z>>27))*0x94d049bb133111ebULL;
    return z^(z>>31);
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==8);
    string mode=argv[1],arm=argv[2],oldpath=argv[3],newpath=argv[4],histpath=argv[5];
    const int iterations=stoi(argv[6]),repeats=stoi(argv[7]);
    assert(iterations>=0&&repeats>0);
    const bool verify=mode=="verify",useTree=verify||mode=="tree",useScan=verify||mode=="scan",adj=arm=="adj";
    assert((useTree||useScan)&&(adj||arm=="nonadj"));
    int n,k,h,T,D;assert(cin>>n>>k>>h>>T>>D&&n==20&&k==4&&h==1000);
    array<V,4> tube;for(auto& c:tube)c=readv(cin);
    vector<Row> base(h);
    for(auto& x:base)x.target=readv(cin);
    ifstream f(oldpath);assert(f);string l;getline(f,l);
    for(int i=0;i<h;++i){
        assert(getline(f,l));istringstream stream(l);
        int j;assert(stream>>j>>base[i].type>>base[i].pure&&i==j&&0<=base[i].pure&&base[i].pure<4);
        for(int c=0;c<4;++c)assert(stream>>j);
        for(int& x:base[i].w){assert(stream>>x);x*=LIFT;}
        I expected;assert(stream>>expected);
        base[i].r=residual(base[i],tube);
        assert(dot(base[i].r,base[i].r)==expected*LIFT*LIFT);
    }
    assert(!getline(f,l));
    const auto before=scanall(base,tube);assert(before.ops<=T);
    vector<Row> final_plan;
    array<Counts,4> results;
    string last_trace;
    double set_sec=0,search_sec=0;
    for(int rep=0;rep<repeats;++rep){
        const double st=cpu();
        auto a=base;
        vector<Tree> trees;trees.reserve(4);
        vector<Fenwick> sums;sums.reserve(4);
        for(int c=0;c<4;++c){
            vector<int> x(h);
            sums.emplace_back(h);
            for(int i=0;i<h;++i){
                x[i]=a[i].w[c];
                if(x[i])sums.back().add(i,x[i]);
            }
            if(useTree){
                trees.emplace_back(Q,x);
                const auto s=trees.back().all();
                assert(trees.back().algebra().contains(s.starts,0)&&s.units==uint64_t(before.u[c])&&s.positive==uint64_t(before.v[c]));
            }
        }
        array<Counts,4> counts{};
        vector<array<int,5>> history;
        history.reserve(iterations/8);
        uint64_t state=0x98a60572bae3ef9ULL;
        const double begin=cpu();set_sec+=begin-st;
        for(int p=0;p<iterations;++p){
            const auto u=rng(state),v=rng(state),w=rng(state);
            const int grp=adj?0:p%4,span=adj?1:2+int(u%array<int,4>{7,31,127,h-2}[grp]);
            const int i=int(v%(h-span)),j=i+span;
            Counts& ct=counts[grp];++ct.proposed;ct.i_len+=span;
            auto& x=a[i];auto& y=a[j];
            if(x.type||y.type)continue;
            ++ct.bothmix;
            array<int,6> ps{};int pc=0;
            for(int A=0;A<4;++A)for(int B=A+1;B<4;++B)
                if(x.w[A]&&y.w[A]&&x.w[B]&&y.w[B])ps[pc++]=4*A+B;
            if(!pc)continue;
            ++ct.eligible;
            const int A=ps[w%pc]/4,B=ps[w%pc]%4;
            const int lo=max({-4,1-x.w[A],1-y.w[B]}),hi=min({4,x.w[B]-1,y.w[A]-1});
            const int startA=sums[A].before(i)%Q,startB=sums[B].before(i)%Q;
            const auto& block=batch_mask::Algebra(Q);
            batch_mask::Summary pA=block.identity(),pB=pA;
            if(useTree&&span>1){pA=trees[A].range(i+1,j);pB=trees[B].range(i+1,j);}
            const auto tree_ok=[&](int c,int d,int r,const batch_mask::Summary& middle){
                return block.take(r,x.w[c]+d)&&block.advance(r,middle)&&block.take(r,y.w[c]-d);
            };
            const auto scan_ok=[&](int c,int d,int r){
                for(int z=i;z<=j;++z){
                    const int take=a[z].w[c]+(z==i?d:(z==j?-d:0));
                    if(take>Q-r)return false;
                    r+=take;if(r==Q)r=0;
                }
                return true;
            };
            const V diff=sub(tube[A],tube[B]);
            const auto score=[&](const V& r,const V& s){return sqrtl(dot(r,r))+sqrtl(dot(s,s));};
            long double old=score(x.r,y.r),best=old;
            int chosen=0;bool any=false;V bx{},by{};
            for(int d=lo;d<=hi;++d){
                if(!d)continue;
                ++ct.deltas;
                const bool ok1=useTree&&tree_ok(A,d,startA,pA)&&tree_ok(B,-d,startB,pB);
                const bool ok2=useScan&&scan_ok(A,d,startA)&&scan_ok(B,-d,startB);
                if(verify){
                    assert(tree_ok(A,d,startA,pA)==scan_ok(A,d,startA));
                    assert(tree_ok(B,-d,startB,pB)==scan_ok(B,-d,startB));
                    assert(ok1==ok2);
                }
                if(!(useTree?ok1:ok2))continue;
                ++ct.ok;any=true;
                V rx=x.r,ry=y.r;
                for(int t=0;t<3;++t){const I q=I(d)*diff[t];rx[t]+=q;ry[t]-=q;}
                if(const auto val=score(rx,ry);val<best-1e-8L){best=val;chosen=d;bx=rx;by=ry;}
            }
            ct.pair_good+=any;
            if(!chosen)continue;
            ++ct.accept;ct.gain+=(old-best)/(Q*1.L*S);
            const W t=x.w,s=y.w;
            x.w[A]+=chosen;x.w[B]-=chosen;
            y.w[A]-=chosen;y.w[B]+=chosen;
            x.r=bx;y.r=by;
            sums[A].add(i,chosen);sums[A].add(j,-chosen);
            sums[B].add(i,-chosen);sums[B].add(j,chosen);
            if(useTree)for(int c:{A,B}){trees[c].set(i,x.w[c]);trees[c].set(j,y.w[c]);}
            assert(x.r==residual(x,tube)&&y.r==residual(y,tube));
            assert(x.w[A]&&x.w[B]&&y.w[A]&&y.w[B]&&t[A]+s[A]==x.w[A]+y.w[A]&&t[B]+s[B]==x.w[B]+y.w[B]);
            history.push_back({i,j,A,B,chosen});
        }
        search_sec+=cpu()-begin;
        if(rep+1!=repeats)continue;
        ostringstream record;
        record<<"i\tj\tA\tB\tdelta\n";
        for(auto& e:history)record<<e[0]<<'\t'<<e[1]<<'\t'<<e[2]<<'\t'<<e[3]<<'\t'<<e[4]<<'\n';
        last_trace=record.str();results=counts;final_plan=move(a);
    }
    const auto after=scanall(final_plan,tube);
    assert(before.u==after.u&&before.v==after.v&&before.stock==after.stock&&before.ops==after.ops&&before.pours==after.pours&&before.left==after.left&&after.ops<=T);
    long double gain=0;
    for(const auto& x:results)gain+=x.gain;
    assert(abs(before.cmye-after.cmye-gain)<1e-12);
    auto longest=adj?1:4;
    for(int g=0;g<longest;++g){
        const auto& x=results[g];
        cout<<mode<<'\t'<<arm<<'\t'<<g<<'\t'<<x.proposed<<'\t'<<x.bothmix<<'\t'<<x.eligible<<'\t'
            <<x.deltas<<'\t'<<x.ok<<'\t'<<x.pair_good<<'\t'<<x.accept<<'\t'<<x.i_len<<'\t'<<setprecision(17)
            <<x.gain<<'\t'<<before.cmye<<'\t'<<after.cmye<<'\t'<<before.cost(D)<<'\t'<<after.cost(D)<<'\t'
            <<before.ops<<'\t'<<before.pours<<'\t'<<before.left<<'\t'<<before.mixed<<'\t'
            <<set_sec/repeats<<'\t'<<search_sec/repeats<<'\t'<<T<<'\t'<<D<<'\n';
    }
    ofstream out(newpath),hist(histpath);
    assert(out&&hist);
    out<<"i\ttype\tpure\tw0\tw1\tw2\tw3\tr0\tr1\tr2\n";
    for(int i=0;i<h;++i){
        const auto& e=final_plan[i];out<<i<<'\t'<<e.type<<'\t'<<e.pure;
        for(auto v:e.w)out<<'\t'<<v;
        for(auto v:e.r)out<<'\t'<<v;
        out<<'\n';
    }
    hist<<last_trace;
}
