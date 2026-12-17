#include <random>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#define main ahc048_older_path_unit
#include "unit_path.cpp"
#undef main
#pragma GCC diagnostic pop
#include "path_cross48.hpp"
using path_cross48::Request;
static uint64_t line=0,panel=0,delivered=0,wraps=0,multiwraps=0;
static Request mix(int a,int b,int c,int d){return {-1,{a,b,c,d}};}
static Request pure(int a){return {a,vector<int>(4,0)};}
static void check(int q,const vector<Request>& demands){
    const auto summary=path_cross48::size_of(q,4,demands);
    dose48::Plate p;p.N=20;p.K=4;p.H=int(demands.size());p.T=64000;p.D=600;
    p.q=q;p.recipes.resize(p.H);
    vector<int> u(4);
    ++line;
    for(int t=0;t<p.H;++t){
        const auto& r=demands[t];
        if(r.pure>=0){p.recipes[t][0]=255;p.recipes[t][1]=uint8_t(r.pure);continue;}
        int j=0,nonfits=0;
        for(int c=0;c<4;++c){
            nonfits+=r.k[c]>q-u[c]%q;u[c]+=r.k[c];
            for(int k=0;k<r.k[c];++k)p.recipes[t][j++]=uint8_t(c);
        }
        assert(j==q);wraps+=nonfits;multiwraps+=nonfits>=2;
    }
    for(int spine:{0,2}){
        auto z=p;
        const auto g=pathdose48::path_layout(p.N,2*p.K,q,spine);
        assert(int(g.paths.size())==2*p.K);
        path_cross48::emit(z,summary,g,demands);
        Oracle oracle(z);oracle.collector=spine;oracle.replay(z);
        vector<bool> attached(z.N*z.N);
        for(int k:oracle.gather(spine))attached[k]=true;
        for(int c=0;c<4;++c)if(u[c]){
            const int A=(u[c]+q-1)/q,last=(A-1)&1;
            const int pref=u[c]%(q)?u[c]%(q):q;
            for(int lr:{0,1})for(int i=0;i<q;++i){
                const int a=g.paths[2*c+lr][i];
                Mix expected{};if(lr==last&&i>=pref)expected[c]=1;
                assert(oracle.cell[a]==expected);
                assert(attached[a]==(lr==last&&i<pref));
            }
        }
        ++panel;delivered+=p.H;
    }
}
int main(){
    mt19937 g(9164081);
    for(int q=2;q<=10;++q){
        for(int a=0;a<=q;++a)for(int b=0;b<=q;++b)for(int c=0;c<=q;++c)
            check(q,{mix(a,q-a,0,0),mix(b,q-b,0,0),mix(c,q-c,0,0)});
        // Both colors deplete halfway through the same output; fifth step may
        // reuse a lane emptied in the cycle, with pure outputs in between.
        if(q>=4)check(q,{mix(q-1,0,1,0),mix(0,q-1,0,1),pure(2),
                         mix(q-q/2,q/2,0,0),mix(q,0,0,0),mix(q-1,0,1,0)});
        for(int i=0;i<96;++i){
            vector<Request> r;
            for(int t=0;t<9;++t){
                if(g()%7==0){r.push_back(pure(g()%4));continue;}
                int a=g()%(q+1),b=g()%(q+1),c=g()%(q+1);
                if(a>b)swap(a,b);if(b>c)swap(b,c);if(a>b)swap(a,b);
                auto u=mix(a,b-a,c-b,q-c);
                shuffle(u.k.begin(),u.k.end(),g);
                r.push_back(move(u));
            }
            check(q,r);
        }
    }
    assert(wraps>1000&&multiwraps>10);
    cout<<"ledgers "<<line<<", layouts "<<panel<<", exact deliveries "<<delivered
        <<", wrap chunks "<<wraps<<", simultaneous wrap requests "<<multiwraps<<'\n';
}
