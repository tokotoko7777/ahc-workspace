#define AHC032_TEST
#define AHC032_FRONTIER_TEST
#include "frontier.cpp"

using namespace frontier;

int main(){
    mt19937 rng(3203163);
    uint64_t exact=0,exhaustive=0,real=0,cases=0,ties=0,dp_tests=0,grid_calls=0;
    for(int sample=0;sample<20;++sample){
        P p;
        for(auto& a:p.stamps)for(auto& b:a)b=rng()%MODULO;
        if(sample%4==0)for(int j=1;j<10;++j)p.stamps[j]=p.stamps[0];
        p.prepare();
        Sorted order(p);
        Value v=estimate(p,order);
        assert(v[LAST][K]==0);
        for(int i=0;i<LAST;++i)for(int j=0;j<K;++j)assert(v[i][j]<=v[i][j+1]),++dp_tests;
        assert(frontier::expected(1,20)>0.952&&frontier::expected(1,20)<0.953);
        assert(frontier::expected(3,1)==1.5L);
        assert(frontier::expected(9,1)==4.5L);
        for(int k=0;k<72;++k){
            const int pos=k%6==0?48:k%6==1?6:rng()%LAST;
            vector<State> s(1+rng()%7);
            for(auto& a:s){
                a.position=pos;
                const int cap=(pos?p.placements[pos-1].cumulative_limit:0);
                a.operations=rng()%(cap+1);
                a.finalized_score=(rng()%10000000)*1LL;
                for(auto& z:a.board)z=rng()%MODULO;
                if(k%3==0)a.board[9*p.placements[pos].row+p.placements[pos].column]=(k%2)?MODULO-1:0;
            }
            if(k%4==0&&s.size()>1)s.back()=s.front(),++ties;
            const int width=1+rng()%80;
            for(const Value* forecast:array<const Value*,2>{nullptr,&v}){
                vector<Candidate> brute;
                const Stage g(p.placements[pos]);
                for(int i=0;i<int(s.size());++i){
                    const int hard=forecast?K:p.placements[pos].cumulative_limit;
                    for(Action a=0;a<p.combinations.size();++a){
                        const auto& c=p.combinations[a];
                        if(c.count>p.placements[pos].max_actions||s[i].operations+c.count>hard)continue;
                        long long rank;
                        if(!forecast)rank=p.evaluate_action(s[i],a);
                        else{
                            long long gain=0;
                            for(int y=0;y<rows(p.placements[pos]);++y)
                                for(int x=0;x<cols(p.placements[pos]);++x)
                                    gain+=(s[i].board[(g.r+y)*9+g.c+x]+c.add[3*y+x])%MODULO;
                            rank=(s[i].finalized_score+gain)*SCALE+v[pos+1][K-s[i].operations-c.count];
                        }
                        brute.push_back({rank,uint32_t(i),a});
                    }
                }
                sort(brute.begin(),brute.end(),Prefer{});
                exhaustive+=brute.size();
                brute.resize(min(brute.size(),size_t(pos+1==LAST?1:width)));
                Pool pool;Counts cnt;
                top(p,order,pool,s,forecast,width,Time::max(),cnt);
                assert(pool.a.size()==brute.size());
                for(int j=0;j<int(brute.size());++j){
                    auto a=pool.a[j],b=brute[j];
                    assert(a.rank==b.rank&&a.source==b.source&&a.move==b.move);
                    ++exact;
                }
                real+=cnt.examined;grid_calls+=cnt.grid;++cases;
            }
        }
    }
    assert(!AHC032_GRID||grid_calls>0);
    cout<<"MATCH "<<cases<<" stages "<<exact<<" selected_tuples "<<exhaustive<<" exhaustive "
        <<real<<" scored_by_sorted_bound "<<ties<<" tied_parent_fixtures "<<dp_tests
        <<" monotone_value_checks "<<grid_calls<<" high_threshold_cube_queries\n";
}
