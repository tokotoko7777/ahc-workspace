#define AHC_TARGETED_QUAD
#define main solver_main
#include "packed-targeted-quad.cpp"
#undef main
int main(){
    Maze m;if(!m.read())return 1;
    std::mt19937 rng(6161);
    ForwardBackwardDP<int> dp(Maze::cells);
    std::vector<double> initial(Maze::cells); initial[m.start]=1.;
    const auto trans=m.transitions();
    auto score=[&](const std::vector<int>& a){dp.build(initial,a,trans);return dp.score();};
    const auto a=m.geometric({0,1,2,3},1.0/(1.-m.forget));
    std::vector<int> pos;
    for(int i=0;i<6;++i)pos.push_back(32*i+rng()%27);
    auto b=a,c=a;
    const auto start=std::chrono::steady_clock::now();
    targeted_quad(m,b,pos);
    const double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    for(int k:pos){
        auto z=c;
        double hi=score(z);
        for(int n=0;n<256;++n){
            for(int j=0;j<4;++j) z[k+j]=(n>>(2*j))&3;
            hi=std::max(hi,score(z));
        }
        std::copy_n(b.begin()+k,4,c.begin()+k);
        if(std::abs(hi-score(c))>1e-8)return 2;
    }
    if(b!=c || score(b)+1e-8<score(a))return 3;
    std::cout<<elapsed<<'\n';
}
