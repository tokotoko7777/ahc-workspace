#pragma GCC optimize("O3")
#include "majority_fit.hpp"
#include <iostream>
#include <random>
#include <iomanip>
using namespace std;
using namespace reconvergent_vote;
static double exhaustive(const Rows&r,const Vec&w) {
    double top=-numeric_limits<double>::infinity();
    const int K=2*r.p.size();
    for(int a=0;a<K;++a)for(int b=0;b<K;++b)for(int c=0;c<K;++c)for(int d=0;d<K;++d)
        top=max(top,r.score(w,{a,b,c,d}));
    return top;
}
int main(){
    mt19937 g(1016117);
    int checked=0,coord_traps=0,ungated=0,prune=0,evals=0,boundary=0,abort=0;
    double err=0;
    for(int i=0;i<610;++i){
        const int n=1+g()%8,k=1+g()%5;
        vector<Vec> p(k);Vec w{};
        for(auto& row:p)for(int j=0;j<n;++j)row[j]=(g()%101)/100.;
        for(int j=0;j<n;++j)w[j]=(int(g() % 101)-50)/23.;
        if(i%13==0){w.fill(0);++boundary;}
        if(i%23==0){p.back()=p.front();++boundary;}
        if(i%29==0)for(auto& q:p)q[0]=1-q[0];
        Rows r(p,n);
        const auto hom=r.homogeneous(w);
        const auto coord=r.coordinate(w,hom);
        const auto exact=r.exact(w,coord,[]{return false;});
        const double brute=exhaustive(r,w);
        const auto quicker=r.exact_fast(w,coord,[]{return false;});
        assert(quicker.complete&&quicker.value==exact.value&&quicker.sel==exact.sel);
        err=max(err,abs(exact.value-brute));
        assert(exact.complete&&err<1e-11&&exact.pairs==k*(k+1));
        assert(exact.value>=coord.value-1e-11&&coord.value>=hom.value-1e-11);
        coord_traps+=exact.value>coord.value+1e-10;
        for(int l=0;l<2*k;l++){
            double old=0;
            for(int j=0;j<n;++j)old+=w[j]*r.prob(l,j);
            ungated+=(hom.value<=old+1e-10&&exact.value>old+1e-10);
        }
        auto partial=r.exact(w,coord,[]{return true;});
        assert(!partial.complete&&partial.value==coord.value&&partial.pairs==0);++abort;
        ++checked;prune+=exact.pruned;evals+=exact.tested;
    }
    cout<<setprecision(16)<<"checked "<<checked<<" max_error "<<err<<" coord_traps "<<coord_traps
        <<" homogeneous_screen_false_negative "<<ungated<<" cases_with_boundaries "<<boundary
        <<" early_abort "<<abort<<" pairs_pruned "<<prune<<" pairs_scored "<<evals<<'\n';
}
