#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include <sys/resource.h>
#include <time.h>
#include "tetra48.hpp"
#include "batch_lane.hpp"
using namespace std;
using namespace tetra48;
constexpr I S=100000;
static V readv(istream& in){
    V x{};
    for(auto& z:x){
        string s;assert(in>>s);
        auto p=s.find('.');
        if(p==string::npos){z=stoll(s)*S;continue;}
        string b=s.substr(p+1);assert(1<=b.size()&&b.size()<=5);
        while(b.size()<5)b.push_back('0');
        z=stoll(s.substr(0,p))*S+stoll(b);
        assert(0<=z&&z<=S);
    }
    return x;
}
static double cpu(){
    timespec t{};clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);
    return t.tv_sec+t.tv_nsec*1e-9;
}
static I legal_recipes(int q,W caps){
    const auto tet=[](I m)->I{return m<0?0:(m+1)*(m+2)*(m+3)/6;};
    I n=0;
    for(unsigned bits=0;bits<16;++bits){
        int m=q;
        for(int k=0;k<4;++k)if(bits>>k&1U)m-=caps[k]+1;
        n+=(popcount(bits)&1)?-tet(m):tet(m);
    }
    return n;
}
struct Row{
    W ready{},w{};
    int pure=0,type=3,dops=0,dpaint=0;
    I residual=0,total_feasible=-1,uncon=-1,con=-1;
    bool asked=false,uncon_weight_invalid=false;
};
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==6);
    const string mode=argv[1],path=argv[4];
    const int q=stoi(argv[2]),budget_ms=stoi(argv[3]);assert(q==19||q==95);
    const bool diag=mode=="diag",brute=mode=="brute",fast=mode=="fast";
    assert(((diag&&budget_ms==0)||(!diag&&budget_ms>0))&&(diag||brute||fast));
    const int serial=stoi(argv[5]);
    int n,k,h,T,D;assert(cin>>n>>k>>h>>T>>D);assert(n==20&&k==4&&h==1000);
    array<V,4> tube;for(auto& x:tube)x=readv(cin);
    vector<V> target(h);for(auto& x:target)x=readv(cin);
    vector<Row> rows(h);
    for(int i=0;i<h;++i){
        I e=INF;int arg=0;
        for(int c=0;c<4;++c)if(const auto j=dot(sub(tube[c],target[i]),sub(tube[c],target[i]));j<e){e=j;arg=c;}
        rows[i].residual=e*I(q)*q;rows[i].pure=arg;
    }
    using Clock=chrono::steady_clock;
    const auto wt=Clock::now();const auto ct=cpu();
    W used{},occurs{};
    int ops=2*h,pours=h,mixed=0,asked=0,skipped_pure=0,skipped_budget=0,miss=0,forced=0,
        lost_vector=0,lost_value=0,nonstart=0;
    I feasible_total=0;
    long double minfree_total=0.,mincap_total=0.;
    bool time_out=false;
    int crossed=0;
    for(int i=0;i<h;++i){
        auto& r=rows[i];
        for(int c=0;c<4;++c)r.ready[c]=q-used[c]%q;
        const int available=accumulate(r.ready.begin(),r.ready.end(),0);
        assert(available>=q&&available%q==0);
        if(time_out){++nonstart;continue;}
        if(!diag&&cpu()-ct>=budget_ms*.001){time_out=true;++nonstart;continue;}
        const Input p{q,r.ready,tube,target[i]};
        const auto sol=brute?exhaustive(p):nearest<true,true>(p);
        if(!diag&&cpu()-ct>=budget_ms*.001){time_out=true;++crossed;++nonstart;continue;}
        r.asked=true;++asked;
        assert(sol.feasible()&&legal(p,sol.weight));r.con=sol.error;
        forced+=available==q;
        if(diag){
            Input all=p;all.cap.fill(q);
            const auto free=nearest<true,true>(all);
            assert(free.feasible()&&free.error<=sol.error);
            r.uncon=free.error;
            r.uncon_weight_invalid=!legal(p,free.weight);
            r.total_feasible=legal_recipes(q,r.ready);
            assert(r.total_feasible>0);
            assert((available!=q)||r.total_feasible==1);
            lost_vector+=r.uncon_weight_invalid;
            lost_value+=free.error<sol.error;
            minfree_total+=sqrtl(free.error)/(q*1.L*S);
            mincap_total+=sqrtl(sol.error)/(q*1.L*S);
            feasible_total+=r.total_feasible;
        }
        if(sol.error>=r.residual){r.type=1;++skipped_pure;continue;}
        int a=-1,b=-1;
        for(int c=0;c<4;++c)if(sol.weight[c]){
            const auto v=ahc::batch_draw(q,used[c],sol.weight[c]);assert(v.allowed);
            a+=2-int(v.depleted)+2*int(v.new_batch)-int(used[c]==0);
            b+=int(v.new_batch);
        }
        if(ops+a>T){r.type=2;++skipped_budget;continue;}
        r.type=0;r.w=sol.weight;r.dops=a;r.dpaint=b;r.residual=sol.error;
        ++mixed;ops+=a;pours+=b;
        for(int c=0;c<4;++c){used[c]+=sol.weight[c];occurs[c]+=sol.weight[c]>0;}
    }
    const auto spent=cpu()-ct;
    const double wall=chrono::duration<double>(Clock::now()-wt).count();
    assert(asked+nonstart==h&&asked==mixed+skipped_pure+skipped_budget+miss);
    int fills=0,opens=0,cuts=0,refill_closures=0,leftover=0;
    for(int c=0;c<4;++c)if(used[c]){
        const auto z=ahc::batch_usage(q,used[c]);
        fills+=z.fills;opens+=occurs[c];
        cuts+=occurs[c]-int(z.depleted);refill_closures+=int(z.fills)-1;
        leftover+=int(z.fills)*q-used[c];
    }
    const int toggles=opens+cuts+refill_closures;
    assert(ops==h+pours+toggles&&ops<=T);
    assert(pours==h-mixed+fills&&leftover==q*(pours-h));
    long double err=0;
    for(const auto& r:rows)err+=sqrtl(r.residual)/(q*1.L*S);
    rusage rss{};getrusage(RUSAGE_SELF,&rss);
    cout<<mode<<'\t'<<q<<'\t'<<serial<<'\t'<<T<<'\t'<<D<<'\t'<<mixed<<'\t'<<asked<<'\t'<<skipped_pure<<'\t'
        <<skipped_budget<<'\t'<<nonstart<<'\t'<<crossed<<'\t'<<forced<<'\t'<<pours<<'\t'<<leftover<<'\t'<<ops<<'\t'
        <<toggles<<'\t'<<opens<<'\t'<<cuts<<'\t'<<refill_closures<<'\t'<<lost_vector<<'\t'<<lost_value<<'\t'
        <<feasible_total<<'\t'<<setprecision(16)<<err<<'\t'<<minfree_total<<'\t'<<mincap_total<<'\t'
        <<1+1LL*D*(pours-h)+llround(1e4*err)<<'\t'<<spent<<'\t'<<wall<<'\t'<<rss.ru_maxrss<<'\t'<<0<<'\n';
    ofstream f(path);assert(f);
    f<<"i\ttype\tpure\tcap0\tcap1\tcap2\tcap3\tw0\tw1\tw2\tw3\tcost2\tcon2\tuncon2\tpossible\tinvalid_free\tops_delta\tpours_delta\n";
    for(int i=0;i<h;++i){
        const auto& r=rows[i];
        f<<i<<'\t'<<r.type<<'\t'<<r.pure;
        for(int z:r.ready)f<<'\t'<<z;
        for(int z:r.w)f<<'\t'<<z;
        f<<'\t'<<r.residual<<'\t'<<r.con<<'\t'<<r.uncon<<'\t'<<r.total_feasible<<'\t'
            <<r.uncon_weight_invalid<<'\t'<<r.dops<<'\t'<<r.dpaint<<'\n';
    }
}
