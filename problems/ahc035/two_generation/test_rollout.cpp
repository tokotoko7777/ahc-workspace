#define AHC035_ROLLOUT_TEST
#include "two_generation.cpp"

using namespace rollout;
int main(){
    mt19937 rng(35360);
    Solver s;
    Population p;
    long long before=0,after=0;
    for(int j=0;j<144;++j){
        for(int i=0;i<P;++i)for(int f=0;f<M;++f)
            p[i][f]=j%3==0?rng()%101:j%3==1?60+(rng()%15):10+int((f*791+j)%50)+rng()%6;
        if(j%7==0)for(int i=10;i<15;++i)p[i]=p[i-1];
        const auto original=s.baseline(p);
        const int steps=16000;
        Order x,y;
        auto a=[&]{auto t=Clock::now();x=s.optimize(p,original,T-1,Time::max(),steps);
            before+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();};
        auto b=[&]{auto t=Clock::now();y=fast_final(s,p,original,Time::max(),steps);
            after+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-t).count();};
        if(j&1){b();a();}else{a();b();}
        assert(x==y);
    }
    cout<<"MATCH 144 layouts, "<<144LL*16000<<" proposals each. Solver wall: "
        <<before*1e-9<<" -> "<<after*1e-9<<" s.\n";
    for(int it=0;it<960;++it){
        for(auto& x:p)for(int& v:x)v=rng()%101;
        Order z{};iota(z.begin(),z.end(),0);shuffle(z.begin(),z.end(),rng);
        auto bits=tape(seed_for(it,1));
        Population children;
        int value=apply(p,z,bits,&children);
        auto field=[&](int x,int y){return p[z[y*N+x]];};
        Population direct;
        int e=0;
        for(int dir=0;dir<2;++dir){
            for(int y=0;y<N-(dir==1);++y)for(int x=0;x<N-(dir==0);++x){
                for(int f=0;f<M;++f){
                    auto own=field(x,y),other=field(x+(dir==0),y+(dir==1));
                    direct[e][f]=((bits[e]/(1<<f))%2)?other[f]:own[f];
                }
                ++e;
            }
        }
        assert(e==P&&children==direct&&value==maximum(children));
        auto opposite=bits;for(auto& b:opposite)b^=ALL;
        Population anti;
        apply(p,z,opposite,&anti);
        for(int e=0;e<P;++e)for(int f=0;f<M;++f){
            const auto [a,b]=physical_edges[e];
            assert(anti[e][f]+children[e][f]==p[z[a]][f]+p[z[b]][f]);
        }
    }
    cout<<"MATCH 960 grid offspring populations and their inverted-mask pair sums\n";
}
