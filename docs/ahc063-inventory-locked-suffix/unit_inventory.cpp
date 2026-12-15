// Construct a color swap with the same inventory and replay the actual suffix.
#define AHC063_TEST
#include "candidate.cpp"
int main(){
    Problem p{};
    p.n=8;p.m=9;p.c=3;
    for(int i=0;i<64;++i)
        p.adj[i]={i>=8?i-8:-1,i<56?i+8:-1,i%8?i-1:-1,i%8<7?i+1:-1};
    p.goal={1,1,1,1,1,2,3,1,2};
    p.initial.body={32,24,16,8,0};p.initial.colors={1,1,1,1,1};
    p.initial.food[33]=3;p.initial.food[41]=2;p.initial.food[42]=1;p.initial.food[36]=2;
    const std::string old="RDRRRU";
    Problem::CompactSearch f(p,20006,old);
    auto plan=f.timeline(old);
    for(int i=5;i<p.m;++i)assert(plan.meal[i].s.k==i);
    RNG rng{76365};
    assert(f.window_reorder(plan,5,7,rng,Clock::now()+std::chrono::milliseconds(900),24));
    assert(f.incumbent==8);
    // Compare both independent deque and ring-body simulation on same splice.
    auto slow=p.initial;
    auto fast=f.root();
    for(char c:f.best){
        int d=c=='U'?0:c=='D'?1:c=='L'?2:3;
        assert(p.apply(slow,d)&&f.apply(fast,d));
    }
    assert(p.score(slow,f.best.size())==f.incumbent && f.cost(fast)==f.incumbent);
    for(int i=0;i<64;++i)assert(slow.food[i]==fast.food[i]);
    for(int i=0;i<fast.k;++i){assert(slow.body[i]==fast.at(i));assert(slow.colors[i]==fast.col[i]);}
    assert(slow.colors==p.goal && f.replay_kept>0);
    std::cout<<"Exact same-bag repair: RDRRRU, cost 20006 -> "<<f.best<<", cost "<<f.incumbent<<"\n";
}

