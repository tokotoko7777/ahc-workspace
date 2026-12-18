#define AHC061_DIFFERENTIAL
#include "gibbs.cpp"
#include <random>
#include <iomanip>
int main(){
    std::mt19937 gen(7895537);
    double error=0.,quantile_max=0.;
    long long cuts=0,bins=0,ties=0,no_cuts=0,impossible_profile=0;
    for(int i=0;i<13000;++i) {
        std::array<double,5> w;
        for(int q=0;q<4;++q)w[q]=.3+(gen()%15)*.05;
        const double eps=.10+(gen()%401)/1000.;
        w[4]=eps;
        const int axis=gen()%4;
        std::vector<Problem::RealObservation> obs;
        const int n=i%101;
        for(int r=0;r<n;++r){
            Problem::RealObservation s;s.legal=0;
            s.values.fill(-1);
            for(int q=0;q<5;++q)if(gen()%4){
                s.values[q]=q==4?0:400+(gen()%10)*110;
                s.ties[q]=1+gen()%3;s.legal+=s.ties[q];
            }
            if(s.legal==0)s.values[0]=400,s.ties[0]=1,s.legal=1;
            s.kind=gen()%5;while(!s.ties[s.kind])s.kind=(s.kind+1)%5;
            s.chosen=s.values[s.kind]-(s.kind!=4&&gen()%4==0?33:0);
            s.legal+=gen()%21;
            obs.push_back(s);
        }
        const auto c=Problem::evidence_axis(obs,w,axis,eps);
        cuts+=c.n;no_cuts+=(c.n==0);
        std::array<double,101> expected{},pred{};
        double l=.3,add=0.,greatest=-INFINITY,g2=-INFINITY;
        for(int j=0;j<=c.n;++j){
            const double r=j==c.n?1.:c.x[j].pos;
            if(r>l){
                auto w2=w;w2[axis]=(l+r)/2;
                double a=0.;
                for(auto& o:obs)a+=Problem::log_likelihood(o,w2)-std::log(o.legal);
                expected[j]=std::log(r-l)+a;pred[j]=std::log(r-l)+add;
                greatest=std::max(greatest,expected[j]);g2=std::max(g2,pred[j]);++bins;
            }else expected[j]=pred[j]=-INFINITY,++ties;
            if(j<c.n)add+=c.x[j].rate;
            l=r;
        }
        double s1=0,s2=0;
        for(int j=0;j<=c.n;++j)s1+=(expected[j]=std::exp(expected[j]-greatest)),s2+=(pred[j]=std::exp(pred[j]-g2));
        for(int j=0;j<=c.n;++j)error=std::max(error,std::abs(expected[j]/s1-pred[j]/s2));
        for(int k=0;k<11;++k){
            double u=(double(gen())+.5)/4294967296.;
            double v=Problem::evidence_draw(c,u);
            double est=0.;
            double lo=.3;
            for(int j=0;j<=c.n;++j){
                double hi=j<c.n?c.x[j].pos:1.;
                if(hi==lo)continue;
                if(v>=hi)est+=expected[j];
                else if(v>lo){est+=expected[j]*(v-lo)/(hi-lo);break;}
                else break;
                lo=hi;
            }
            quantile_max=std::max(quantile_max,std::abs(est/s1-u));
        }
        impossible_profile+=!std::isfinite(s1);
    }
    assert(cuts>=1000&&ties>=100&&no_cuts>=150&&impossible_profile==0&&error<1e-10&&quantile_max<1e-10);
    std::cout<<std::setprecision(12)<<"profiles 13000 cuts "<<cuts<<" bins "<<bins<<" repeated thresholds "<<ties
        <<" no_cuts "<<no_cuts<<" max_probability_error "<<error<<" max_quantile_error "<<quantile_max<<"\n";
}
