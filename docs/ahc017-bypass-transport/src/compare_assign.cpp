#define AHC017_NO_MAIN
#include "engine-repriced.cpp"
#include "own_lib_min_cost_flow.inc"
namespace other{
std::vector<int> convert(const std::vector<std::vector<I64>>& price,const std::vector<int>& load){
    int n=price.size(),d=load.size(),s=n+d,t=s+1;
    MinCostFlow<int,I64> f(t+1);
    std::vector<std::vector<int>> index(n,std::vector<int>(d,-1));
    for(int j=0;j<d;++j)if(load[j])f.add_edge(n+j,t,load[j],0);
    for(int i=0;i<n;++i){
        f.add_edge(s,i,1,0);
        for(int j=0;j<d;++j)if(load[j]&&price[i][j]<batch17::forbid)index[i][j]=f.add_edge(i,n+j,1,price[i][j]);
    }
    if(f.flow(s,t,n,batch17::forbid).first!=n)return {};
    std::vector<int> dst(n);
    for(int i=0;i<n;++i)for(int j=0;j<d;++j)if(index[i][j]>=0&&f.get_edge(index[i][j]).flow){dst[i]=j;break;}
    return dst;
}
}
int main(){
    std::mt19937 rng(17172026);
    std::vector<std::vector<std::vector<I64>>> fees;
    std::vector<std::vector<int>> caps;
    for(int trial=0;trial<960;++trial){
        int n=48+rng()%49,d=8+rng()%23;
        std::vector<int> load(d);
        for(int i=0;i<n;++i)++load[rng()%d];
        std::vector<std::vector<I64>> fee(n,std::vector<I64>(d));
        for(auto& x:fee)for(auto& z:x)z=rng()%17==0?batch17::forbid:rng()%600;
        fees.push_back(std::move(fee));caps.push_back(std::move(load));
    }
    auto sum=[&](bool library){
        uint64_t h=0;
        for(size_t i=0;i<fees.size();++i){
            auto x=library?other::convert(fees[i],caps[i]):batch17::assign(fees[i],caps[i]);
            for(int j:x)h=(h^uint64_t(j+1))*1099511628211ULL;
        }
        return h;
    };
    for(size_t i=0;i<fees.size();++i)assert(other::convert(fees[i],caps[i])==batch17::assign(fees[i],caps[i]));
    for(int j=0;j<6;++j){
        auto begin=SearchClock::now();auto h=sum(j%2);
        std::cout<<(j%2?"library ":"local ")<<h<<" us="<<batch17::micro(begin)<<'\n';
    }
}
