#define main ordinary_solver_entry
#define AHC075_TIGHT_STRIDE
#include "exact_layers.cpp"
#undef main
#include <random>

static int brute(const Layer& s) {
    std::vector<int> sums{0};
    for(int v:s.cards) {
        const int before=sums.size();
        for(int i=0;i<before;++i)sums.push_back(sums[i]+v);
    }
    return std::count_if(sums.begin(),sums.end(),[&](int v){return v<=s.cut;});
}
int main() {
    const Layer a{{3,3,5},3},b{{2,3},2};
    const auto out=compose(a,b);
    assert(out.cut==14&&brute(out)==14);
    std::mt19937 r(20261214);
    int tightened=0;
    for(int i=0;i<6000;++i) {
        Layer high{std::vector<int>(1+r()%7),0},low{std::vector<int>(1+r()%7),0};
        for(auto& v:high.cards) v=1+r()%10;
        for(auto& v:low.cards) v=1+r()%10;
        high.cut=int(r()%(high.sum()+2))-1;
        low.cut=int(r()%(low.sum()+1))-1;
        const auto out=compose(high,low);
        assert(std::all_of(out.cards.begin(),out.cards.end(),[](int v){return v>=1;}));
        const int got=brute(out),expect=(brute(high)<<low.cards.size())+brute(low);
        assert(got==expect);
        assert(brute(out.complement())==(1<<out.cards.size())-expect);
        const int baseline=high.cut<0 ? low.cut : high.cut*(low.sum()+1)+low.sum();
        assert(out.cut<=baseline);
        tightened+=out.cut<baseline;
    }
    std::cout<<"differential=6000 reduced="<<tightened<<'\n';
}
