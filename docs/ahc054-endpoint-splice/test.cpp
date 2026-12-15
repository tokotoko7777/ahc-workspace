#define AHC054_REPLAY_STATS 1
#define main hidden_ahc054_main
#include "candidate.cpp"
#undef main
struct Stats{long long count=0, full=0,fast=0;};
int main(int argc,char**argv){
    int splices=0,legal=0,reverse=0,shorts=0;long long bfs[2]{},rays[2]{};
    Stats C,T;
    for(int i=1;i<argc;++i){
        ifstream fi(argv[i]);assert(fi);auto *buf=cin.rdbuf(fi.rdbuf());Problem p;p.read();cin.rdbuf(buf);
        auto limit=Clock::now()+chrono::seconds(100);
        vector<vector<int>> x;auto spine=flat_trail(p,limit,30,&x);
        vector<int> scores[2];int n=p.n*p.n;
        mt19937 rng(445199+i);
        vector<tuple<int,int,vector<splice54::Span>>> cases;
        for(int u=0;u<min(10,int(x.size()));++u)for(int v=0;v<min(14,int(x.size()));++v){
            if(u==v)continue;
            splice54::Touch q(p,x[u],x[v]);const auto& shared=q.donorAt;
            vector<splice54::Span> list;
            for(int t=0;t<240;++t){
                int l=shared[rng()%shared.size()],r=shared[rng()%shared.size()],a=q.room[l].at,b=q.room[r].at;
                if(a>b)swap(a,b),swap(l,r);
                if(a==b||abs(l-r)<2)continue;
                list.push_back({a,b,l,r});reverse+=l>r;shorts+=abs(l-r)<=3;
            }
            for(auto z:list){
                bool f=q.fast(z),s=q.slow(p,x[v],z);assert(f==s);
                if(f){assert(splice54::induced(p,splice54::inject(x[u],x[v],z)));++legal;}
                ++splices;
            }
            cases.emplace_back(u,v,move(list));
        }
        for(int rep=0;rep<3;++rep)for(int j=0;j<2;++j){
            int r=(i+rep+j)&1;int count=0;
            auto start=Clock::now();
            for(const auto&[u,v,list]:cases){
                splice54::Touch q(p,x[u],x[v]);
                for(auto z:list)count+=r?q.fast(z):q.slow(p,x[v],z);
            }
            (r?C.fast:C.full)+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-start).count();
            assert(count>0);
        }
        auto found=splice54::combine(p,spine,x,limit);
        const auto residual=residual54::find_paths(p,spine,x,Clock::now()+chrono::milliseconds(100));
        for(auto& rr:residual)assert(splice54::induced(p,rr.q));
        for(auto& rr:found)assert(splice54::induced(p,rr.q));
        vector<vector<char>> boards;
        for(int j=0;j<12;++j){
            const auto &y=j<3||x.empty()?spine:j<7&&!found.empty()?found[(j-3)%found.size()].q:j<8&&!residual.empty()?residual.front().q:x[j%x.size()];
            vector<char> q(n);
            for(int v:y)q[v]=1;fold54::fill_board(p,y,q,2+j,j%3!=0);
            assert(fold54::tree(p,q,y.size()-1));boards.push_back(move(q));
        }
        vector<vector<int>> tapes(8,vector<int>(n));
        for(auto& a:tapes){iota(a.begin(),a.end(),0);shuffle(a.begin(),a.end(),rng);}
        Fictional sim(p);
        for(int r=0;r<2;++r)for(int j=0;j<2;++j){
            int arm=(r+i+j)%2;auto& v=scores[arm];auto s=Clock::now();
            sim.visits=sim.ray_visits=0;
            for(const auto& q:boards)for(const auto& a:tapes){
                int t=sim.evaluate(q,a,limit,nullptr,-1,-1,nullptr,-1,arm);
                assert(t>0);v.push_back(t);
            }
            (arm?T.fast:T.full)+=chrono::duration_cast<chrono::nanoseconds>(Clock::now()-s).count();
            bfs[arm]+=sim.visits;rays[arm]+=sim.ray_visits;
        }
        assert(scores[0]==scores[1]);T.count+=scores[0].size();
    }
    cout<<"Splices "<<splices<<" legal "<<legal<<" reversed "<<reverse<<" length<=3 "<<shorts<<"\n";
    cout<<"Range (+construction) "<<C.full*1e-6<<" -> "<<C.fast*1e-6<<" ms\n";
    cout<<"Rollouts "<<T.count<<" exact across both arms, "<<T.full*1e-6<<" -> "<<T.fast*1e-6<<" ms\n";
    cout<<"BFS visits "<<bfs[0]<<" -> "<<bfs[1]<<"; ray visits "<<rays[0]<<" -> "<<rays[1]<<"\n";
}
