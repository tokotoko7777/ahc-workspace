#define AHC061_DIFFERENTIAL
#include "v1.cpp"
#include <iomanip>
using namespace std;
// Ex-post, same public observations and action; never passed to a solver.
int main(){
    Problem p;
    if(!p.init())return 3;
    struct Stats{
        long long n=0,swaps=0,self=0;
        double mae[2]{},mse[2]{},brier=0,pred=0,nll=0;
    } x;
    for(int t=0;t<p.T;t++){
        for(int j=0;j<p.M;j++)p.choices[j]=p.allowed(p.s,j);
        array<Problem::Prob,8> probs;
        for(int j=1;j<p.M;j++)probs[j]=p.forecast(j);
        const auto b=p.compact(p.s);
        const auto rr=p.root_value(b,probs,t);
        const int prev=p.lead(b.score);
        const double scale=b.score[0]+b.score[prev];
        array<int,8> move{};
        for(int j=0;j<p.M;j++)assert(cin>>move[j]);
        const int a=move[0],stay=b.piece[0];
        auto placebo=move;placebo[0]=stay;
        auto real=p.simulate(p.s,move);
        const auto sa=p.land(real);
        const auto sb=p.land(p.simulate(p.s,placebo));
        const int next=p.lead(sa),staylead=p.lead(sb);
        const auto delta=scale*(p.utility(sa,next)-p.utility(sb,staylead));
        const double prediction[2]={p.counterfactual(b,a,probs).mean-p.counterfactual(b,stay,probs).mean,rr.mean[a]-rr.mean[stay]};
        for(int i=0;i<2;i++){
            const double err=delta-prediction[i];
            x.mae[i]+=abs(err);x.mse[i]+=err*err;
        }
        const bool changed=prev!=next;
        x.n++;x.swaps+=changed;x.self+=next!=staylead;
        x.pred+=rr.switch_chance[a];
        x.brier+=pow(rr.switch_chance[a]-changed,2);
        for(int j=1;j<p.M;j++){
            x.nll-=log(probs[j][move[j]]);
            p.observe(j,move[j]);
        }
        p.s=real;
    }
    auto sa=p.land(p.s);
    cout<<setprecision(13)<<p.M<<' '<<p.U<<' '<<x.n<<' '<<x.swaps<<' '<<x.self<<' '<<x.pred<<' '<<x.brier<<' '<<x.mae[0]<<' '<<x.mae[1]<<' '<<x.mse[0]<<' '<<x.mse[1]<<' '<<x.nll<<' '<<sa[0]<<' '<<sa[p.lead(sa)]<<'\n';
}
