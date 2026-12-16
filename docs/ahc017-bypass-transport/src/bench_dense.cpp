#define AHC017_NO_MAIN
#include "engine-repriced.cpp"
#include "own_lib_hungarian.inc"
#include "dense_assignment.inc"
#include <cstdlib>
struct Matrix{std::vector<int> cap;std::vector<std::vector<I64>> cost;};
int main(int argc,char** argv){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    int n,d;std::vector<Matrix> v;
    while(std::cin>>n>>d){
        Matrix z{std::vector<int>(d),std::vector<std::vector<I64>>(n,std::vector<I64>(d))};
        for(auto& x:z.cap)std::cin>>x;
        for(auto& row:z.cost)for(auto& w:row)std::cin>>w;
        v.push_back(std::move(z));
    }
    int real=v.size(),different=0;
    std::mt19937 gen(171917);
    for(int k=0;k<480;++k){
        n=1+gen()%26;d=1+gen()%13;
        Matrix z{std::vector<int>(d),std::vector<std::vector<I64>>(n,std::vector<I64>(d))};
        for(int i=0;i<n;++i)++z.cap[gen()%d];
        for(auto& row:z.cost)for(auto& w:row)w=gen()%7<2?batch17::forbid:gen()%240;
        v.push_back(std::move(z));
    }
    auto cost=[&](const Matrix& z,const std::vector<int>& x){
        if(x.empty())return batch17::forbid;
        std::vector<int> slots(z.cap.size());
        I64 sum=0;
        for(size_t i=0;i<x.size();++i){assert(x[i]>=0&&x[i]<int(slots.size()));++slots[x[i]];sum+=z.cost[i][x[i]];}
        assert(slots==z.cap);return sum;
    };
    for(int i=0;i<int(v.size());++i){
        auto& z=v[i];auto a=batch17::assign(z.cost,z.cap),b=dense17::assign(z.cost,z.cap);
        assert(cost(z,a)==cost(z,b));
        if(i<real)different+=a!=b;
    }
    std::cout<<"matrices="<<real<<" same_days="<<real-different<<" synthetic="<<v.size()-real<<'\n';
    if(!real)return 0;
    int rounds=argc>1?std::atoi(argv[1]):8;
    const int reps=std::max(1,300/real);
    for(int j=0;j<rounds;++j){
        auto begin=SearchClock::now();uint64_t h=0;
        bool dense=(j%4==1||j%4==2);
        for(int r=0;r<reps;++r)for(int i=0;i<real;++i){
            auto& z=v[i];auto ans=dense?dense17::assign(z.cost,z.cap):batch17::assign(z.cost,z.cap);
            h=(h^uint64_t(cost(z,ans)))*1099511628211ULL;
        }
        std::cout<<(dense?"hungarian":"residual-flow")<<" us="<<batch17::micro(begin)<<" hash="<<h<<'\n';
    }
}
