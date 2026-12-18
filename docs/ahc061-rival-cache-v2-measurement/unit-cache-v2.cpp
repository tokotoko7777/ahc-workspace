#define AHC061_DIFFERENTIAL
#include "rival-cache-v2.cpp"
#include <random>
#include <iomanip>
bool identical(const Problem::Greedy& x,const Problem::Greedy& y){
    return x.mask==y.mask&&x.legal_mask==y.legal_mask&&x.random==y.random&&x.chosen==y.chosen&&x.move==y.move;
}
Problem::Greedy general(const Problem& p,const State& s,int j,int m,double x,double y,double e){
    const auto choices=p.allowed(s,j);
    std::vector<int> gs;
    const auto& w=p.profile(j,m);
    double best=-1;
    Problem::Mask l=0,b=0;
    for(int a:choices){
        const int k=p.type(s,j,a);
        const double q=k<4?p.V[a]*w[k]:0.;
        if(q>best)best=q,gs.clear();
        if(q==best)gs.push_back(a);
        l|=p.bit(a);
    }
    for(int a:gs)b|=p.bit(a);
    const auto& cand=x<e?choices:gs;
    return {b,l,w[4]/choices.size(),(1-w[4])/gs.size(),cand[int(y*cand.size())]};
}
int main(){
    std::mt19937 rng(8319831);
    std::uint64_t audited=0,shape_reused=0,value_reused=0,plausible_cross_depth=0,value_misses=0,split_outside=0,partial=0;
    for(int h=0;h<160;++h) {
        Problem p;p.N=10;p.M=3+h%6;p.U=1+h%5;p.T=100;p.s.owner.fill(-1);
        for(int a=0;a<100;++a){
            const int row=a/10,col=a%10;
            p.V[a]=900+(rng()%17)*9;
            if(row)p.adjacent[a].push_back(a-10);if(row<9)p.adjacent[a].push_back(a+10);
            if(col)p.adjacent[a].push_back(a-1);if(col<9)p.adjacent[a].push_back(a+1);
        }
        for(int i=0;i<p.M;++i){
            int a=rng()%100;while(p.s.owner[a]>=0)a=(a+1)%100;
            p.s.owner[a]=i;p.s.level[a]=1;p.s.piece[i]=a;
            for(auto& w:p.mutable_param[i]){
                for(int j=0;j<4;++j)w[j]=.30+.05*(rng()%15);
                w[4]=.10+.01*(rng()%41);
            }
        }
        p.prepare_groups();
        for(int t=0;t<46;++t){
            std::array<int,8> first,m;
            for(int k=1;k<p.M;++k){
                auto l=p.allowed(p.s,k);first[k]=l[rng()%l.size()];m[k]=rng()%Problem::profiles;
            }
            auto ours=p.allowed(p.s,0);
            const auto start=p.s;
            std::array<double,8> rx{},ry{},eps{};
            for(int k=1;k<p.M;++k){
                rx[k]=double(rng()%1000)/1000.;
                ry[k]=double(rng()%1000)/1000.;
                eps[k]=.10+.01*(rng()%41);
            }
            std::array<Problem::RivalFrame,8> saved{};
            const auto bg=p.rival_asks,bc=p.rival_avoided_bfs,bt=p.rival_avoided_trace;
            for(int q=0;q<10;++q){
                first[0]=ours[rng()%ours.size()];
                State s=p.simulate(start,first);
                int phase=1;
                // Introduce ability-to-cross and category-only mutations; no
                // occupant may remain on disowned or zero-level ground.
                if(q==8){
                    int a=rng()%100;
                    if(std::find(s.piece.begin(),s.piece.begin()+p.M,a)==s.piece.begin()+p.M&&s.owner[a]>=0&&p.U>1)
                        s.level[a]=s.level[a]==1?2:1;
                }else if(q==9){
                    phase=2;
                    for(int k=1;k<p.M;++k){m[k]=rng()%Problem::profiles;ry[k]=double(rng()%1000)/1000.;}
                }
                auto b=p.compact(s);
                for(int k=1;k<p.M;++k){
                    const auto& ref=saved[k];
                    const bool shape=ref.epoch==phase&&p.conn_saved(b,k,ref.conn);
                    if(shape){
                        assert(ref.conn==p.uncached(b,k));
                        split_outside+=ref.conn!=b.mine[k];
                    }
                    const auto leaf=p.legal(b,k);
                    const auto mk=p.see_rival(b,k,leaf);
                    value_misses+=shape&&leaf==ref.key.valid&&!(mk==ref.key);
                    const auto x=p.share_rival(b,k,m[k],rx[k],ry[k],eps[k],saved[k],phase);
                    const auto y=general(p,s,k,m[k],rx[k],ry[k],eps[k]);
                    assert(identical(x,y));++audited;
                    partial+=b.mine[k]!=p.uncached(b,k);
                }
                if(q==0)p.s=s;
            }
            plausible_cross_depth+=p.rival_asks-bg;
            shape_reused+=p.rival_avoided_bfs-bc;
            value_reused+=p.rival_avoided_trace-bt;
        }
    }
    assert(audited==plausible_cross_depth&&audited>100000&&shape_reused>10000&&value_reused>10000&&value_misses>1000&&split_outside>0&&partial>0);
    std::cout<<"synthetic expected exact "<<audited<<" conn_same "<<shape_reused<<" action_same "<<value_reused
             <<" legal_same_but_category_changes "<<value_misses<<" cached_even_with_disconnected_islands "<<split_outside<<" disconnected "<<partial<<"\n";
}
