#define AHC063_TEST
#include "solver.cpp"
#include <random>

int main(){
    Problem p;p.n=16;p.m=172;p.c=5;
    p.goal.assign(5,1);
    std::mt19937 rng(630641);
    std::vector<int> free;
    for(int i=0;i<p.n*p.n;++i){
        const int x=i/p.n,y=i%p.n;
        p.adj[i]={x>0?i-p.n:-1,x+1<p.n?i+p.n:-1,y>0?i-1:-1,y+1<p.n?i+1:-1};
        if(y||x>4)free.push_back(i);
    }
    std::shuffle(free.begin(),free.end(),rng);
    p.initial.body={64,48,32,16,0};p.initial.colors.assign(5,1);
    for(int i=5;i<p.m;++i){
        int c=1+rng()%p.c;p.goal.push_back(c);p.initial.food[free[i-5]]=c;
    }
    Problem::CompactSearch s(p,p.score(p.initial,0),"");
    constexpr int rounds=4000,steps=700;
    std::vector<int> moves(rounds*steps);
    for(auto &v:moves)v=rng()%4;
    const auto original=p.initial;const auto initial=s.root();
    double sums[2]{};
    uint64_t sum[2]{};
    for(int run=0;run<6;++run){
        for(int mode:{run%2,1-run%2}){
            auto start=Clock::now();
            uint64_t digest=0;long long done=0;
            for(int r=0;r<rounds;++r){
                if(!mode){
                    State x=original;
                    for(int j=0;j<steps;++j)done+=p.apply(x,moves[r*steps+j]);
                    digest+=uint64_t(p.score(x,0))*3111+x.body.front()*547+x.colors.size();
                }else{
                    auto x=initial;
                    for(int j=0;j<steps;++j)done+=s.apply(x,moves[r*steps+j]);
                    digest+=uint64_t(s.cost(x)-x.time)*3111+x.head()*547+x.k;
                }
            }
            auto dt=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            digest^=uint64_t(done)<<32;
            if(run==0)sum[mode]=digest;else assert(sum[mode]==digest);
            sums[mode]+=dt;
            std::cout<<"repeat="<<run<<" arm="<<(mode?"ring":"deque")<<" simulated="<<rounds*steps<<" elapsed_ms="<<dt
                     <<" checksum="<<digest<<'\n';
        }
    }
    assert(sum[0]==sum[1]);
    std::cout<<"speed_ratio="<<sums[0]/sums[1]<<'\n';
}
