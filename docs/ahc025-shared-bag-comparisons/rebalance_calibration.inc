
namespace project025 {
using namespace std;
using cert::Set;
using cert::Clock;
struct Stat{int n=0,whole=0,hybrid=0,late=0,finished=0;} qs;
void calibrate(Balancer& b,Scale& scale,cert::Book& book,Moments& model,mt19937& rng,Clock::time_point stop,int mode){
    const int n=b.n,d=b.d;
    const int qlimit=min(130,max(10,scale.queries/(mode==4?5:10)));
    const auto t0=Clock::now(),limit=min(stop-chrono::milliseconds(100),t0+chrono::milliseconds(370));
    const int next=qlimit/2;
    mt19937 rs=rng;
    auto local_sum=[&](Set S){double z=0.;S.each([&](int i){z+=model.mean[i];});return z;};
    for(int itr=0;itr<qlimit&&scale.queries>3&&Clock::now()<limit;++itr){
        if((mode>=2&&mode!=3)&&itr==next)
            forest025::posteriorStart(b,model,rs,limit,35000);
        vector<Set> groups(d);
        vector<array<double,100>> projection(d);
        vector<double> load(d);
        for(int g=0;g<d;++g){
            groups[g]=Set::from(b.group[g]);load[g]=local_sum(groups[g]);
            for(int i:b.group[g])for(int j=0;j<n;++j)projection[g][j]+=model.C[i][j];
        }
        Set bestA,bestB; double best=-1.;int typ=-1;
        auto evaluate=[&](Set a,Set c,int type){
            if(!a||!c||a.cut(c)!=a||book.infer(a,c)!=cert::unknown)return;
            const double m=local_sum(a)-local_sum(c);
            double v=model.noise;
            a.each([&](int x){a.each([&](int y){v+=model.C[x][y];});c.each([&](int y){v-=2.*model.C[x][y];});});
            c.each([&](int x){c.each([&](int y){v+=model.C[x][y];});});
            if(v<1.e-8)return;
            const double w=m/sqrt(v);
            if(abs(w)>3.3)return;
            const double phi=.39894228040143267794*exp(-.5*w*w);
            const double p=.5*erfc(-.7071067811865475*w);
            const double util=phi*phi/max(1.e-10,p*(1.-p));
            double f=0.;
            if(mode==1)f=v;
            else{
                double all=0.;
                for(int i=0;i<d;++i){
                    double u=0.;
                    a.each([&](int j){u+=projection[i][j];});
                    c.each([&](int j){u-=projection[i][j];});
                    f+=u*u;all+=u;
                }
                f=max(0.,f-all*all/d)/v;
            }
            const double z=f*util;
            if(z>best){best=z;bestA=a;bestB=c;typ=type;}
        };
        for(int j=0;j<min(34,d*(d-1));++j){
            int x=rs()%d,y=rs()%(d-1);y+=y>=x;
            evaluate(groups[x],groups[y],0);
            if(mode!=3){
                const auto& u=b.group[x];const auto& v=b.group[y];
                if(u.size()>1)evaluate(groups[x].cut(Set::one(u[rs()%u.size()])),groups[y],1);
                if(v.size()>1)evaluate(groups[x],groups[y].cut(Set::one(v[rs()%v.size()])),1);
            }
        }
        if(mode!=3)for(int j=0;j<36;++j){
            int i=rs()%n;Set a=Set::one(i),c;
            double diff=model.mean[i];
            if(j%3==0){
                const int y0=rs()%(n-1),y=y0+(y0>=i);a.add(y);diff+=model.mean[y];
            }
            for(int k=0;k<4;++k){
                int x=-1;double d=1.e100;
                for(int r=0;r<15;++r){
                    int at=rs()%n;if((a|c).contains(Set::one(at)))continue;
                    double z=abs(diff-model.mean[at])*(.95+.10*generate_canonical<double,20>(rs));
                    if(z<d){d=z;x=at;}
                }
                if(x<0)break;
                c.add(x);diff-=model.mean[x];evaluate(a,c,2);
                if(diff<=0.)break;
            }
        }
        if(!bestA)break;
        scale.cmp(bestA.items(),bestB.items());
        ++qs.n;qs.whole+=typ==0;qs.hybrid+=typ==1;qs.late+=typ==2;
    }
    forest025::posteriorStart(b,model,rng,stop,90000);
    for(int i=0;i<n;++i)b.w[i]=max(.0001,model.mean[i]);
    qs.finished=1;
    if(H25_LOG)cerr<<"H25 calib="<<qs.n<<" calibWhole="<<qs.whole<<" calibFragment="<<qs.hybrid<<" calibAnchor="<<qs.late<<'\n';
}
} // namespace project025
