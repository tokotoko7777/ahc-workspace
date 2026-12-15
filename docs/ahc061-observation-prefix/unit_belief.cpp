#define AHC061_DIFFERENTIAL
#include "candidate.cpp"
#include <random>

int main(){
    std::mt19937 rnd(61192067);
    long long frames=0,predictions=0,aliases=0,policies=0,probabilities=0;
    for(int j=0;j<2700;++j){
        Problem p; p.N=10;p.M=2+rnd()%7;p.T=100;p.U=1+rnd()%5;p.s.owner.fill(-1);
        for(int v=0;v<100;++v){
            p.V[v]=10+rnd()%66;
            for(auto [x,y]:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){
                int i=v/10+x,k=v%10+y;if(i>=0&&i<10&&k>=0&&k<10)p.adjacent[v].push_back(i*10+k);
            }
            int owner=int(rnd()%(p.M+3))-3;
            if(owner>=0){p.s.owner[v]=owner;p.s.level[v]=1+rnd()%p.U;}
        }
        std::array<int,100> spots;std::iota(spots.begin(),spots.end(),0);
        std::shuffle(spots.begin(),spots.end(),rnd);
        for(int a=0;a<p.M;++a){
            p.s.piece[a]=spots[a];p.s.owner[spots[a]]=a;p.s.level[spots[a]]=1+rnd()%p.U;
            for(double& w:p.weights[a])w=1+rnd()%195;
            double mass=std::accumulate(p.weights[a].begin(),p.weights[a].end(),0.);
            for(double& w:p.weights[a])w/=mass;
        }
        for(auto& m:p.param)for(int i=0;i<5;++i)
            m[i]=i==4?.1+.4*(rnd()%24)/24.:.3+.7*(rnd()%19)/19.;
        for(auto& z:p.mutable_param)z=p.param;
        p.prepare_groups();
        const auto b=p.compact(p.s);
        std::array<Problem::Advice,8> viewA{},viewB{};
        for(int a=1;a<p.M;++a){
            const auto f=p.show(b,a);
            const auto kinds=p.support(a);
            Problem::Belief base;base.weight=kinds.weight;
            auto d=p.policy_frame(f,kinds,base);
            ++frames;
            auto fav=p.allowed(p.s,a);
            for(int gen=0;gen<4;++gen){
                auto q=rnd()%p.profiles;
                double u=(rnd()%100000)/100000.,v=(rnd()%100000)/100000.;
                auto x=p.simulate_hidden(f,q,u,v),y=p.opponent(b,a,q,u,v);
                assert(x.mask==y.mask&&x.legal_mask==y.legal_mask&&x.move==y.move
                       &&x.random==y.random&&x.chosen==y.chosen);
                ++predictions;
            }
            double sum=0;
            for(int c:fav){
                double explicit_value=0;
                for(int q=0;q<kinds.count;++q){
                    auto g=p.opponent(b,a,kinds.model[q],.1,.2);
                    explicit_value+=base.weight[q]*(g.random+((g.mask&Problem::bit(c))?g.chosen:0));
                }
                int k=p.type(p.s,a,c);
                double pred=d.advice.noise+((d.advice.top&Problem::bit(c))?d.advice.greedy[k]:0);
                assert(std::abs(pred-explicit_value)<1e-12);
                sum+=pred;++probabilities;
            }
            assert(std::abs(sum-1)<1e-12);
            Problem::PrefixCache cache;
            auto q1=base,q2=base,q3=base;
            int observed=fav[rnd()%fav.size()];
            p.observe_prefix(q1,kinds,f,d,observed,cache);
            p.observe_prefix(q2,kinds,f,d,observed,cache);
            double total=0;
            for(int q=0;q<kinds.count;++q){
                auto g=p.opponent(b,a,kinds.model[q],.1,.2);
                double like=g.random+((g.mask&Problem::bit(observed))?g.chosen:0);
                if constexpr(PREFIX_TEMP==1)like=std::sqrt(like);
                if constexpr(PREFIX_TEMP==2)like=std::max(like,.40/f.legal_count);
                total+=q3.weight[q]*=like;
            }
            double smooth=PREFIX_STRENGTH/1000.;
            for(int q=0;q<kinds.count;++q){
                q3.weight[q]=(1-smooth)*q3.weight[q]/total+smooth*base.weight[q];
                assert(std::abs(q1.weight[q]-q3.weight[q])<1e-12&&q1.weight[q]==q2.weight[q]);
            }
            if constexpr(ALIASES)assert(cache.hits==1&&q1.token==q2.token);
            aliases+=cache.hits;
            // Distinct hypothetical hidden particles can give the same visible
            // requested move, e.g. on the uniform branch. No part of the
            // information state stores the sampled particle index.
            const auto h1=p.simulate_hidden(f,0,0,.42),h2=p.simulate_hidden(f,29,0,.42);
            assert(h1.move==h2.move);
            q1=base;q2=base;
            p.observe_prefix(q1,kinds,f,d,h1.move,cache);
            p.observe_prefix(q2,kinds,f,d,h2.move,cache);
            viewA[a]=p.policy_frame(f,kinds,q1).advice;
            viewB[a]=p.policy_frame(f,kinds,q2).advice;
        }
        const int turn=rnd()%100;
        assert(p.visible(b,viewA,turn)==p.visible(b,viewB,turn));
        ++policies;
    }
    std::cout<<"frames="<<frames<<" hidden_move_equivalence="<<predictions
      <<" checked_marginal_cells="<<probabilities<<" cache_hits="<<aliases
      <<" equivalent_observation_policies="<<policies<<'\n';
}
