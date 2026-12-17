struct Fourier {
    int L,M;
    std::vector<double> f,ft,norm,u,v;
    explicit Fourier(int l):L(l),M(l*l),f(M),ft(M),norm(M),u(M),v(M){
        const double a=1/std::sqrt(double(L)),b=std::sqrt(2./L);
        std::vector<double> e(L);
        for(int j=0;j<L;++j)f[j]=a;
        int r=1;
        for(int k=1;k<=(L-1)/2;++k){
            const double w=2.*std::numbers::pi*k/L;
            for(int j=0;j<L;++j){
                f[r*L+j]=b*std::cos(w*j);f[(r+1)*L+j]=b*std::sin(w*j);
            }
            e[r]=e[r+1]=2-2*std::cos(w);r+=2;
        }
        if(L%2==0){
            for(int j=0;j<L;++j)f[r*L+j]=(j&1)?-a:a;
            e[r++]=4;
        }
        assert(r==L);
        for(int i=0;i<L;++i)for(int j=0;j<L;++j){
            ft[j*L+i]=f[i*L+j];norm[i*L+j]=(i||j)?1/(e[i]+e[j]):0;
        }
    }
    void step(const std::vector<double>& in,const std::vector<double>& mat,
              std::vector<double>& out)const{
        for(int r=0;r<L;++r){
            const double* x=in.data()+r*L;
            for(int k=0;k<L;++k){
                const double* y=mat.data()+k*L;
                double a=0,b=0,c=0,d=0;int j=0;
                for(;j+3<L;j+=4){
                    a+=x[j]*y[j];b+=x[j+1]*y[j+1];
                    c+=x[j+2]*y[j+2];d+=x[j+3]*y[j+3];
                }
                double t=(a+b)+(c+d);
                for(;j<L;++j)t+=x[j]*y[j];
                out[k*L+r]=t;
            }
        }
    }
    void apply(const std::vector<double>& x,std::vector<double>& out){
        step(x,f,u);step(u,f,v);
        for(int i=0;i<M;++i)v[i]*=norm[i];
        step(v,ft,u);step(u,ft,out);
    }
};
static std::optional<std::vector<double>> solveFast(Layout& h,const std::vector<int>& ref,
                const std::vector<Rule>& rules,int stages,Steady::time_point stop){
    const int n=rules.size(),M=h.M,steps=stages==24?72:104;
    Fourier convolution(h.L);
    std::vector<double> old(n),prev(n),x(n),y(n),obs(n),r(n),goal(n);
    std::vector<double> U(M),V(M),P(M),Y(M),charge(M);
    std::vector<double> best;
    double bestE=double(h.energy(ref));
    const double mean=std::accumulate(ref.begin(),ref.end(),0.)/M;
    for(int i=0;i<n;++i){
        r[i]=1/std::sqrt(rules[i].diag);goal[i]=rules[i].target*r[i];
    }
    auto interpolate=[&](){
        double a=1,B=0,C=0;
        for(const auto& q:rules)if(const double v=dot(V,q.term);v<q.target){
            a=std::min(a,(q.old-q.target)/(q.old-v));
        }
        for(int p=0;p<M;++p){
            const double b=ref[p],x=V[p]+mean-b;
            if(x>0)a=std::min(a,(1000-b)/x);
            else if(x<0)a=std::min(a,-b/x);
        }
        for(int p=0;p<M;++p)for(int k:{0,2}){
            const int q=h.near[p][k];
            const double b=ref[p]-ref[q],d=V[p]-V[q]-b;B+=b*d;C+=d*d;
        }
        if(C>0)a=std::min(a,-B/C);
        a=std::clamp(a,0.,1.);
        const double e=double(h.energy(ref))+2*a*B+a*a*C;
        if(e>=bestE)return;
        std::vector<double> D(M);
        for(int p=0;p<M;++p)D[p]=ref[p]+a*(V[p]+mean-ref[p]);
        for(const auto& q:rules)if(dot(D,q.term)+1e-7<q.target)return;
        bestE=e;best=std::move(D);
    };
    double L=8,t=1,obj=0;
    int conv=0,restart=0,backtracks=0;
    for(int it=0;it<steps;++it){
        if(Steady::now()>=stop)return {};
        L=std::max(1.,L*.98);
        const double tn=(1+std::sqrt(1+4*t*t))/2;
        double momentum=(t-1)/tn;
        for(int j=0;j<n;++j)y[j]=old[j]+momentum*(old[j]-prev[j]);
        for(int j=0;j<M;++j)Y[j]=V[j]+momentum*(V[j]-P[j]);
        bool done=false;
        for(int retry=0;retry<30;++retry){
            if(Steady::now()>=stop)return {};
            double lin=0;
            std::fill(charge.begin(),charge.end(),0.);
            for(int i=0;i<n;++i){
                obs[i]=dot(Y,rules[i].term)*r[i];
                x[i]=std::max(0.,y[i]+(goal[i]-obs[i])/L);
                lin+=goal[i]*x[i];
                if(x[i]>0){
                    const double z=x[i]*r[i];
                    for(auto [p,a]:rules[i].term)charge[p]+=a*z;
                }
            }
            convolution.apply(charge,U);++conv;
            double curvature=0,distance=0;
            for(int i=0;i<n;++i){
                const double d=x[i]-y[i];distance+=d*d;
                if(d!=0)curvature+=d*(dot(U,rules[i].term)*r[i]-obs[i]);
            }
            if(curvature>L*distance+1e-9*std::max(1.,curvature)){
                L*=2;++backtracks;continue;
            }
            double objective=-lin;
            for(int p=0;p<M;++p)objective+=charge[p]*U[p]*.5;
            if(objective>obj+1e-8&&momentum!=0){
                momentum=0;y=old;Y=V;t=1;++restart;continue;
            }
            prev.swap(old);old.swap(x);P.swap(V);V.swap(U);obj=objective;
            t=momentum==0?(1+std::sqrt(5.))/2:tn;
            done=true;break;
        }
        if(!done)return {};
        if(it%4==3||it+1==steps)interpolate();
    }
#ifdef AHC022_DIP_TRACE
    std::cerr<<"DIP_QP "<<stages<<' '<<steps<<' '<<conv<<' '<<backtracks<<' '<<restart
             <<' '<<bestE<<' '<<-2*obj<<'\n';
#endif
    if(best.empty())return {};
    return best;
}
