namespace hinge {
struct Window {
    // For s in {-1,1}, moments of max(s*G,0) under G~N(m,g²).
    // Positive integral for a fixed g:
    //     int_0^g t (g-t) dt = g^3 / 6,    t(g-t)<=g^2/4.
    // Conditional T|G has a g-independent variance. Thus the cap is valid
    // for the *model*, never a mathematical certificate of a judge answer.
    double u2[2]{},u3[2]{},gtilt[2]{};
    static double cdf(double z){return .5*std::erfc(-z*.7071067811865475244);}
    static double pdf(double z){return .39894228040143267794*std::exp(-.5*z*z);}
    void init(double m,double g) {
        const double z=m/g,pdfz=pdf(z),p=cdf(z);
        for(int s:{-1,1}) {
            const int k=s>0;const double x=s*m,U=k?p:1.-p;
            const double t=std::max(0.,x*U+g*pdfz);
            const double r=std::max(0.,x*t+g*g*U);
            const double v=std::max(0.,x*r+2.*g*g*t);
            u2[k]=r*.25;u3[k]=v*.06649038006690545;
            gtilt[k]=s*v/std::max(1.e-18,r);
        }
    }
    double price(double independent,double mt,double mc,double tv,double cv,double gv,
                 double gxt,int prior,int s,int t,int mode)const{
        const double tau2=std::max(1.e-12,tv-gxt*gxt/gv),tau=std::sqrt(tau2);
        double z=0.;
        for(int p:{-1,1}){
            if((prior!=cert::unknown&&p!=prior)||(s!=cert::unknown&&p!=s)||(t!=cert::unknown&&p!=t))continue;
            const int k=p>0;
            double v=std::min(u2[k],u3[k]/tau);
            if(mode>=3){
                const double G=gtilt[k],m=mt+gxt/gv*(G-mt-mc),u=m-.5*G;
                v*=std::exp(-.5*u*u/(tau2+.065*G*G+1.e-12));
            }
            if(s==p)v/=std::max(.01,cdf(p*mt/std::sqrt(tv)));
            if(t==p)v/=std::max(.01,cdf(p*mc/std::sqrt(cv)));
            z+=v;
        }
        return std::min(independent,z);
    }
};
inline int window=0;
}
