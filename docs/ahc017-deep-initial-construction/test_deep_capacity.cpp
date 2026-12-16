#define AHC017_NO_MAIN 1
#include "engine-deep-auction.cpp"
bool brute_match(int at,int m,int d,int cap,std::vector<int>& used,const std::vector<I64>& x) {
    if(at==m)return true;
    for(int k=0;k<d;++k)if(used[k]<cap&&x[at*d+k]<(1ll<<59)){
        ++used[k];if(brute_match(at+1,m,d,cap,used,x))return true;--used[k];
    }
    return false;
}
int main(){
    constexpr I64 bad=I64(1ll)<<59;
    std::mt19937 rng(4948131);
    int true_good=0,true_impossible=0,false_safe=0;
    for(int p=0;p<8100;++p){
        const int m=3+rng()%7,d=2+rng()%5,k=(m+d-1)/d;
        std::vector<I64> possible(m*d,bad);
        for(int i=0;i<m;++i){
            int z=rng()%d;possible[i*d+z]=1+rng()%1000;
            for(int j=0;j<d;++j)if(rng()%3==0)possible[i*d+j]=rng()%1024;
        }
        std::vector<int> use(d,0);
        const bool expect=brute_match(0,m,d,k,use,possible);
        const auto x=scaffold17::allocate(m,d,k,possible,SearchClock::now()+std::chrono::seconds(2));
        if(!expect){assert(x.empty());++true_impossible;}
        else if(x.empty())++false_safe;
        else{
            assert(int(x.size())==m);
            std::fill(use.begin(),use.end(),0);
            for(int i=0;i<m;++i){
                assert(x[i]>=0&&x[i]<d&&possible[i*d+x[i]]<bad);
                assert(++use[x[i]]<=k);
            }
            ++true_good;
        }
    }
    std::cout<<true_impossible<<" impossible masked allocations never returned illegal assignments; "
            <<true_good<<" valid completions, "<<false_safe<<" safe fallbacks despite feasible optimum\n";
}
