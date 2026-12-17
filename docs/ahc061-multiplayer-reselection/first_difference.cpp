#define AHC061_DIFFERENTIAL
#include "inspect.inc"
#include <iomanip>
using namespace std;
struct Variance{
    int n=0;double sum=0,sq=0;
    void add(double x){++n;sum+=x;sq+=x*x;}
    double average()const{return sum/n;}
    double variance()const{return max(0.,(sq-sum*sum/n)/(n-1));}
};
int main(){
    Problem p;
    if(!p.init())return 3;
    int turn,want,kind;
    assert(cin>>turn>>want>>kind);
    p.mode=6;p.eps_mode=0;p.rival_mode=0;
    array<int,8> move{};
    for(int t=0;t<turn;t++){
        for(int j=0;j<p.M;j++)p.choices[j]=p.allowed(p.s,j);
        for(int j=1;j<p.M;j++)p.forecast(j);
        for(int j=0;j<p.M;j++){assert(cin>>move[j]);if(j)p.observe(j,move[j]);}
        p.s=p.simulate(p.s,move);
    }
    for(int j=0;j<p.M;j++)assert(cin>>move[j]);
    const auto deadline=chrono::steady_clock::time_point::max();
    int a=p.choose(turn,deadline);
    auto oldpool=p.pool;
    assert(a==move[0]);
    p.rival_mode=kind&1;p.eps_mode=!!(kind&2);
    int b=p.choose(turn,deadline);
    auto newpool=p.pool;
    assert(b==want&&a!=b);
    auto board=p.compact(p.s);
    auto alt=move;alt[0]=b;
    const int lead=p.lead(board.score);
    const double scale=board.score[0]+board.score[lead];
    const auto before=p.land(p.simulate(p.s,move));
    const auto after=p.land(p.simulate(p.s,alt));
    const double realized=scale*(p.utility(after,p.lead(after))-p.utility(before,p.lead(before)));
    array<Problem::Prob,8> probs;
    for(int j=1;j<p.M;j++)probs[j]=p.forecast(j);
    const auto eold=p.counterfactual(board,b,probs).mean-p.counterfactual(board,a,probs).mean;
    p.rival_mode=1;
    const auto r=p.root_value(board,probs,turn);
    const double enew=r.mean[b]-r.mean[a];
    Variance shared,independent;
    for(int i=0;i<24;i++){
        p.algorithm_seed=0xCA74321u+i*2654435761u;
        const auto x=p.root_value(board,probs,turn);
        p.algorithm_seed^=0xC48CE327u;
        const auto y=p.root_value(board,probs,turn);
        shared.add(x.mean[b]-x.mean[a]);shared.add(y.mean[b]-y.mean[a]);
        independent.add(x.mean[b]-y.mean[a]);independent.add(y.mean[b]-x.mean[a]);
    }
    assert(abs(shared.sum-independent.sum)<1e-7);
    int phase=0;
    while(phase<3&&oldpool[phase]==newpool[phase])++phase;
    cout<<setprecision(13)<<p.M<<' '<<p.U<<' '<<turn<<' '<<a<<' '<<b<<' '<<phase<<' '<<eold<<' '<<enew<<' '<<realized<<' '<<shared.average()<<' '<<shared.variance()<<' '<<independent.variance()<<' '<<p.lead(before)<<' '<<p.lead(after)<<'\n';
}
