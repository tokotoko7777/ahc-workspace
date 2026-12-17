namespace hinge {
using cert::Set;
// Cavity corrected sign factors on the *same* chronological queries. A site is
// exp(eta*z - tau*z*z/2), z = sum(left)-sum(right). The q sites annotate
// only fresh observations after the forest, never the already modelled DAG.
struct Site { Set l,r; int s; double eta=0,tau=0; };
struct EP {
    std::vector<Site> sites;
    int period=0, rounds=0, changed=0, ignored=0;
    double noise=.018;
    cert::Clock::time_point until;
    void project(Moments& mod, Site& row, double damping){
        const int n=mod.n;
        std::array<double,100> u{};
        double m=0.;
        auto accumulate=[&](Set a,double k){
            a.each([&](int i){ m+=k*mod.mean[i]; for(int j=0;j<n;++j)u[j]+=k*mod.C[i][j]; });
        };
        accumulate(row.l,1.);accumulate(row.r,-1.);
        double v=0.;
        row.l.each([&](int i){v+=u[i];});row.r.each([&](int i){v-=u[i];});
        // Downdate the old site's scalar natural parameters exactly.
        const double den=1.-row.tau*v;
        if(!(v>1e-13 && den>1e-9)){++ignored;return;}
        const double vx=v/den, mx=(m-v*row.eta)/den;
        const double noisy=vx+noise*noise, sd=std::sqrt(noisy);
        double x,y;
        if(row.s){
            const double z=row.s*mx/sd;
            double r=0.,h=0.;
            if(z< -8.){
                const double a=-z,b=1./a;
                r=a+b*(1.-b*b*(2.-10.*b*b));h=1.-b*b;
            }else if(z<7.){
                r=.39894228040143267794*std::exp(-.5*z*z)/(.5*std::erfc(-z*.7071067811865475244));
                h=std::clamp(r*(r+z),0.,.999999);
            }
            const double k=1./std::max(1.e-11,1.-vx*h/noisy);
            x=k*h/noisy;
            y=k*(row.s*r/sd+mx*h/noisy);
        }else {
            x=1./(noise*noise);y=0.;
        }
        const double dt=damping*(x-row.tau),de=damping*(y-row.eta),w=1.+dt*v;
        if(!(w>1.e-9)){++ignored;return;}
        const double a=(de-dt*m)/w,b=dt/w;
        if(std::abs(a)*std::sqrt(v)<1.e-5&&std::abs(b)*v<1.e-5){++ignored;return;}
        row.eta+=de;row.tau+=dt;
        for(int i=0;i<n;++i){
            mod.mean[i]+=a*u[i]; const double t=b*u[i];
            for(int j=0;j<n;++j)mod.C[i][j]-=t*u[j];
        }
        ++changed;
    }
    void observe(Moments& mod,Set a,Set b,int sign){
        if(!period){mod.observe(a,b,sign);return;}
        sites.push_back({a,b,sign});
        project(mod,sites.back(),1.);
        ++mod.updates;
        if(period>0&&sites.size()%period==0){
            ++rounds;
            for(int k=0;k<int(sites.size())-1;++k){
                if((k&15)==0&&cert::Clock::now()>=until)break;
                int i=(rounds&1)?int(sites.size())-2-k:k;
                project(mod,sites[i],.72);
            }
        }
    }
};
inline EP ep;
}
