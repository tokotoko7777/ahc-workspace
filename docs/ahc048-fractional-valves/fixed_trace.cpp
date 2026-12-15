#define AHC048_UNIT
#ifndef AHC048_FIXED_ARM
#define AHC048_FIXED_ARM 0
#endif
#if AHC048_FIXED_ARM == 5
#include "with-pairs.cpp"
#else
#include "candidate.cpp"
#endif
int main(){
    using namespace split_reserve;
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    int n,k,h,T,D;
    if(!(std::cin>>n>>k>>h>>T>>D))return 1;
    std::vector<Color> tube(k),target(h);
    for(auto& c:tube)for(double& x:c)std::cin>>x;
    for(auto& c:target)for(double& x:c)std::cin>>x;
    const auto eng=Engine(n,h,T,D,tube,target);
    const auto base=eng.run({4,.65,6.},0,Clock::now()+std::chrono::milliseconds(500));
    assert(base);
    auto best=*base;const auto stop=Clock::now()+std::chrono::milliseconds(550);
    const long long before=best.absolute;
    refit48::Stat r;remove48::Stat d;terminal48::Stats t;TailStats tail;
    constexpr int arm=AHC048_FIXED_ARM;
    if(arm==2||arm==3||arm==4)best=refit48::improve(best,n,h,D,tube,target,2,stop,r);
    if(arm==3)best=remove48::prune(best,n,h,D,tube,target,stop,d);
    if(arm==1||arm==4)best=terminal48::finish(best,n,h,D,tube,target,1,2,stop,t);
    long long before_seal=best.absolute;
    best=finish_sealed_tails(best,n,h,T,D,tube,target,stop,&tail);
    const int bin=n/best.cells;
    for(int i=0;i<n;++i)for(int j=0;j<n-1;++j)
        std::cout<<((j+1)%best.cells==0||j+1>=best.cells*bin)<<(j+2==n?'\n':' ');
    for(int i=0;i<n-1;++i)for(int j=0;j<n;++j)
        std::cout<<1<<(j+1==n?'\n':' ');
    for(auto [op,a,b,k]:best.events) {
        std::cout<<op<<' '<<a/n<<' '<<a%n;
        if(op==1)std::cout<<' '<<k;
        if(op==4)std::cout<<' '<<b/n<<' '<<b%n;
        std::cout<<'\n';
    }
    std::cerr<<"FIXED "<<before<<' '<<before_seal<<' '<<r.gain<<' '<<d.drops<<' '<<d.gain
      <<' '<<t.gain_windows<<' '<<t.gain_tail<<' '<<t.pours_removed<<' '<<tail.links
      <<' '<<tail.candidates<<' '<<tail.positions<<' '<<best.absolute<<'\n';
#if AHC048_FIXED_ARM == 5
    const auto z=pair48::stats;
    std::cerr<<"PAIR "<<z.edges<<' '<<z.small<<' '<<z.big<<' '<<z.rewires<<' '
       <<std::llround(z.gain*1e4)<<' '<<z.us<<'\n';
#endif
}
