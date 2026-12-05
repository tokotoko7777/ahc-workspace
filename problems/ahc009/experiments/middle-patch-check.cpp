#define main middle_patch_solver
#include "middle-patch.cpp"
#undef main

int main() {
    Maze m;
    if(!m.read()) return 2;
    auto base=m.greedy(3.,{0,1,2,3});
    auto a=m.greedy(1.5,{3,2,1,0});
    auto b=m.geometric({0,1,2,3},1.4);
    const std::vector<const std::vector<int>*> donors{&a,&b};
    auto fast=middle_patch(m,base,donors,-1e80);
    assert(fast.seed>=0);
    const auto transitions=m.transitions();
    ForwardBackwardDP<int> exact(Maze::cells);
    std::vector<double> initial(Maze::cells);
    initial[m.start]=1.;
    MiddlePatch ref;
    int n=0;
    for(int k=0;k<int(donors.size());++k) for(int l=8;l<=134;l+=6)
        for(int r=l+12;r<=std::min(Maze::turns-8,l+64);r+=4) {
            auto copy=base;
            const auto& d=*donors[k];
            if(d[r-1]==base[r-1]) continue;
            int diff=0;
            for(int i=l;i<r;++i) {
                diff+=d[i]!=base[i];
                copy[i]=d[i];
            }
            if(diff<8) continue;
            exact.build(initial,std::move(copy),transitions);
            const auto value=exact.score();
            if(value>ref.value+1e-9) ref={l,r,k,value};
            ++n;
        }
    if(fast.left!=ref.left || fast.right!=ref.right || fast.seed!=ref.seed ||
        std::abs(fast.value-ref.value)>1e-9) return 1;
    std::cout<<n<<" exact candidate comparisons\n";
}
