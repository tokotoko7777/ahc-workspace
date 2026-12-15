#define AHC061_DIFFERENTIAL
#include "candidate.cpp"
#include <random>
int main(){
    std::mt19937 r(616101);
    uint64_t hash=0xcbf29ce484222325ULL;
    double time=0;
    long long updates=0,hits=0,transitions=0;
    for(int z=0;z<9;++z){
        Problem p;p.N=10;p.M=3+z%6;p.U=1+z%5;p.T=100;p.s.owner.fill(-1);p.mode=6;
        for(int a=0;a<100;++a){
            p.V[a]=50+r()%18000;
            if(a/10>0)p.adjacent[a].push_back(a-10);
            if(a/10<9)p.adjacent[a].push_back(a+10);
            if(a%10>0)p.adjacent[a].push_back(a-1);
            if(a%10<9)p.adjacent[a].push_back(a+1);
        }
        p.prepare_groups();
        for(auto& m:p.param)for(int k=0;k<5;++k)m[k]=(k==4?.1:.3)+(k==4?.4:.7)*(r()%818)/818.;
        for(int k=0;k<p.M;++k){
            int c=(11*k+11*z)%100;p.s.owner[c]=k;p.s.level[c]=1;p.s.piece[k]=c;
            p.weights[k].fill(1./p.profiles);
        }
        for(int t=0;t<100;++t){
            std::array<int,8> a{};
            std::array<Problem::Prob,8> forecast;
            for(int k=0;k<p.M;++k){p.choices[k]=p.allowed(p.s,k);forecast[k]=p.forecast(k);}
            auto b=p.compact(p.s);
            a[0]=p.choices[0][r()%p.choices[0].size()];
            for(int k=1;k<p.M;++k)
                a[k]=p.opponent(b,k,k*3,(r()%10613)/10613.,(r()%10613)/10613.).move;
            if(t%13==3){
                auto start=std::chrono::steady_clock::now();
                for(int q=0;q<5;++q){
                    p.algorithm_seed=62130+13131*q;
                    int move=p.choose(t,std::chrono::steady_clock::time_point::max());
                    hash=(hash^move)*1099511628211ULL;
                }
                time+=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
            }
            for(int k=1;k<p.M;++k)p.observe(k,a[k]);
            p.s=p.simulate(p.s,a);
        }
        updates+=p.belief_lookups;hits+=p.belief_aliases;transitions+=p.visited;
    }
    std::cout<<"hash="<<hash<<" transitions="<<transitions<<" updates="<<updates
        <<" alias_hits="<<hits<<" seconds="<<time<<'\n';
}
