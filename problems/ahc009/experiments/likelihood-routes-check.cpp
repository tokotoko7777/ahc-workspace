#define AHC_LIKELIHOOD_ROUTES
#define main solver_main
#include "likelihood-routes.cpp"
#undef main
int main() {
    for(double p:{.1,.23,.36,.5}) for(double fee:{5.,12.}) {
        constexpr int K=LikelihoodRuns::K;
        const LikelihoodRuns x(p,fee);
        std::array<std::array<long double,K+2>,K+1> mass{},tail{};
        for(int k=0;k<=K;++k) {
            long double choose=1.;
            for(int j=0;j<=k;++j) {
                mass[k][j]=choose*std::pow(1.L-p,j)*std::pow((long double)p,k-j);
                if(std::abs(mass[k][j]-x.bin[k][j])>1e-13L) return 1;
                choose=choose*(k-j)/(j+1);
            }
            for(int j=k;j>=0;--j) {
                tail[k][j]=tail[k][j+1]+mass[k][j];
                if(std::abs(tail[k][j]-x.tail[k][j])>1e-13L) return 2;
            }
        }
        for(int wall=0;wall<2;++wall)for(int j=1;j<Maze::side;++j) {
            long double best=1e100L;
            for(int k=j;k<=K;++k)
                best=std::min(best,k-fee*std::log(wall?tail[k][j]:mass[k][j]));
            const auto c=x.choice[wall][j];
            if(c.count<j||c.count>K||std::abs(c.cost-best)>1e-10L)return 3;
        }
    }
    Maze m; if(!m.read())return 4;
    for(double fee:{5.,12.}){
        auto a=likelihood_route(m,fee);
        if(a.size()!=Maze::turns || std::any_of(a.begin(),a.end(),[](int v){return v<0||v>3;}))return 5;
    }
}
