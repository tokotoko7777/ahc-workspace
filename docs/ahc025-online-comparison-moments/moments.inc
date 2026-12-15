// Numerically approximate proposals only. Every emitted move is independently
// certified by an exact sign. This half-space moment projection cannot prove a comparison.
struct Moments {
    struct Term {double lambda, shrink;};
    std::array<Term,6145> table{};
    std::array<double,100> mean{},v{};
    std::array<std::array<double,100>,100> C{};
    int n; double noise;
    int updates=0;
    Moments(std::span<const double> w,const std::vector<std::vector<int>>& ranks,
            int d,double noise_sd):n(w.size()),noise(noise_sd*noise_sd) {
        const double tr=-std::expm1(-double(n)/d);
        std::array<double,100> p{},der{};
        std::copy(w.begin(),w.end(),mean.begin());
        int k=0;
        for(const auto& r:ranks){
            const double center=(k+.5*r.size())/n;
            double local=0.;
            for(int j=0;j<int(r.size());++j){
                const double point=(k+j+.5)/n;
                const double e=-std::log1p(-tr*point)-w[r[0]];
                local+=e*e;
            }
            for(int i:r){
                p[i]=center;der[i]=tr/(1-tr*center);
                C[i][i]=local/r.size()+.000001;
            }
            k+=r.size();
        }
        for(int i=0;i<n;++i)for(int j=0;j<n;++j)
            C[i][j]+=der[i]*der[j]*(std::min(p[i],p[j])-p[i]*p[j])/(n+2.);
        for(int k0=0;k0<=6144;++k0){
            const double z=k0/512.-8.;
            const double l=.39894228040143267794*std::exp(-.5*z*z)/(.5*std::erfc(-z*.7071067811865475244));
            table[k0]={l,std::clamp(l*(l+z),0.,.999999)};
        }
    }
    Term term(double z)const{
        if(z < -8.) {
            const double a=-z, p=1/a;
            return {a+p*(1-2*p*p+10*p*p*p*p),1-p*p};
        }
        if(z>=4.)return {0.,0.};
        return table[int((z+8)*512+.5)];
    }
    template<bool Dense=false>
    void observe(cert::Set l,cert::Set r,int s){
        double m=0.;
        v.fill(0.);
        auto add=[&](int i){m+=mean[i];for(int j=0;j<n;++j)v[j]+=C[i][j];};
        auto sub=[&](int i){m-=mean[i];for(int j=0;j<n;++j)v[j]-=C[i][j];};
        if constexpr(Dense) {
            for(int i=0;i<n;++i)if(l.contains(cert::Set::one(i)))add(i);
            for(int i=0;i<n;++i)if(r.contains(cert::Set::one(i)))sub(i);
        } else {l.each(add);r.each(sub);}
        double t=noise;
        l.each([&](int i){t+=v[i];});
        r.each([&](int i){t-=v[i];});
        if(!(t>0))return;
        const double sd=std::sqrt(t);
        const auto [lambda,shrink]=s?term(s*m/sd):Term{-m/sd,.999999};
        if(shrink<=0)return;
        const double a=(s?s:1)*lambda/sd, b=shrink/t;
        for(int i=0;i<n;++i){
            mean[i]+=a*v[i];
            const double bv=b*v[i];
            for(int j=0;j<n;++j)C[i][j]-=bv*v[j];
        }
        ++updates;
    }
};
