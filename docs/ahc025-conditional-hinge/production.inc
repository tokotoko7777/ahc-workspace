namespace hinge {
using cert::Set;
struct Site {Set l,r;int s;ahc::gaussian_site factor;};
struct EP {
    std::vector<Site> sites;
    int rounds=0;
    cert::Clock::time_point until;
    void project(Moments& model,Site& row,double damping) {
        const int n=model.n;
        std::array<double,100> u{};
        double m=0.;
        row.l.each([&](int i){m+=model.mean[i];for(int j=0;j<n;++j)u[j]+=model.C[i][j];});
        row.r.each([&](int i){m-=model.mean[i];for(int j=0;j<n;++j)u[j]-=model.C[i][j];});
        double v=0.;
        row.l.each([&](int i){v+=u[i];});row.r.each([&](int i){v-=u[i];});
        const auto z=row.factor.project(m,v,row.s,.0005,damping);
        if(!z)return;
        for(int i=0;i<n;++i){
            model.mean[i]+=z.add_mean*u[i];
            const double a=z.sub_cov*u[i];
            auto* const r=model.C[i].data();
            for(int j=0;j<n;++j)r[j]-=a*u[j];
        }
    }
    void observe(Moments& model,Set a,Set b,int sign){
        sites.push_back({a,b,sign,{}});
        project(model,sites.back(),1.);
        ++model.updates;
        if(sites.size()%18==0){
            ++rounds;
            for(int k=0;k<int(sites.size())-1;++k){
                if((k&15)==0&&cert::Clock::now()>=until)break;
                int i=(rounds&1)?int(sites.size())-2-k:k;
                project(model,sites[i],.72);
            }
        }
    }
};
inline EP ep;
inline bool active=false;
// The normalization for a known sign is matched to the solver's existing
// approximate repricing. A floored probability or clipped covariance is not
// an exact posterior bound and does not certify any exchange.
inline double price(const ahc::positive_hinge& window,double independent,
                    double mt,double mc,double tv,double cv,double gv,
                    double gxt,int prior,int s,int t){
    const double tau=std::sqrt(std::max(1.e-12,tv-gxt*gxt/gv));
    double z=0.;
    for(int p:{-1,1}){
        if((prior!=cert::unknown&&p!=prior)||(s!=cert::unknown&&p!=s)||(t!=cert::unknown&&p!=t))continue;
        double v=window.cap(p>0,tau);
        if(s==p)v/=std::max(.01,ahc::positive_hinge::cdf(p*mt/std::sqrt(tv)));
        if(t==p)v/=std::max(.01,ahc::positive_hinge::cdf(p*mc/std::sqrt(cv)));
        z+=v;
    }
    return std::min(independent,z);
}
}
