#define AHC061_DIFFERENTIAL
#include "gibbs.cpp"
#include <iomanip>
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Problem p;
    if(!p.init())return 1;
    double means=0,sq=0,nll=0,wsq=0,wnll=0;
    int highparty=0,played=0,vcount=0,acts=0;
    double prob=0;
    for(int i=0;i<p.T;++i){
        std::array<Problem::Prob,8> pred;
        for(int j=0;j<p.M;++j){
            p.choices[j]=p.allowed(p.s,j);
            if(j>0)pred[j]=p.forecast(j);
        }
        std::array<int,8> acts_at;
        for(int j=0;j<p.M;++j){
            std::cin>>acts_at[j];assert(std::cin&&std::binary_search(p.choices[j].begin(),p.choices[j].end(),acts_at[j]));
        }
        const int a=acts_at[0],valuer=p.V[a];
        int hit=0,count=0;
        double none=1.,one=0.;
        for(int j=1;j<p.M;++j){
            const double v=pred[j][a];
            one=one*(1-v)+none*v;none*=1.-v;
            hit+=(acts_at[j]==a);
            count+=(v>0.);
        }
        if(count>0){
            ++acts;highparty+=(count>=2);vcount+=valuer;
            const std::array<double,3> f{none,one,std::max(0.,1.-none-one)};
            const int h=std::min(2,hit);
            assert(f[h]>0&&std::abs(f[0]+f[1]+f[2]-1.)<1e-12);
            double val=0.;for(int d=0;d<3;++d)val+=(f[d]-(d==h))*(f[d]-(d==h));
            sq+=val;wsq+=val*valuer;nll-=std::log(f[h]);wnll-=valuer*std::log(f[h]);
            prob+=(1-f[0]);played+=(hit>0);
        }
        for(int j=1;j<p.M;++j)p.observe(j,acts_at[j]);
        p.s=p.simulate(p.s,acts_at);
    }
    int leftover;assert(!(std::cin>>leftover));
    std::cout<<std::setprecision(17)<<p.M<<','<<p.U<<','<<acts<<','<<vcount<<','<<highparty<<','<<nll<<','<<sq<<','<<wnll<<','
             <<wsq<<','<<prob<<','<<played<<','<<p.exact_value(p.s)<<"\n";
}
