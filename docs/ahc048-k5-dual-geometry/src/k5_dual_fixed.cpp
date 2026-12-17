#pragma GCC optimize("O3")
#include <bits/stdc++.h>
// The build extracts only exact, hash-pinned helpers from the protected 111 source.
#include "k4_helpers.inc"
using namespace std;
using tetra48::V;using tetra48::I;using tetra48::addmul;using tetra48::dot;using tetra48::scale;using tetra48::sub;
using W5=array<int,5>;
struct Result {
    I e=LLONG_MAX;
    W5 w{};
    friend bool operator==(const Result&,const Result&)=default;
};
static void offer(Result& r,I d,const W5& w) {
    if(d<r.e||(d==r.e&&w>r.w))r={d,w};
}
static void check(const Result& s,int q,const array<V,5>& tubes,V goal){
    V r=scale(goal,-q);
    for(int i=0;i<5;++i){assert(s.w[i]>=0);r=addmul(r,tubes[i],s.w[i]);}
    assert(accumulate(s.w.begin(),s.w.end(),0)==q&&dot(r,r)==s.e);
}
static Result four(int q,const array<V,5>& x,V goal) {
    Result r;
    for(int skip=0;skip<5;++skip) {
        array<V,4> t{};array<int,4> map{};
        for(int i=0,j=0;i<5;++i)if(i!=skip){map[j]=i;t[j++]=x[i];}
        const auto a=tetra48::nearest<true,true>({q,{q,q,q,q},t,goal});
        W5 w{};for(int j=0;j<4;++j)w[map[j]]=a.weight[j];
        offer(r,a.error,w);
    }
    check(r,q,x,goal);return r;
}
static Result five(int q,const array<V,5>& x,V g){
    const V d=scale(sub(x[4],g),q), a=sub(x[0],x[4]), b=sub(x[1],x[4]), c=sub(x[2],x[4]), u=sub(x[3],x[4]);
    const I A=dot(u,u);
    Result res;
    for(int j=0;j<=q;++j){
        const V dj=addmul(d,a,j);
        for(int k=0;k+j<=q;++k){
            auto p=addmul(dj,b,k);
            for(int l=0;l<=q-j-k;++l,p=addmul(p,c,1)){
                const int m=q-j-k-l;
                int v=m;
                if(A){
                    const I n=-dot(p,u);
                    if(n<=0)v=0;
                    else if(n<I(m)*A){const I below=n/A;v=int(below+(2*(n%A)>=A));}
                }
                const V r=addmul(p,u,v);
                offer(res,dot(r,r),{j,k,l,v,m-v});
            }
        }
    }
    check(res,q,x,g);return res;
}
static array<Result,2> brute(int q,const array<V,5>& x,V g){
    const V d=scale(sub(x[4],g),q), a=sub(x[0],x[4]), b=sub(x[1],x[4]), c=sub(x[2],x[4]), u=sub(x[3],x[4]);
    array<Result,2> z;
    for(int i=0;i<=q;++i){
        const V di=addmul(d,a,i);
        for(int j=0;i+j<=q;++j){
            const V dij=addmul(di,b,j);
            for(int k=0;i+j+k<=q;++k){
                auto r=addmul(dij,c,k);
                const int m=q-i-j-k;
                for(int l=0;l<=m;++l,r=addmul(r,u,1)){
                    const I e=dot(r,r);
                    const W5 w={i,j,k,l,m-l};
                    offer(z[1],e,w);
                    if(!i||!j||!k||!l||l==m)offer(z[0],e,w);
                }
            }
        }
    }
    return z;
}
static void toy() {
    std::mt19937 rng(4805001);
    int smoke=0;
    for(int i=0;i<120;++i){
        array<V,5> v;
        const int q=1+i%9;
        for(auto& p:v)for(auto& d:p)d=rng()%(1+i%8);
        V g;for(auto& d:g)d=rng()%9;
        if(i%5==0)v[1]=v[2];
        const auto a=brute(q,v,g);
        assert(a[0]==four(q,v,g)&&a[1]==five(q,v,g));
        ++smoke;
    }
    for(int q:{5,19,38}) {
        const I B=q+1;
        array<V,5> v={V{q,0,0},V{q*B,0,0},V{q*B*B,0,0},V{0,q,0},V{0,q*B,0}};
        W5 w={q-4,1,1,1,1}; // unique five-positive solution by base-(q+1) encoding
        V g={q-4+B+B*B,1+B,0};
        const auto b=brute(q,v,g);
        assert((b[1]==Result{0,w})&&b[0].e>0&&four(q,v,g)==b[0]&&five(q,v,g)==b[1]);
        cout<<"digital\t"<<q<<'\t'<<b[0].e<<'\t'<<b[1].e<<'\n';
    }
    cout<<"toy_checks\t"<<smoke<<'\n';
}
static void layout_check(const pathdose48::Layout& l,int lanes,int q) {
    assert(l.n==20&&int(l.paths.size())==lanes&&l.spine==0);
    array<int,400> seen{};
    for(int r=0;r<20;++r)seen[20*r]=1;
    for(auto& path:l.paths){
        assert(int(path.size())==q&&path[0]%20==1);
        for(int i=0;i<q;++i){
            int v=path[i];assert(0<=v&&v<400&&v%20!=0&&++seen[v]==1);
            if(i){const int u=path[i-1];assert(abs(u%20-v%20)+abs(u/20-v/20)==1);}
        }
    }
    assert(count(seen.begin(),seen.end(),1)==20+lanes*q);
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc==2&&string(argv[1])=="toy"){toy();return 0;}
    assert(argc==4);
    const int q=atoi(argv[1]);assert(q==19||q==38);
    const int mode=atoi(argv[2]);assert(0<=mode&&mode<=2); // four, exact five, deliberately wrapping physical stress
    const int nb=atoi(argv[3]);assert(0<=nb&&nb<=1000);
    k4dual48::Plan p; p.q=q;
    cin>>p.N>>p.K>>p.H>>p.T>>p.D;
    assert(p.N==20&&p.K==5&&p.H==1000&&p.T>=14005);
    array<V,5>x;vector<V>goal(p.H);
    auto read=[&](V& v){for(I& a:v){double y;cin>>y; a=llround(1e5*y);assert(0<=a&&a<=100000);}};
    for(auto& t:x)read(t);
    for(auto& g:goal)read(g);
    auto l=pathdose48::choose_layout(20,10,q);layout_check(l,10,q);
    assert(pathdose48::choose_layout(20,10,39).paths.size()<10);
    assert(pathdose48::choose_layout(20,12,19).paths.size()==12);
    assert(pathdose48::choose_layout(20,12,38).paths.size()<12);
    vector<path_cross48::Request> req;req.reserve(p.H);
    long double err=0.;
    int strict=0,unequal=0,maxsup=0;
    for(int i=0;i<p.H;++i) {
        W5 w{};
        if(mode==2){w.fill(1);w[i%5]+=q-5;if(i==p.H-1){--w[i%5];++w[(i+1)%5];}}
        else {
            const auto a=four(q,x,goal[i]),b=five(q,x,goal[i]);
            assert(b.e<=a.e);
            if(i<nb) {
                const auto oracle=brute(q,x,goal[i]);
                assert(a==oracle[0]&&b==oracle[1]);
            }
            strict+=b.e<a.e;
            unequal+=b.w!=a.w;
            w=(mode==0?a:b).w;
        }
        const int pos=count_if(w.begin(),w.end(),[](int n){return n>0;});maxsup=max(maxsup,pos);
        auto r=scale(goal[i],-q);
        for(int c=0;c<5;++c)r=addmul(r,x[c],w[c]);
        err+=sqrtl(dot(r,r))/(q*1e5L);
        if(pos==1)req.push_back({int(find(w.begin(),w.end(),q)-w.begin()),vector<int>(5,0)});
        else req.push_back({-1,{w.begin(),w.end()}});
    }
    auto s=path_cross48::size_of(q,p.K,req);
    assert(s.ops<=p.T&&s.ops<=k4dual48::sufficient(p.H,p.K)&&s.pours<=1004);
    if(mode==0)assert(s.ops<=12005);
    if(mode==2)assert(s.wraps>0&&s.isolated==5&&maxsup==5);
    path_cross48::emit(p,s,l,req);p.print(cout);
    const I score=1+I(p.D)*(p.pours-p.H)+llround(1e4L*err);
    cerr<<"{\"K\":5,\"q\":"<<q<<",\"mode\":"<<mode<<",\"spine\":"<<l.spine<<",\"spine_cells\":20"
        <<",\"allocated_lane_cells\":"<<10*q<<",\"active_lanes\":"<<p.used<<",\"strict_five\":"<<strict<<",\"changed_five\":"<<unequal
        <<",\"max_support\":"<<maxsup<<",\"pours\":"<<s.pours<<",\"ops\":"<<s.ops<<",\"wraps\":"<<s.wraps<<",\"cuts\":"<<s.cuts
        <<",\"opens\":"<<s.opens<<",\"detaches\":"<<s.detaches<<",\"unused_stock_units\":"<<s.leftover
        <<",\"score\":"<<score<<",\"error\":"<<setprecision(17)<<double(err)
        <<",\"oracle_requests\":"<<(mode==2?0:nb)<<"}\n";
}
