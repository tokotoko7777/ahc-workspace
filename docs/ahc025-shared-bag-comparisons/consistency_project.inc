#ifndef H25_PROJECT
#define H25_PROJECT 0
#endif

namespace consistent25{
using namespace std;
using cert::Set;
using cert::Book;
using cert::Clock;
struct Row {Set a,c;int s;};
struct Report{int fit=0,used=0,bad0=0,bad1=0,eval=0,old=0,repaired=0,cross=0;};
struct Projector{
    array<double,100> trend{},lastRaw{};
    double center=0.;
    int previous=-100000;
    Report stat;
    static double sum(Set x,const array<double,100>& p){
        double z=0.;x.each([&](int i){z+=p[i];});return z;
    }
    int wrong(const vector<Row>& r,const array<double,100>& x)const{
        int n=0;
        for(auto [a,c,s]:r){
            const double z=sum(a,x)-sum(c,x);
            n+=(s==0?abs(z)>1.e-4:s*z<0.);
        }
        return n;
    }
    void project(Moments& m,const Book& b,Clock::time_point stop,int style) {
        if(m.updates-previous<20)return;
        assert(style);
        previous=m.updates;
        vector<Row> row;row.reserve(b.exact.size());
        for(auto [e,s]:b.exact)row.push_back({e.l,e.r,s});
        sort(row.begin(),row.end(),[](const Row& a,const Row& c){
            return tuple(a.a.size()+a.c.size(),a.a,a.c,a.s)<tuple(c.a.size()+c.c.size(),c.a,c.c,c.s);
        });
        const int n=m.n;array<double,100> ds{};
        double all=0.,sd=0.;
        for(int i=0;i<n;++i){lastRaw[i]=max(.0001,m.mean[i]);all+=lastRaw[i];}
        for(int i=0;i<n;++i){ds[i]=sqrt(max(4.e-8,m.C[i][i]));sd+=ds[i];}
        auto curr=lastRaw;
        if(stat.used&&style>=2&&all>1.e-4&&center>1.e-4){
            for(int i=0;i<n;++i)curr[i]=.60*lastRaw[i]+.40*trend[i]*all/center;
        }
        const int bad0=wrong(row,lastRaw);
        ++stat.fit;stat.bad0+=bad0;
        if(!bad0||Clock::now()+chrono::milliseconds(130)>=stop){trend=curr;stat.bad1+=wrong(row,trend);center=all;return;}
        auto best=curr;
        auto residual=[&](const array<double,100>& x){
            double tot=0.;
            for(auto [a,c,s]:row){
                const double z=sum(a,x)-sum(c,x);
                const double slack=s==0?abs(z):max(0.,-s*z);
                tot+=slack*slack/(a.size()+c.size()+.0001);
            }
            return tot;
        };
        double score=residual(best);
        vector<size_t> idx(row.size());iota(idx.begin(),idx.end(),0);
        for(int round=0;round<(style>=2?18:8)&&Clock::now()+chrono::milliseconds(80)<stop;++round){
            for(size_t ind:idx){
                const auto [a,c,s]=row[ind];
                const double v=sum(a,curr)-sum(c,curr);
                if(s&&s*v>=1.e-6||!s&&abs(v)<=1.e-5)continue;
                const double wa=sum(a,ds),wc=sum(c,ds),avg=(wa-wc)/sd;
                const double var=wa+wc-sd*avg*avg;
                if(var<=1.e-8)continue;
                const double t=(s*1.e-6-v)/var;
                for(int i=0;i<n;++i)curr[i]-=t*avg*ds[i];
                a.each([&](int i){curr[i]+=t*ds[i];});
                c.each([&](int i){curr[i]-=t*ds[i];});
            }
            double got=0.;
            for(int i=0;i<n;++i){curr[i]=max(.0001,curr[i]);got+=curr[i];}
            for(int i=0;i<n;++i)curr[i]*=all/got;
            const double val=residual(curr);
            if(val<score){best=curr;score=val;}
            reverse(idx.begin(),idx.end());
        }
        const auto prior=lastRaw;
        for(int i=0;i<n;++i)trend[i]=(style>=2?.75:.51)*best[i]+(style>=2?.25:.49)*prior[i];
        center=all;
        ++stat.used;stat.bad1+=wrong(row,trend);
    }
    void predict(Set a,Set b,const Moments& m,int actual,double repaired) {
        if(actual==0)return;
        const double prior=sum(a,m.mean)-sum(b,m.mean);
        ++stat.eval;stat.old+=prior*actual>0.;stat.repaired+=repaired*actual>0.;
        stat.cross+=(prior>0.)!=(repaired>0.);
    }
};
} // namespace consistent25
