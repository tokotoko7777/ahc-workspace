#define AHC061_DIFFERENTIAL
#include "sparse-risk.cpp"
#include <random>
#include <bit>
int main(){
    Problem p;
    std::mt19937 rng(104312);
    long long pairs=0,zero=0,duplicate=0,max_case=0;
    for(int i=0;i<36000;++i){
        const int M=2+i%7, scale=i%101;
        std::array<Problem::Greedy,8> f{};
        for(int j=1;j<M;++j){
            for(int a=0;a<100;++a)if(int(rng()%100)<scale||a==j-1){
                f[j].legal_mask|=p.bit(a);
                if(rng()%5==0||a==j-1)f[j].mask|=p.bit(a);
            }
            const double eps=.1+(rng()%401)*.001;
            f[j].random=eps/p.pop(f[j].legal_mask);
            f[j].chosen=(1-eps)/p.pop(f[j].mask);
        }
        auto q=p.sparse_risk(f,M,p.all);
        for(int a=0;a<100;++a){
            const auto z=p.bit(a);
            const auto dense=p.dense_risk(f,M,z),sparse=q.prob(z,a);
            assert(std::bit_cast<uint64_t>(dense.first)==std::bit_cast<uint64_t>(sparse.first));
            assert(std::bit_cast<uint64_t>(dense.second)==std::bit_cast<uint64_t>(sparse.second));
            zero+=(dense==std::pair(1.,0.));duplicate+=dense.first+dense.second<1.-1e-14;
            max_case+=scale==100;
            ++pairs;
        }
    }
    assert(pairs==3600000&&zero>190000&&duplicate>300000&&max_case>10000);
    std::cout<<"exact sparse / dense bit equality "<<pairs<<" zero "<<zero<<" multiple "<<duplicate<<" all legal "<<max_case<<"\n";
}
