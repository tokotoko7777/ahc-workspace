#define AHC017_NO_MAIN
#include "arm-A0.cpp"
using namespace std;
using namespace compound17;

static I64 independent(const Graph& g,const std::vector<int>& layout,int day,int root){
    int d[MAXV];fill_n(d,g.n,INF_D);d[root]=0;
    for(int iter=0;iter<g.n;++iter){
        bool change=false;
        for(int i=0;i<g.m;++i)if(layout[i]!=day){
            const auto [u,v,w]=g.e[i];
            if(d[v]>d[u]+w){d[v]=d[u]+w;change=true;}
            if(d[u]>d[v]+w){d[u]=d[v]+w;change=true;}
        }
        if(!change)break;
    }
    I64 sum=0;
    for(int i=0;i<g.n;++i){if(d[i]==INF_D)return INF_D;sum+=d[i];}
    return sum;
}
static I64 check_day(const Graph& g,const Sites& sites,const vector<int>& layout,int day){
    I64 score=0;
    for(int j=0;j<sites.count;++j){
        const auto s=independent(g,layout,day,sites.source[j]);
        if(s==INF_D)return INF_D;
        score+=s*sites.weight[j];
    }
    return score;
}
int main(){
    {
        Metrics a{},b{};
        // The minimal 3-cycle and 4-element examples check choice logic, not real quality.
        int cyc[3][8]={};
        cyc[0][1]=cyc[1][2]=cyc[2][4]=4;
        cyc[0][4]=cyc[1][1]=cyc[2][2]=9;
        assert(select(2,[&](int i,int m){return Cost{cyc[i][m]-4,true};},b).delta==-12);
        int value[3][16];for(auto& row:value)fill(begin(row),end(row),40);
        value[0][3]=7;value[1][4]=7;value[2][8]=7;
        value[0][6]=4;value[1][8]=5;value[2][1]=5;
        assert(select(1,[&](int i,int m){return Cost{value[i][m]-7,true};},a).delta==-7);
        assert(a.guesses==12&&b.guesses==2);
    }
    mt19937 rng(2980017);
    int graphs=0,terms=0,rejected=0,layouts=0,commits=0,expired=0;
    for(int attempt=0;attempt<1000&&graphs<250;++attempt){
        Roads r;r.n=11+rng()%17;r.d=5;r.k=18;
        vector<int> day;vector<int> load(r.d);
        r.adj.resize(r.n);
        for(int u=0;u<r.n;++u)for(int v=u+1;v<r.n;++v){
            if(v!=u+1&&!(u==0&&v==r.n-1)&&rng()%7)continue;
            const int id=day.size();
            r.e.push_back({u,v,1+int(rng()%150)});
            r.adj[u].push_back({v,id});r.adj[v].push_back({u,id});
            int k;
            do{k=rng()%r.d;}while(load[k]==r.k);
            ++load[k];
            day.push_back(k);
        }
        r.m=r.e.size();
        const Graph g(r);
        Sites sites;
        for(int j=0;j<5;++j){sites.add(j*2);sites.weight[j]=1+rng()%7;}
        Distances sys(g,day);
        vector<Tree> cache(g.d*sites.count);
        bool ok=true;
        for(int d=0;d<g.d;++d)for(int j=0;j<sites.count;++j)
            ok&=sys.initialize(cache[d*sites.count+j],sites.source[j],d);
        if(!ok)continue;
        ++graphs;
        bundle17::Bucket b(g.d,day);
        sparse17::Price p{r,g,sites,cache,day,load,b,sites.count};
        Metrics metrics;Work w(g,sites,day,cache,sys,b,p,metrics);
        vector<unsigned> epochs(g.d,1);
        I64 objective=accumulate(w.day_total.begin(),w.day_total.end(),I64(0));
        for(int j=0;j<12;++j){
            const int arm=1+j%2;
            const Packing choice=w.offer(arm);
            if(!choice.mode)continue;
            Cost tab[3][16]{};
            const auto reference=day;
            for(int q=0;q<3;++q)for(int mask=1;mask<(arm==1?16:8);++mask)if(__builtin_popcount(unsigned(mask))==(arm==1&&q==0?2:1)){
                const int d=choice.day[q],old=Packing::occupied(arm,q);
                auto patched=day;
                for(int e=0;e<(arm==1?4:3);++e){
                    if(old&(1<<e))patched[choice.edge[e]]=-1;
                    if(mask&(1<<e))patched[choice.edge[e]]=d;
                }
                const auto result=w.evaluate(choice,q,mask,w.temporary.data());
                assert(day==reference);
                const I64 g2=check_day(g,sites,patched,d);
                assert((g2<INF_D)==result.ok);
                if(result.ok)assert(result.delta==g2-check_day(g,sites,day,d));else ++rejected;
                tab[q][mask]=result;
                ++terms;
            }
            const auto chosen=select(arm,[&](int i,int m){return tab[i][m];},metrics);
            std::vector<int> move=arm==1?std::vector<int>{0,0,1,2}:std::vector<int>{0,1,2};
            I64 best=0,old_cost=0;
            for(int q=0;q<3;++q)old_cost+=check_day(g,sites,day,choice.day[q]);
            do{
                if(arm==2&&(move[0]==0||move[1]==1||move[2]==2))continue;
                auto split=day;for(int i=0;i<int(move.size());++i)split[choice.edge[i]]=choice.day[move[i]];
                I64 val=0;bool legal=true;
                for(int q=0;q<3;++q){
                    auto term=check_day(g,sites,split,choice.day[q]);val+=term;legal&=term!=INF_D;
                }
                if(legal)best=min(best,val-old_cost);
                ++layouts;
            }while(next_permutation(move.begin(),move.end()));
            assert(chosen.delta==best);
            assert(!w.attempt(arm,SearchClock::now(),epochs,objective)&&day==reference);
            ++expired;
            if(w.attempt(arm,SearchClock::now()+chrono::seconds(1),epochs,objective)){
                ++commits;
                I64 exact=0;
                for(int q=0;q<g.d;++q){
                    assert(b.lists[q].size()==size_t(load[q]));
                    for(int e:b.lists[q])assert(day[e]==q);
                    const auto score=check_day(g,sites,day,q);
                    assert(score==w.day_total[q]);exact+=score;
                }
                assert(exact==objective);
            }else assert(day==reference);
        }
    }
    assert(graphs==250&&rejected>0&&commits>0);
    std::cout<<graphs<<" graphs, "<<terms<<" exact local prices ("<<rejected<<" disconnected), "
             <<layouts<<" independent permutations, "<<commits<<" commits, "<<expired<<" expired rollbacks\n";
}
