#define AHC_RUN_BUDGET_DP
#define main archived_solver_main
#include "run-budget-dp.cpp"
#undef main

// Independent small exact-count oracle: a binomial coefficient computed by
// integer products for k<=30, then enumerate all legal repeat allocations.
double exact_mass(int k,int d,double p) {
    if(d<0 || k<d) return 0.;
    long double c=1.;
    for(int j=1;j<=d;++j) c=c*(k-j+1)/j;
    return c*std::pow(1.-p,d)*std::pow(p,k-d);
}
double model(const std::vector<RunPiece>& s,const std::vector<int>& a,double p) {
    int time=0;
    double product=1.;
    for(int i=0;i+1<int(a.size());++i) {
        double prob=exact_mass(a[i],s[i].length,p);
        if(s[i].stops) for(int d=s[i].length+1;d<=a[i];++d) prob+=exact_mass(a[i],d,p);
        product*=prob; time+=a[i];
    }
    double finish=0.;
    const int len=s.back().length;
    for(int j=len;j<=a.back();++j)
        finish+=exact_mass(j-1,len-1,p)*(1.-p)*(401-time-j);
    return product*finish;
}
int main() {
    std::mt19937 rng(914211);
    int done=0;
    for(int k=0;k<5000;++k) {
        const int n=1+rng()%4;
        const double p=(10+rng()%41)/100.;
        int total=0;
        std::vector<RunPiece> s;
        for(int i=0;i<n;++i) {
            const int len=1+rng()%4, nominal=len+rng()%4;
            total+=nominal;
            s.push_back({i%4,len,nominal,bool(rng()&1)});
        }
        std::vector<int> x(n);
        double brute=-1.;
        auto dfs=[&](auto&& self,int i,int left)->void {
            if(i==n) {
                if(left==0) brute=std::max(brute,model(s,x,p));
                return;
            }
            const int w=i==n-1?8:4;
            for(int j=std::max(s[i].length,s[i].nominal-w);j<=std::min(left,s[i].nominal+w);++j) {
                x[i]=j;
                self(self,i+1,left-j);
            }
        };
        dfs(dfs,0,total);
        const auto ret=allocate_run_budget(s,p,total);
        if(ret.size()!=s.size() || std::accumulate(ret.begin(),ret.end(),0)!=total) return 2;
        if(std::abs(model(s,ret,p)-brute)>1e-9) return 3;
        ++done;
    }
    std::cout<<done<<" fixed-budget models match exhaustive enumeration\n";
}
