    static constexpr int EN=51; // Gauss-Legendre n=51 integrates degree <=101.
    struct EDist {
        std::array<double,EN> prob{};
        double sum=1,mean=.3;
    };
    std::array<double,EN> eps_nodes{},eps_prior{};
    std::array<std::array<EDist,profiles>,8> eps_post;
    void eps_setup(){
        // Solve the roots of P_n on [-1,1], then map to [0.1,0.5].
        for(int j=0;j<(EN+1)/2;++j){
            double z=std::cos(std::acos(-1.)*(j+.75)/(EN+.5)),der=0;
            for(int iter=0;iter<24;++iter){
                double a=1,b=z;
                for(int k=2;k<=EN;++k){
                    double tmp=((2*k-1)*z*b-(k-1)*a)/k;
                    a=b;b=tmp;
                }
                der=EN*(z*b-a)/(z*z-1);
                const double step=b/der;
                z-=step;
                if(std::abs(step)<2e-16)break;
            }
            const int k=EN-1-j;
            eps_nodes[j]=.3-.2*z;eps_nodes[k]=.3+.2*z;
            eps_prior[j]=eps_prior[k]=1/((1-z*z)*der*der);
        }
        const double sum=std::accumulate(eps_prior.begin(),eps_prior.end(),0.);
        for(double& w:eps_prior)w/=sum;
    }
    EDist eps_start()const{
        EDist s;s.prob=eps_prior;return s;
    }
    void eps_finish(EDist& s)const{
        s.sum=0.;s.mean=0.;
        for(int i=0;i<EN;++i){s.sum+=s.prob[i];s.mean+=s.prob[i]*eps_nodes[i];}
        s.mean/=s.sum;
    }
    void eps_step(EDist& s,double a)const{
        for(int i=0;i<EN;++i)s.prob[i]*=a+(1-a)*eps_nodes[i];
        eps_finish(s);
    }
    EDist eps_refit(const std::vector<RealObservation>& obs,const std::array<double,5>& model)const{
        EDist s=eps_start();
        for(const auto& r:obs){
            const double a=likelihood_factor(r,model);
            for(int i=0;i<EN;++i)s.prob[i]*=a+(1-a)*eps_nodes[i];
        }
        eps_finish(s);return s;
    }
    double eps_pick(int p,int k,double u)const{
        const auto& s=eps_post[p][k];
        u=std::clamp(u,0.,1.)*s.sum;
        int a=0;
        while(a<EN-1&&(u-=s.prob[a])>0)++a;
        return eps_nodes[a];
    }
