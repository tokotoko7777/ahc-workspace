#define AHC061_DIFFERENTIAL
#include "candidate.cpp"
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Problem p;if(!p.init())return 1;
    std::array<int,3> count{};
    std::array<double,3> loss{},brier{},win{};
    for(int t=0;t<p.T;++t){
        std::array<int,8> moves;
        for(int a=0;a<p.M;++a)if(!(std::cin>>moves[a]))return 2;
        int k=t<25?0:t<60?1:2;
        for(int a=1;a<p.M;++a){
            p.choices[a]=p.allowed(p.s,a);
            const auto pr=p.forecast(a);
            const int y=moves[a];
            assert(pr[y]>0);
            loss[k]-=std::log(pr[y]);
            win[k]+=std::distance(pr.begin(),std::max_element(pr.begin(),pr.end()))==y;
            ++count[k];
            double s=0;
            for(int q:p.choices[a])s+=pr[q]*pr[q];
            brier[k]+=s+1-2*pr[y];
            p.observe(a,y);
        }
        p.s=p.simulate(p.s,moves);
    }
    for(int i=0;i<3;++i)std::cout<<count[i]<<' '<<loss[i]<<' '<<brier[i]<<' '<<win[i]<<'\n';
}
