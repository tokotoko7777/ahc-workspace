#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#include "tetra48.hpp"
#include "path_cross48.hpp"
using namespace std;
using tetra48::I;using tetra48::V;using path_cross48::Request;
constexpr I S=100000;
static V readv(istream& in){
    V x{};
    for(auto& z:x){
        string s;assert(in>>s);const auto p=s.find('.');
        if(p==string::npos){z=stoll(s)*S;assert(0<=z&&z<=S);continue;}
        string b=s.substr(p+1);assert(1<=b.size()&&b.size()<=5);
        while(b.size()<5)b.push_back('0');
        z=stoll(s.substr(0,p))*S+stoll(b);assert(0<=z&&z<=S);
    }
    return x;
}
struct Plan{
    int N=20,K=4,H=1000,T=0,D=0,q=19,pours=0,used=0;
    vector<vector<int>> horiz,vert;
    vector<array<int,5>> ops;
    vector<vector<uint8_t>> recipes;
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
static I cost_sq(const Request& r,const array<V,4>& tube,const V& goal,int q){
    V a{};
    for(int d=0;d<3;++d){
        if(r.pure>=0)a[d]=I(q)*(tube[r.pure][d]-goal[d]);
        else{
            a[d]=-I(q)*goal[d];
            for(int c=0;c<4;++c)a[d]+=I(r.k[c])*tube[c][d];
        }
    }
    return tetra48::dot(a,a);
}
static long double error(I x,int q){return sqrtl(x)/(q*1.L*S);}
static I cost(const path_cross48::Size& s,int D,int H,long double e){
    return 1+I(D)*(s.pours-H)+llround(10000*e);
}
struct Row{
    Request direct{},mix{};
    long double pure=0,free=0;
    I m2=0;
};
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc==4);
    const string mode=argv[1];const bool legacy=mode=="coarse-single"||mode=="coarse-double",single=mode=="coarse-single";
    assert(legacy||mode=="free19"||mode=="free38");
    Plan p;
    assert(cin>>p.N>>p.K>>p.H>>p.T>>p.D&&p.N==20&&p.K==4&&p.H==1000);
    p.q=mode=="free38"?38:19;
    const auto q=p.q;
    array<V,4> tube;for(auto& t:tube)t=readv(cin);
    vector<V> goals(p.H);for(auto& v:goals)v=readv(cin);
    vector<Row> rows(p.H);
    vector<Request> plans,all_free;plans.reserve(p.H);all_free.reserve(p.H);
    vector<pair<long double,int>> enter;
    long double pure_e=0,free_e=0;
    for(int i=0;i<p.H;++i){
        auto& z=rows[i];z.direct.k.assign(4,0);
        I e=LLONG_MAX;
        for(int c=0;c<4;++c){
            I ep=I(q)*q*tetra48::dot(tetra48::sub(tube[c],goals[i]),tetra48::sub(tube[c],goals[i]));
            if(ep<e){e=ep;z.direct.pure=c;}
        }
        z.pure=error(e,q);pure_e+=z.pure;
        tetra48::Input a{q,{q,q,q,q},tube,goals[i]};
        const auto f=tetra48::nearest<true,true>(a);assert(f.feasible()&&f.error<=e);
        if(i%29==0)assert(f==tetra48::exhaustive(a));
        z.free=error(f.error,q);free_e+=z.free;
        z.m2=f.error;z.mix={-1,{f.weight.begin(),f.weight.end()}};
        assert(cost_sq(z.mix,tube,goals[i],q)==f.error);
        if(f.error<e){
            const int n=count_if(f.weight.begin(),f.weight.end(),[](int k){return k>0;});
            enter.emplace_back(-(z.pure-z.free)/(2*n),i);
        }
        all_free.push_back(f.error<e?z.mix:z.direct);
        plans.push_back(z.direct);
    }
    const auto full=path_cross48::size_of(q,p.K,all_free);
    long double e=0;
    if(legacy){
        ifstream f(argv[2]);assert(f);string l;assert(getline(f,l));
        for(int i=0;i<p.H;++i){
            assert(getline(f,l));istringstream b(l);int j,t,pure;
            assert(b>>j>>t>>pure&&i==j&&0<=pure&&pure<p.K);
            for(int c=0;c<p.K;++c)assert(b>>j);
            auto& r=plans[i];r.pure=t?pure:-1;r.k.resize(p.K);
            for(int& k:r.k)assert(b>>k);
            I m;assert(b>>m&&m==cost_sq(r,tube,goals[i],q));e+=error(m,q);
        }
        assert(!getline(f,l));
    }else if(full.ops<=p.T){
        // The closest color is independently attainable for every request.
        // Material cost can still favour a different sequence; this arm only
        // tests removing the inventory constraint, not an overall optimum.
        plans=all_free;e=free_e;
    }else{
        sort(enter.begin(),enter.end());
        auto mutable_plan=plans;
        long double cur_e=pure_e;e=cur_e;
        I best=cost(path_cross48::size_of(q,p.K,mutable_plan),p.D,p.H,e);
        for(auto [fake,i]:enter){
            const auto& a=rows[i];
            mutable_plan[i]=a.mix;
            const auto s=path_cross48::size_of(q,p.K,mutable_plan);
            if(s.ops>p.T){mutable_plan[i]=a.direct;continue;}
            cur_e-=a.pure-a.free;
            if(const auto val=cost(s,p.D,p.H,cur_e);val<best){
                best=val;e=cur_e;plans=mutable_plan;
            }
        }
    }
    const auto z=path_cross48::size_of(q,p.K,plans);
    assert(z.ops<=p.T);
    long double test=0;int worst_pieces=0;
    vector<int> running(p.K);
    ofstream f(argv[3]);assert(f);
    f<<"i\tpure\tw0\tw1\tw2\tw3\tchosen2\tfree2\tfreepure\tfw0\tfw1\tfw2\tfw3\n";
    for(int i=0;i<p.H;++i){
        const auto& r=plans[i];const I a=cost_sq(r,tube,goals[i],q);test+=error(a,q);
        assert(a>=rows[i].m2);
        f<<i<<'\t'<<r.pure;
        for(int k:r.k)f<<'\t'<<k;
        f<<'\t'<<a<<'\t'<<rows[i].m2<<'\t'<<all_free[i].pure;
        for(int k:all_free[i].k)f<<'\t'<<k;
        f<<'\n';
        int chunks=0;
        if(r.pure<0)for(int c=0;c<p.K;++c)if(r.k[c]){
            chunks+=1+int(r.k[c]>q-running[c]%q);
            running[c]+=r.k[c];
        }
        worst_pieces=max(worst_pieces,chunks);
    }
    assert(abs(test-e)<1e-13L);
    const auto layout=pathdose48::choose_layout(p.N,single?p.K:2*p.K,q);
    assert(int(layout.paths.size())==(single?p.K:2*p.K));
    if(single){
        assert(legacy&&z.wraps==0);
        p.recipes.assign(p.H,vector<uint8_t>(q));
        for(int i=0;i<p.H;++i){
            auto& a=p.recipes[i];const auto& r=plans[i];
            if(r.pure>=0){a[0]=255;a[1]=uint8_t(r.pure);continue;}
            int j=0;
            for(int c=0;c<p.K;++c)for(int out=0;out<r.k[c];++out)a[j++]=uint8_t(c);
            assert(j==q);
        }
        const auto classic=strip48::size_of(p,true,true);
        assert(classic.ops==z.ops&&classic.pours==z.pours);
        pathdose48::emit(p,classic,layout);
    }else path_cross48::emit(p,z,layout,plans);
    assert(p.pours==z.pours&&int(p.ops.size())==z.ops);
    p.print(cout);
    cerr<<setprecision(17)
        <<"mode="<<mode<<" q="<<q<<" score="<<cost(z,p.D,p.H,e)<<" error="<<e
        <<" T="<<p.T<<" D="<<p.D<<" left="<<z.leftover<<" pours="<<z.pours<<" ops="<<z.ops
        <<" mixed="<<z.mixed<<" positive="<<z.positive<<" wraps="<<z.wraps<<" chunks="<<z.chunks
        <<" opens="<<z.opens<<" cuts="<<z.cuts<<" detaches="<<z.detaches
        <<" walls="<<(z.opens+z.cuts+z.detaches)<<" max_chunks_per_target="<<worst_pieces
        <<" full_error="<<free_e<<" full_ops="<<full.ops<<" full_wraps="<<full.wraps
        <<" full_pours="<<full.pours<<" full_cost="<<cost(full,p.D,p.H,free_e)
        <<" full_over_cap="<<(full.ops>p.T)<<" exhaustive_targets=35\n";
}
