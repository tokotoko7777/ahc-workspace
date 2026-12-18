#define AHC061_DIFFERENTIAL
#include "portfolio-probe-source.cpp"
#include <iomanip>
struct Trial {
    int immediate=0,first=0; const Problem::GroundPlan* plan=nullptr;
};
struct Outcome{
    double near=0,far=0; int followed=0,ended=0;
};
Outcome field(Problem& p,const Problem::Compact& init,int t,Trial trial,const Problem::Scenario& c,
              std::array<int,8> first,double scale){
    constexpr int h=20,start=8;
    auto b=init;auto moves=first;moves[0]=trial.first;
    p.evolve(b,moves);
    Outcome out;
    bool planning=trial.plan!=nullptr;
    double near_mid=0,far_mid=0;
    for(int d=1;d<h;++d){
        std::array<Problem::Greedy,8> fo{};
        for(int j=1;j<p.M;++j){
            fo[j]=p.opponent(b,j,c.type[j],c.frame[d].r1[j],c.frame[d].r2[j],c.noise[j]);moves[j]=fo[j].move;
        }
        int chosen=-1;
        if(planning&&d<=4){
            chosen=p.follow_ground(b,*trial.plan,fo);
            if(chosen<0){planning=false;out.ended=1;}
            else ++out.followed;
        }
        moves[0]=chosen<0?p.own(b,fo,t+d,2):chosen;
        assert(Problem::legal(b,0)&Problem::bit(moves[0]));
        p.evolve(b,moves);
        if(d==start/2)near_mid=p.compact_value(b,scale);
        if(d==h/2)far_mid=p.compact_value(b,scale);
        if(d+1==start)out.near=.82*p.compact_value(b,scale)+.18*near_mid;
    }
    out.far=.82*p.compact_value(b,scale)+.18*far_mid;
    return out;
}
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);std::cout<<std::setprecision(17);
    Problem p;if(!p.init())return 1;
    p.paths=52;p.depth_cap=8;p.shortlist=8;
    const auto forever=std::chrono::steady_clock::time_point::max();
    for(int t=0;t<p.T;++t){
        p.mode=-9;p.choose(t,forever);
        if(p.M>=3&&(t==4||t==10||t==18||t==26||t==31)){
            const auto initial=p.compact(p.s);
            std::array<Problem::Prob,8> pr{};
            for(int i=1;i<p.M;++i)pr[i]=p.forecast(i);
            auto plan=p.plan_ground(initial,p.probe_ranked,pr,1);
            auto bare=p.plan_ground(initial,p.probe_ranked,pr,0);
            bool use=plan.move>=0&&plan.paid>=2&&plan.shared_gates>0;
            bool use_bare=bare.move>=0&&bare.paid>=2&&bare.shared_gates>0;
            // All possible triggers are kept, even a rare multi-front witness.
            if(use||use_bare){
                p.mode=6;
                p.portfolio_probe_extra=0;
                int baseline=p.ledger(p.probe_ranked,pr,t,forever);
                p.portfolio_probe_extra=36;
                int added=p.ledger(p.probe_ranked,pr,t,forever);
                const double scale=initial.score[0]+initial.score[p.lead(initial.score)];
                for(int group=0;group<2;++group){
                    Problem::RNG r{79495319u+unsigned(t)*7630279u+unsigned(group)*0xb4ce589du};
                    for(int i=0;i<32;++i){
                        const auto c=p.scenario(r,20);
                        std::array<int,8> first{};
                        for(int j=1;j<p.M;++j)first[j]=p.opponent(initial,j,c.type[j],c.frame[0].r1[j],c.frame[0].r2[j],c.noise[j]).move;
                        const auto old=field(p,initial,t,{0,baseline,nullptr},c,first,scale);
                        auto evaluate=[&](const Problem::GroundPlan& x,int tag){
                            const int a=x.move;
                            std::array<Outcome,4> y{old,added==baseline?old:field(p,initial,t,{0,added,nullptr},c,first,scale),
                                a==baseline?old:a==added?field(p,initial,t,{0,added,nullptr},c,first,scale):field(p,initial,t,{0,a,nullptr},c,first,scale),
                                field(p,initial,t,{0,a,&x},c,first,scale)};
                            std::cout<<t<<','<<tag<<','<<group<<','<<i<<','<<baseline<<','<<added<<','<<a<<','<<x.rank<<','<<x.safe<<','
                              <<x.estimate<<','<<x.old_estimate<<','<<x.spent<<','<<x.paid<<','<<x.shared_gates<<','<<x.opportunities<<','<<x.max_rival_count;
                            for(const auto v:y)std::cout<<','<<v.near<<','<<v.far<<','<<v.followed<<','<<v.ended;
                            std::cout<<"\n";
                        };
                        if(use)evaluate(plan,1);
                        if(use_bare)evaluate(bare,0);
                    }
                }
            }
        }
        std::array<int,8> moves{};
        for(int j=0;j<p.M;++j){
            std::cin>>moves[j];assert(std::cin&&std::binary_search(p.choices[j].begin(),p.choices[j].end(),moves[j]));
        }
        for(int j=1;j<p.M;++j)p.observe(j,moves[j]);
        p.s=p.simulate(p.s,moves);
    }
    int junk;assert(!(std::cin>>junk));
    std::cerr<<"Raw score = "<<p.exact_value(p.s)<<"\n";
}
