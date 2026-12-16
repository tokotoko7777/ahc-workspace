#define AHC017_NO_MAIN 1
#include "engine-neutral-receiver-shadow.cpp"
bool brute(const std::array<neutral17::Choice,32>& m,int d,unsigned mask){
    if(!mask)return true;
    if(d<=0)return false;
    const unsigned can=m[d-1].bits&mask;
    for(unsigned k=can;;k=(k-1)&can){
        if(__builtin_popcount(k)<=m[d-1].room&&brute(m,d-1,mask^k))return true;
        if(!k)break;
    }
    return false;
}
int main(){
    std::mt19937 r(99817713);
    int yes=0,total=0;
    for(int it=0;it<45000;++it){
        const int d=2+r()%7,n=1+r()%4;
        std::array<neutral17::Choice,32> p{};
        const auto k=(1u<<n)-1;
        for(int j=0;j<d;++j)p[j]={static_cast<unsigned>(r()&k),static_cast<int>(r()%(n+1))};
        const bool z=neutral17::fits(p,k,d);
        assert(z==brute(p,d,k));yes+=z;++total;
    }
    std::cout<<total<<" independent exact receiver allocations, "<<yes<<" feasible\n";
}
