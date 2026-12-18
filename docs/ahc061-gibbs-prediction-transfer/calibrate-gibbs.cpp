#define AHC061_DIFFERENTIAL
#include "gibbs.cpp"
#include <iomanip>
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Problem p;
    if(!p.init())return 2;
    int n=0,map=0;double nll=0.,brier=0.;
    for(int t=0;t<p.T;++t){
        std::array<Problem::Prob,8> pr;
        for(int j=0;j<p.M;++j){
            p.choices[j]=p.allowed(p.s,j);
            if(j>0)pr[j]=p.forecast(j);
        }
        std::array<int,8> m;
        for(int j=0;j<p.M;++j){
            std::cin>>m[j];assert(std::cin&&std::binary_search(p.choices[j].begin(),p.choices[j].end(),m[j]));
            if(j==0)continue;
            ++n;
            assert(pr[j][m[j]]>0);
            nll-=std::log(pr[j][m[j]]);
            brier+=1.-2*pr[j][m[j]];
            double sum=0;
            for(int a:p.choices[j])sum+=pr[j][a],brier+=pr[j][a]*pr[j][a];
            assert(std::abs(sum-1.)<1e-12);
            map+=int(std::max_element(pr[j].begin(),pr[j].end())-pr[j].begin())==m[j];
        }
        for(int j=1;j<p.M;++j)p.observe(j,m[j]);
        p.s=p.simulate(p.s,m);
    }
    int extra;
    assert(!(std::cin>>extra));
    std::cout<<std::setprecision(17)<<p.M<<','<<p.U<<','<<n<<','<<nll<<','<<brier<<','<<map<<','
             <<p.gibbs_moves<<','<<p.gibbs_cut_count<<','<<p.gibbs_aliases<<','<<p.adapt_rounds<<','<<p.exact_value(p.s)<<"\n";
}
