#define AHC030_TEST
#include "submitted-arm.cpp"
using namespace posterior30::stop30;
double bruteLeaf(const Mass& v,unsigned mask,int a){
    if(popcount(mask)<=1)return 0.;
    double t=0.;for(unsigned r=mask;r;r&=r-1)t+=v[countr_zero(r)];
    double out=t*(popcount(mask)-1);
    if(a)for(unsigned r=mask;r;r&=r-1){
        int h=countr_zero(r);
        out=min(out,t-v[h]+bruteLeaf(v,mask^(1u<<h),a-1));
    }
    return out;
}
pair<double,double> bruteFrame(const vector<posterior30::stop30::World>& w,const vector<Question>& q,int first,int groupCount,int A,double paidFloor){
    using W=pair<int,double>;
    vector<W> root;
    for(int i=0;i<int(w.size());++i)root.emplace_back(i,w[i].p);
    auto leafRisk=[&](const vector<W>& st,int cap){
        Mass m{};unsigned k=0;
        for(auto [i,p]:st){k|=1u<<w[i].g;m[w[i].g]+=p;}
        return bruteLeaf(m,k,cap);
    };
    auto split=[&](const vector<W>& st,const Question& a){
        vector<vector<W>> r(a.bins.size());
        for(auto [i,p]:st)for(int z=0;z<int(a.bins.size());++z)
            if(a.bins[z].possible[i])r[z].emplace_back(i,p*a.bins[z].p[i]);
        return r;
    };
    auto two=[&](const vector<W>& slice,int last,int left){
        double best=leafRisk(slice,left);if(best==0.)return 0.;
        double pri=0.;for(auto [i,p]:slice)pri+=p;
        for(int x=0;x<int(q.size());++x){
            if(x==last&&q[x].dig)continue;
            double now=pri*q[x].price;
            for(const auto& st:split(slice,q[x]))now+=leafRisk(st,left);
            best=min(best,now);
        }
        return best;
    };
    if(first>=0){
        pair<double,double> out{q[first].price,q[first].price};
        for(const auto& st:split(root,q[first])){
            out.first+=leafRisk(st,A);
            out.second+=two(st,first,A);
        }
        return out;
    }
    vector<W> neg;
    double zero=0.,wrong=0.;
    for(auto [i,p]:root)if(w[i].g==-1-first)zero+=p;else wrong+=p,neg.emplace_back(i,p);
    double charge=zero*paidFloor+wrong;
    return {charge+leafRisk(neg,A-1),charge+two(neg,-1,A-1)};
}
int main(){
    std::mt19937 rng(740314);
    auto close=[](double a,double b){assert(abs(a-b)<2.e-9);};
    for(int it=0;it<24000;++it){
        const int g=1+rng()%8,lim=rng()%5;
        Mass v{};for(int j=0;j<g;++j)v[j]=(rng()%12)/15.;
        const unsigned active=unsigned(rng())&((1u<<g)-1);
        close(leaf(v,active,lim).cost,bruteLeaf(v,active,lim));
    }
    for(int it=0;it<1800;++it){
        const int g=2+rng()%4,n=g+rng()%5,A=rng()%4;
        vector<posterior30::stop30::World> w;
        double sum=0.;
        for(int i=0;i<n;++i){double p=1+rng()%200;w.push_back({p,i%g});sum+=p;}
        for(auto &w:w)w.p/=sum;
        vector<Question> q;
        for(int x=0;x<3;++x){
            int size=2+rng()%4;
            Question a{x,x!=2,x!=2?1.:.1*sqrt(size),vector<Bin>(size)};
            for(int z=0;z<size;++z)a.bins[z].y=z;
            for(int j=0;j<n;++j){
                if(x!=2){
                    auto& b=a.bins[rng()%size];b.possible[j]=true;b.p[j]=1.;
                }else{
                    int tot=0;for(auto& b:a.bins){b.p[j]=1+rng()%100;tot+=b.p[j];b.possible[j]=true;}
                    for(auto& b:a.bins)b.p[j]/=tot;
                }
            }
            q.push_back(std::move(a));
        }
        int old=(A>0&&it%4==0)?-1-(rng()%g):rng()%q.size();
        double floorLeft=it%5==0?.1:0.;
        auto c=evaluate(w,q,g,old,A,floorLeft,Clock::now()+chrono::seconds(1));
        assert(c.valid);
        auto pair0=bruteFrame(w,q,old,g,A,floorLeft);
        close(c.base.cost,pair0.second);
        auto ref=pair0;
        vector<int> top(g);iota(top.begin(),top.end(),0);
        Mass vote{};for(const auto& z:w)vote[z.g]+=z.p;
        stable_sort(top.begin(),top.end(),[&](int a,int b){return vote[a]>vote[b];});
        if(old<0&&find(top.begin(),top.begin()+2,-1-old)==top.begin()+2)top.insert(top.begin()+2,-1-old);
        auto test=[&](int i){auto z=bruteFrame(w,q,i,g,A,floorLeft);ref.first=min(ref.first,z.first);ref.second=min(ref.second,z.second);};
        for(int i=0;i<int(q.size());++i)test(i);
        if(A)for(int i=0;i<min(int(top.size()),old<0?3:2);++i)test(-1-top[i]);
        close(c.one.cost,ref.first);close(c.two.cost,ref.second);
    }
    for(int it=0;it<7200;++it){
        const int k=2+rng()%399,o=rng()%(min(1000,k*20)+1);
        const long double e=(1+rng()%20)/100.L;
        long double mu=(k-o)*e+o*(1.L-e),sd=sqrt(k*e*(1.L-e));
        long double xd=mu+(int(rng()%24)-12)*sd;
        int y=(it%7==0?0:max(0,int(round(xd))));
        auto cdf=[&](long double r){return (1.L+erfl((r-mu)/(sqrtl(2.L)*sd)))/2.L;};
        long double ref=cdf(y+.5L)-(y==0?0.L:cdf(y-.5L));
        assert(fabsl(ref-terminal::response(y,double(mu),double(sd)))<1.e-12L);
    }
    cout<<"24000 terminal states, 1800 adaptive response trees and 7200 clip/round likelihoods agree with independent checks\n";
}
