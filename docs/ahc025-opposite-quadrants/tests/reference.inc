struct JointGain {
    static double phi(double z){return .39894228040143267794*exp(-.5*z*z);}
    static double Phi(double z){return .5*erfc(-z*.7071067811865475244);}
    static double bivariate(double a,double b,double r){
        constexpr double roots[5]{-.9061798459386640,-.5384693101056831,0.,.5384693101056831,.9061798459386640};
        constexpr double weights[5]{.2369268850561891,.4786286704993665,.5688888888888889,.4786286704993665,.2369268850561891};
        const double ang=.5*asin(r),ab=a*b,aa=a*a+b*b;
        double z=0.;
        for(int i=0;i<5;++i){
            const double sn=sin(ang*(1+roots[i]));
            z+=weights[i]*exp(-.5*max(0.,aa-2*ab*sn)/(1-sn*sn));
        }
        return clamp(Phi(a)*Phi(b)+z*ang*.15915494309189533577,0.,min(Phi(a),Phi(b)));
    }
    static double quadrant(double a,double b,double r){
        const double c=sqrt(1-r*r);
        const double hb=(b-r*a)/c,ha=(a-r*b)/c;
        const double ap=phi(a);
        return max(0.,(a*b+r)*bivariate(a,b,r)+b*ap*Phi(hb)+a*phi(b)*Phi(ha)+c*ap*phi(hb));
    }
    static double value(double mt,double mc,double st,double sc,double rc,int s,int t,int prior){
        const double r=clamp(rc,-.998,.998);
        const double ma=mt/st,mb=mc/sc;
        double v=0.;
        for(int p:{1,-1}){
            if(prior!=cert::unknown&&prior!=p||s!=cert::unknown&&s!=p||t!=cert::unknown&&t!=p)continue;
            double z=quadrant(p*ma,p*mb,r);
            if(s==p)z/=max(.01,Phi(p*ma));
            if(t==p)z/=max(.01,Phi(p*mb));
            v+=z;
        }
        return v*st*sc;
    }
};
