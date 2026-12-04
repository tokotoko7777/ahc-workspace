#define main solver_main
#include "packed-multiacc-ties.cpp"
#undef main
int main() {
    Maze m; if(!m.read()) return 2;
    std::mt19937 rng(8819);
    using V=std::vector<int>;
    std::vector<V> seeds;
    for(int j=0;j<20;++j) {
        auto a=m.geometric({0,1,2,3},1.4+j*.05);
        for(int k=0;k<16;++k) a[rng()%Maze::turns]=rng()%4;
        seeds.push_back(a);
    }
    unsigned long long sum=0;
    const auto start=std::chrono::steady_clock::now();
    for(auto a:seeds) {
        for(int s=0;s<9;++s) triple_sweep(m,a,s%3);
        for(auto d:a) sum=sum*131+d+1;
    }
    std::cout<<sum<<' '<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<'\n';
}
