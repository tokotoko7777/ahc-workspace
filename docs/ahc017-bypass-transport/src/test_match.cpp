#define AHC017_NO_MAIN
#include "engine-batch.cpp"
int main(){
    using batch17::forbid;
    std::mt19937 rng(170017);
    std::uint64_t leaves=0;
    for(int trial=0;trial<18000;++trial){
        int n=1+rng()%8,d=1+rng()%5;
        std::vector<int> caps(d);for(int i=0;i<n;++i)++caps[rng()%d];
        std::vector<std::vector<I64>> w(n,std::vector<I64>(d));
        for(auto& x:w)for(auto& z:x)z=rng()%9<2?forbid:rng()%60;
        auto got=batch17::assign(w,caps);
        I64 best=forbid;
        auto dfs=[&](auto&& self,int i,I64 val)->void{
            if(i==n){++leaves;best=std::min(best,val);return;}
            for(int k=0;k<d;++k)if(caps[k]&&w[i][k]<forbid){--caps[k];self(self,i+1,val+w[i][k]);++caps[k];}
        };
        dfs(dfs,0,0);
        if(got.empty())assert(best==forbid);
        else{
            std::vector<int> used(d);I64 sum=0;
            for(int i=0;i<n;++i){++used[got[i]];sum+=w[i][got[i]];}
            assert(used==caps&&sum==best);
        }
    }
    std::cout<<"assignment_trials=18000 brute_leaves="<<leaves<<"\n";
}
