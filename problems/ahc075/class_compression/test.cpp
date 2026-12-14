#define AHC075_TEST
#include "compress.cpp"
#include <cassert>
#include <random>

std::vector<int> sums(const Answer& a) {
    std::vector<int> t{0};
    for(int x:a.w) {
        const int n=t.size();
        for(int i=0;i<n;++i)t.push_back(t[i]+x);
    }
    return t;
}
std::vector<bool> admitted(const Answer& a) {
    std::vector<bool> m;
    for(int x:sums(a))m.push_back(x<=a.k);
    return m;
}
int main() {
    std::mt19937 r(751214);
    int tested=0,strict=0;
    for(int i=0;i<800;++i) {
        Answer a{0,std::vector<int>(2+r()%8)};
        for(auto& w:a.w)w=1+r()%19;
        a.k=1+r()%std::accumulate(a.w.begin(),a.w.end(),0);
        auto truth=admitted(a);
        auto groups=a.w;
        std::sort(groups.begin(),groups.end());
        groups.erase(std::unique(groups.begin(),groups.end()),groups.end());
        for(int w:groups) {
            auto actual=best_class(a,w);
            std::pair<int,int> expected{a.k,w};
            for(int x=1;x<=w;++x) {
                auto b=a;
                std::replace(b.w.begin(),b.w.end(),w,x);
                const auto weights=sums(b);
                int lo=1,hi=a.k;
                for(size_t m=0;m<weights.size();++m) {
                    if(truth[m])lo=std::max(lo,weights[m]);
                    else hi=std::min(hi,weights[m]-1);
                }
                if(lo<=hi)expected=std::min(expected,{lo,x});
            }
            assert((std::pair{actual.second,actual.first}==expected));
            ++tested;
        }
        auto b=a;compress(b);
        assert( b.k<=a.k && admitted(b)==truth);
        strict+=b.k<a.k;
        auto c=a;compress(c,true);
        assert(c.k<=a.k&&admitted(c)==truth);
    }
    // The empty subset only: dividing then rounding up to 1 would be wrong.
    Answer b{1,std::vector<int>(60,3)};
    const auto c=b;compress(b);
    assert(b.k==1&&b.w==c.w);
    std::cout<<tested<<" exact class comparisons, "<<strict<<" strict total reductions\n";
}
