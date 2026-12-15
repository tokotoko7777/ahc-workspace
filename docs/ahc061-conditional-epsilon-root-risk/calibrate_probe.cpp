#define AHC061_DIFFERENTIAL
#include "candidate.cpp"
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Problem p;if(!p.init())return 1;
    struct Stats{int n=0,nrisk=0;double nll=0,collision=0,brier=0,accuracy=0,value_weight=0,weighted=0;};
    std::array<Stats,3> stats{};
    for(int t=0;t<p.T;++t){
        std::array<int,8> moves;
        for(int a=0;a<p.M;++a)if(!(std::cin>>moves[a]))return 2;
        auto& s=stats[t<25?0:t<60?1:2];
        const int x=moves[0];
        double none=1,one=0;
        int seen=0;bool possible=false;
        for(int a=1;a<p.M;++a){
            p.choices[a]=p.allowed(p.s,a);
            const auto pr=p.forecast(a);
            const int y=moves[a];
            assert(pr[y]>0);
            s.n++;s.nll-=std::log(pr[y]);
            const double hit=pr[x];
            possible|=hit>0;one=one*(1-hit)+none*hit;none*=1-hit;
            seen+=y==x;p.observe(a,y);
        }
        if(possible){
            std::array<double,3> v{none,one,std::clamp(1-none-one,0.,1.)};
            const int k=std::min(2,seen);
            const double z=std::max(1e-14,v[k]);
            const double cost=-std::log(z);
            ++s.nrisk;s.collision+=cost;s.weighted+=p.V[x]*cost;s.value_weight+=p.V[x];
            for(int j=0;j<3;++j){const double d=v[j]-(j==k);s.brier+=d*d;}
            s.accuracy+=std::distance(v.begin(),std::max_element(v.begin(),v.end()))==k;
        }
        p.s=p.simulate(p.s,moves);
    }
    std::cerr<<p.eps_tests<<" "<<p.eps_hits<<"\n";
    std::cout.precision(14);
    for(auto s:stats)std::cout<<s.n<<' '<<s.nll<<' '<<s.nrisk<<' '<<s.collision<<' '<<s.brier<<' '<<s.accuracy<<' '<<s.value_weight<<' '<<s.weighted<<'\n';
}
