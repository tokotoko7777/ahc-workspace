#define AHC048_UNIT
#include "candidate.cpp"
#include <iostream>
#include <random>
using namespace terminal48;
using std::vector;
using std::pair;
double brute(const Matrix& a, const vector<unsigned char>& dead){
    int b=0;for(int j=0;j<a.m;++j)b|=int(bool(dead[j+1]))<<j;
    vector<double> dp(1<<a.m,INF);dp[b]=0;
    for(int mask=b;mask<int(dp.size());++mask){
        const int row=__builtin_popcount(unsigned(mask^b));
        if(row>=a.n||dp[mask]>=INF/2)continue;
        for(int j=0;j<a.m;++j)if(!(mask>>j&1)) {
            const int go=mask|(1<<j);dp[go]=std::min(dp[go],dp[mask]+a(row,j));
        }
    }
    double z=INF;
    for(int mask=b;mask<int(dp.size());++mask)if(__builtin_popcount(unsigned(mask^b))==a.n)
        z=std::min(z,dp[mask]);
    return z;
}
int main(){
    std::mt19937 rng(7860830);int checked=0,retired=0;
    const auto stop=Clock::now()+std::chrono::seconds(100);
    for(int k=0;k<2100;++k){
        int n=1+rng()%7,m=n+rng()%(10-n);Matrix a(n,m);
        for(int i=0;i<n;++i)for(int j=0;j<m;++j)if(i==j||rng()%4)a(i,j)=(rng()%12450)*0.001/7.;
        a.prepare(k%3);
        Matching h(n,m);assert(h.solve(a,stop));
        assert(std::abs(h.score(a)-brute(a,h.dead))<1e-9);++checked;
        vector<int> cand;
        for(int j=0;j<m;++j)if(rng()%3==0)cand.push_back(j);
        auto q=h;auto z=h.dead;for(int j:cand)z[j+1]=1;
        const double e=brute(a,z);bool ok=q.remove(a,cand,stop);
        assert(ok==(e<INF/2));
        if(ok)assert(std::abs(q.score(a)-e)<1e-9);
        ++retired;
    }
    auto pour=[](int c,int tube){return Action{1,c,-1,tube};};
    auto serve=[](int c){return Action{2,c,-1,-1};};
    const Color a{1.,0.,0.},b{0.,1.,0.},c{0.,0.,1.},d{1.,1.,1.};
    const int D=1000;
    vector<Color> tube{a,b,c,d},wanted{b,a,c,d};
    Plan in;in.cells=2;in.pours=4;in.events={pour(0,0),pour(2,1),serve(0),serve(2),pour(0,2),pour(2,3),serve(0),serve(2)};
    in.absolute=1+std::llround(2*std::sqrt(2.)*1e4);
    Stats stats;auto out=finish(in,4,4,D,tube,wanted,1,0,stop,stats);
    assert(out.absolute==1&&out.pours==4&&out.events[2].a==2&&out.events[3].a==0);
    assert(in.events[4].a==out.events[4].a&&in.events[5].a==out.events[5].a);
    Plan red;red.cells=2;red.pours=3;red.absolute=1001;
    red.events={pour(0,0),pour(0,0),serve(0),pour(2,0),serve(2)};
    Stats q;auto r=finish(red,4,2,D,tube,{a,a},0,2,stop,q);
    assert(r.absolute==1&&r.events.size()==4&&r.pours==2&&q.pours_removed==1);
    Stats later;Plan t; t.cells=2;t.pours=2;t.absolute=1;
    t.events={pour(0,0),serve(0),pour(2,1),serve(2)};
    assert(finish(t,4,2,D,tube,{a,b},1,2,stop,later).absolute==1);
    std::cout<<"Rectangular exhaustive "<<checked<<", randomized retire-and-reaugment "<<retired
             <<", two non-terminal exchange, surplus replaces one pour, preserve post-release timing all exact\n";
}
