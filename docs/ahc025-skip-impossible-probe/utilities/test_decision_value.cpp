#define AHC025_CERT_TEST
#include "engine-calibration.cpp"
int main(){
    std::mt19937 rng(98273152);
    int zero=0;
    for(int i=0;i<60000;++i){
        const int n=1+rng()%64;
        std::vector<double> d(n);
        std::vector<int> g(n);
        long long sumA=0,sumB=0;
        std::array<long long,3> byA{},byB{};
        for(int j=0;j<n;++j){
            int a=1+rng()%70,b=1+rng()%70,s=g[j]=int(rng()%3)-1;
            d[j]=a-b;sumA+=a;sumB+=b;byA[s+1]+=a;byB[s+1]+=b;
        }
        const double direct=double(std::min(sumA,sumB)-std::min(byA[0],byB[0])-
                  std::min(byA[1],byB[1])-std::min(byA[2],byB[2]))/n;
        const double reduced=decal25::rawValue(d,g);
        assert(direct==reduced);
        zero+=direct==0.;
    }
    std::cout<<"60000 finite scenario-bank checks, "<<zero<<" without decision value\n";
}
