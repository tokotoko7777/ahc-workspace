#define AHC061_DIFFERENTIAL
#include "frontier-probe.cpp"
#include <iomanip>
int main(){
    auto out=std::ref(std::cout);
    std::cout<<std::setprecision(17);
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Problem p;
    if(!p.init())return 1;
    p.mode=-9;
    const auto sec=std::chrono::steady_clock::time_point::max();
    for(int t=0;t<p.T;++t){
        p.choose(t,sec);
        if((t==4||t==12||t==22||t==38||t==62||t==82)&&p.observed_order.size()>=10){
            const auto b=p.compact(p.s);
            const int h=std::min(p.T-t,19),h0=std::min(p.T-t,9);
            const auto scale=b.score[0]+b.score[p.lead(b.score)];
            for(int arm=0;arm<2;++arm){
                Problem::RNG rng{197512143u+uint32_t(t)*78619211u+uint32_t(arm)*0xcc9e2d51u};
                for(int rep=0;rep<32;++rep){
                    const auto c=p.scenario(rng,h);
                    std::array<int,8> actions{};
                    for(int j=1;j<p.M;++j)actions[j]=p.opponent(b,j,c.type[j],c.frame[0].r1[j],c.frame[0].r2[j],c.noise[j]).move;
                    const auto first=actions;
                    std::array<std::array<Problem::RivalFrame,8>,20> frames{};
                    for(int z=0;z<int(p.observed_order.size());++z){
                        const int a=p.observed_order[z].second;
                        Problem::Compact state=b;
                        actions=first;actions[0]=a;
                        p.evolve(state,actions);
                        double quick=p.compact_value(state,scale),integral9=quick,integral19=quick;
                        for(int d=1;d<h;++d){
                            std::array<Problem::Greedy,8> foe{};
                            for(int j=1;j<p.M;++j){
                                foe[j]=p.share_rival(state,j,c.type[j],c.frame[d].r1[j],c.frame[d].r2[j],c.noise[j],frames[d][j],1);
                                actions[j]=foe[j].move;
                            }
                            actions[0]=p.own(state,foe,t+d,2);
                            p.evolve(state,actions);
                            if(d==h0/2)integral9=p.compact_value(state,scale);
                            if(d+1==h0)quick=p.compact_value(state,scale);
                            if(d==h/2)integral19=p.compact_value(state,scale);
                        }
                        const double y0=.82*quick+.18*integral9;
                        const double y1=.82*p.compact_value(state,scale)+.18*integral19;
                        const int enemy=b.owner[a];
                        assert(enemy<p.M||enemy==8);
                        const int enemy_score=enemy<p.M?b.score[enemy]:0;
                        out.get()<<t<<','<<arm<<','<<rep<<','<<z<<','<<a<<','<<p.type(p.s,0,a)<<','<<p.V[a]<<','<<int(b.level[a])<<','
                           <<int(b.owner[a])<<','<<enemy_score<<','<<b.score[0]<<','<<b.score[p.lead(b.score)]<<','<<
                              p.observed_order[z].first<<','<<y0<<','<<y1<<"\n";
                    }
                }
            }
        }
        std::array<int,8> req{};
        for(int j=0;j<p.M;++j){
            std::cin>>req[j];assert(std::cin&&std::binary_search(p.choices[j].begin(),p.choices[j].end(),req[j]));
        }
        for(int j=1;j<p.M;++j)p.observe(j,req[j]);
        p.s=p.simulate(p.s,req);
    }
    int last;assert(!(std::cin>>last));
    std::cerr<<"Raw score = "<<p.exact_value(p.s)<<"\n";
}
