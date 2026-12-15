#define AHC061_DIFFERENTIAL
#include "solver.cpp"
#include <random>

int main(){
    using Mask=Problem::Mask;
    std::mt19937 rng(61006071);
    long long states=0,legals=0,ties=0,collisions=0,movement=0,escapes=0;
    for(int z=0;z<1000;++z){
        Problem p;p.N=10;p.M=2+rng()%7;p.T=100;p.U=1+rng()%5;
        for(int i=0;i<100;++i){
            if(i>=10)p.adjacent[i].push_back(i-10);
            if(i<90)p.adjacent[i].push_back(i+10);
            if(i%10)p.adjacent[i].push_back(i-1);
            if(i%10<9)p.adjacent[i].push_back(i+1);
            p.V[i]=1+rng()%30;
            Mask a=0;
            for(int j:p.adjacent[i])a|=Problem::bit(j);
            assert(a==(Problem::grow(Problem::bit(i))&Problem::all));
        }
        p.prepare_groups();
        for(auto& w:p.param){
            for(int k=0;k<4;++k)w[k]=.3+.1*(rng()%8);
            w[4]=.1+.05*(rng()%8);
        }
        State start;
        for(int i=0;i<100;++i)start.owner[i]=rng()%(p.M+1)-1,
            start.level[i]=start.owner[i]<0?0:1+rng()%p.U;
        Mask occupied=0;
        for(int i=0;i<p.M;++i){
            int j;do j=rng()%100;while(occupied&Problem::bit(j));
            start.piece[i]=j;start.owner[j]=i;start.level[j]=1+rng()%p.U;
            occupied|=Problem::bit(j);
        }
        auto b=p.compact(start);
        for(int t=0;t<100;++t){
            std::array<int,8> actions{};
            for(int i=0;i<p.M;++i){
                auto valid=p.allowed(start,i);
                Mask mask=0;
                for(int a:valid)mask|=Problem::bit(a);
                assert(mask==Problem::legal(b,i));
                const int c=rng()%p.profiles;
                const double r1=(rng()+.5)/4294967296.,r2=(rng()+.5)/4294967296.;
                const auto fast=p.opponent(b,i,c,r1,r2);
                std::vector<int> best;
                double v=-1;
                for(int x:valid){
                    const int type=p.type(start,i,x);
                    const double value=type==4?0.:p.V[x]*p.param[c][type];
                    if(value>v)v=value,best.clear();
                    if(value==v)best.push_back(x);
                }
                Mask gm=0;
                for(int j:best)gm|=Problem::bit(j);
                assert(gm==fast.mask&&fast.legal_mask==mask);
                if(best.size()>1)++ties;
                const auto& l=r1<p.param[c][4]?valid:best;
                assert(fast.move==l[int(r2*l.size())]);
                actions[i]=rng()%2?fast.move:valid[rng()%valid.size()];
                ++legals;
            }
            auto full=p.simulate(start,actions);
            p.evolve(b,actions);
            auto copy=p.compact(full);
            assert(b.mine==copy.mine&&b.occupied==copy.occupied&&b.unclaimed==copy.unclaimed&&b.one==copy.one&&b.full==copy.full&&b.piece==copy.piece&&
                   b.level==copy.level&&b.owner==copy.owner&&b.score==p.land(full));
            for(int i=0;i<p.M;++i){
                if(start.piece[i]!=full.piece[i])++movement;
                if((Problem::connected(b,i)&b.mine[i])!=b.mine[i])++escapes;
                for(int j=0;j<i;++j)if(actions[i]==actions[j])++collisions;
            }
            start=full;++states;
        }
    }
    std::cout<<"state_transitions="<<states<<" legal_checks="<<legals<<" greedy_ties="<<ties
             <<" pair_collisions="<<collisions<<" piece_relocations="<<movement<<" disconnected="<<escapes<<'\n';
}
