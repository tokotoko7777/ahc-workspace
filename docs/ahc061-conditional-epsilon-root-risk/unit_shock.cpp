#define AHC061_DIFFERENTIAL
#include "candidate.cpp"
#include <random>
using namespace std;
int main(){
    Problem p;if(!p.init())return 3;
    auto b=p.compact(p.s);
    mt19937 r(614678u);
    int hits=0,fx=0,ordinary=0;
    for(int i=0;i<220;++i){
        auto masks=std::array<Problem::Mask,8>();
        for(int q=0;q<p.M;++q)masks[q]=p.legal(b,q);
        std::array<int,8> base{};
        for(int q=0;q<p.M;++q)base[q]=p.select(masks[q],r()%p.pop(masks[q]));
        for(int mid=0;mid<10;++mid){
            const int a=p.select(masks[0],r()%p.pop(masks[0]));
            std::array<Problem::Prob,8> pr{};
            std::array<int,8> skip{};
            for(int j=1;j<p.M;++j){
                const auto others=masks[j]&~p.bit(a);
                if(masks[j]&p.bit(a)){
                    pr[j][a]=others?((r()%999)+1)*.001:1;
                    skip[j]=others?p.select(others,0):a;
                }else skip[j]=p.select(masks[j],0);
            }
            const auto v=p.counterfactual(b,a,pr);
            double mean=0;
            const int high=*max_element(b.score.begin()+1,b.score.begin()+p.M);
            double ww=0., ratio=double(b.score[0])/high;
            std::array<double,8> w{};
            for(int j=1;j<p.M;++j)ww+=(w[j]=exp(max(-32.,(double(b.score[j])/high-1.)*7.5)));
            const auto stay=b.piece[0];
            const double const_gain=b.level[stay]<p.U?p.V[stay]:0;
            for(int mask=0;mask<(1<<(p.M-1));++mask){
                double weight=1;
                std::array<int,8> moves{};
                for(int j=1;j<p.M;++j){
                    const bool target=mask>>(j-1)&1;
                    weight*=target?pr[j][a]:1-pr[j][a];
                    moves[j]=target?a:skip[j];
                }
                if(!weight)continue;
                auto v0=b,v1=b;
                moves[0]=stay;p.evolve(v0,moves);
                moves[0]=a;p.evolve(v1,moves);
                double delta=v1.score[0]-v0.score[0]+const_gain;
                for(int j=1;j<p.M;++j)delta-=ratio*w[j]/ww*(v1.score[j]-v0.score[j]);
                const double predicted=p.root_sample(v,moves,a);
                assert(abs(predicted-delta)<1e-6);
                mean+=weight*delta;
                ++hits;
            }
            assert(abs(mean-v.mean)<1e-6);
            fx+=abs(v.mean-v.none)>1e-6;
            ++ordinary;
        }
        p.evolve(b,base);
    }
    cout<<"actions "<<ordinary<<" outcomes "<<hits<<" distinct shock means "<<fx<<'\n';
}
