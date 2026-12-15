#define AHC022_NO_MAIN
#include "candidate.cpp"
#include <random>
int main(){
    std::mt19937 rng(62023781);
    double worst=0,approx=0,rms=0;int pairs=0,changes=0;
    for(int trial=0;trial<75;++trial){
        const int s=(trial%7==0?8:37+int(rng()%864)),delta=15+rng()%486;
        Levels l;l.build(delta,s,true);
        RepeatedChannel c(l);
        for(int i=0;i<24;++i){
            const int a=rng()%8,b=a+1+rng()%(8-a);
            const double z=(int(rng()%700)-350)*.02;
            const double p=1/(1+exp(z));
            double direct=0;
            for(int x=0;x<=1000;++x)
              direct+=min((1-p)*exp(l.logp[a][x]),p*exp(l.logp[b][x]));
            const double fast=c.wrong(a,b,z,1);
            worst=max(worst,abs(fast-direct));
            if(abs(fast-direct)>1e-12)return 3;
            // Compare a paired observation against exact 1001x1001 sum.
            if(i<2){
                double d2=0;
                for(int x=0;x<=1000;++x)for(int y=0;y<=1000;++y)
                  d2+=min((1-p)*exp(l.logp[a][x]+l.logp[a][y]),p*exp(l.logp[b][x]+l.logp[b][y]));
                const double a2=c.wrong(a,b,z,2);
                approx=max(approx,abs(a2-d2));rms+=(a2-d2)*(a2-d2);++pairs;
                if(fast>d2)++changes;
            }
            long long den=100000+rng()%100000000;
            assert(two_assignment_score(den,p)>=two_assignment_score(den+1200,p));
        }
    }
    cout<<"one_exact=1800 max_error="<<worst<<" two_direct="<<pairs<<" two_max_error="<<approx
        <<" two_rms="<<sqrt(rms/pairs)<<" second_improved="<<changes<<'\n';
}
