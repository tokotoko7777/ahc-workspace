#define AHC017_COVER_NO_MAIN
#include "calendar_cover_probe.cpp"
int main(){
    std::mt19937 gen(170291);
    long long alternatives=0,positive=0;
    for(int trial=0;trial<12000;++trial){
        int d=2+gen()%5,m=2+gen()%19,p=2+gen()%4;
        cover17::Search q(d,m);q.budget=100000;
        for(int i=0;i<p;++i){
            std::vector<uint64_t> masks(d);
            for(int j=0;j<m;++j)masks[gen()%d]|=1ULL<<j;
            I64 cost=0;
            for(int k=0;k<d;++k){
                I64 s=gen()%200;
                q.rows[k].push_back({i,s,{masks[k]}});cost+=s;
            }
            if(cost<q.score){q.score=cost;std::fill(q.best.begin(),q.best.end(),i);}
        }
        const I64 initial=q.score;I64 true_min=initial;
        auto brute=[&](auto&& self,int i,uint64_t chosen,I64 cost)->void{
            if(i==d){
                ++alternatives;
                if(chosen==q.all[0])true_min=std::min(true_min,cost);
                return;
            }
            for(const auto& c:q.rows[i])if(!(chosen&c.roads[0]))self(self,i+1,chosen|c.roads[0],cost+c.cost);
        };
        brute(brute,0,0,0);
        q.deadline=SearchClock::now()+std::chrono::seconds(1);q.dfs((1U<<d)-1,0);
        assert(!q.timed&&q.score==true_min);
        positive+=q.score<initial;
        uint64_t prev=0;
        for(int i=0;i<d;++i){
            auto v=q.rows[i][q.best[i]].roads[0];assert(!(v&prev));prev|=v;
        }
        assert(prev==q.all[0]);
    }
    std::cout<<"cover_trials=12000 exhaustive_compatible="<<alternatives<<" mix_improved="<<positive<<'\n';
}
