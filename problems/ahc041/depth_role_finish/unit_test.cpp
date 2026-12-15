#pragma GCC optimize("O3")
#define AHC041_TEST 1
#include "study.cpp"

bool check(const Board& g,const vector<int>& level){
    for(int i=0;i<g.n;i++)if(level[i]<0||level[i]>g.H)return false;else if(level[i]!=0){
        bool ok=false;
        for(int j:g.adj[i])if(level[j]==level[i]-1)ok=true;
        if(!ok)return false;
    }
    return true;
}
int main(){
    Board triangle(3,2,{13,2,8});
    triangle.add(0,1);triangle.add(0,2);triangle.add(1,2);
    DepthLabels sample(triangle,{0,1,2});
    assert(!sample.legal_one(0,1)&&!sample.legal_one(1,0));
    auto swap=sample.best_pair(0,1,0);
    assert(swap.a==1&&swap.b==0&&swap.score==13);
    mt19937 rng(44179);
    RNG local;
    long long states=0,pairs=0,certs=0,singles=0;
    for(int id=0;id<700;id++){
        const int n=3+rng()%19,H=1+rng()%DMAX;
        vector<long long> w(n);
        for(auto& value:w)value=1+rng()%100;
        Board g(n,H,w);
        for(int i=1;i<n;i++)g.add(i-1,i);
        for(int i=0;i<n;i++)for(int j=0;j<i-1;j++)if(rng()%7==0)g.add(i,j);
        const auto orig=g.construct(local);
        DepthLabels state(g,orig.depths());
        for(int turn=0;turn<20;turn++){
            int v=rng()%n,u=rng()%(n-1);if(u>=v)++u;
            const auto c=state.certificate(v,u);
            auto d=state.level;
            int opt=-1;
            vector<pair<int,int>> possibilities;
            for(int a=0;a<=H;a++)for(int b=0;b<=H;b++){
                d[v]=a;d[u]=b;
                bool valid=check(g,d);
                assert(valid==state.feasible_pair(c,a,b));
                if(valid){opt=max(opt,int(w[v]*a+w[u]*b));possibilities.emplace_back(a,b);}
                ++certs;
            }
            const auto chosen=state.best_pair(v,u,rng());
            assert(opt==chosen.score&&state.feasible_pair(c,chosen.a,chosen.b));
            ++pairs;
            for(int a=0;a<=H;a++){
                d=state.level;d[v]=a;
                assert(state.legal_one(v,a)==check(g,d));
                ++singles;
            }
            auto [a,b]=rng()%2?pair(chosen.a,chosen.b):possibilities[rng()%possibilities.size()];
            state.apply(v,a);state.apply(u,b);
            assert(check(g,state.level));
            auto p=state.parents(orig.parents());
            long long score=0;
            for(int i=0;i<n;i++){
                int d=0,v=i;
                while(p[v]>=0){
                    assert(g.edge(v,p[v]));v=p[v];++d;assert(d<=H);
                }
                assert(d==state.level[i]);
                score+=w[i]*(1+d);
                array<uint16_t,DMAX+1> count{};
                for(int j:g.adj[i])++count[state.level[j]];
                assert(count==state.count[i]);
            }
            assert(score==state.score);++states;
        }
    }
    long long terminal=0, checks=0;
    for(int id=0;id<500;id++){
        int n=3+rng()%36,H=1+rng()%DMAX;
        vector<long long>w(n);
        for(auto& x:w)x=1+rng()%100;
        Board g(n,H,w);
        for(int i=1;i<n;i++)g.add(i-1,i);
        for(int i=0;i<n;i++)for(int j=0;j<i-1;j++)if(rng()%9==0)g.add(i,j);
        const auto z=g.construct(local);
        Incumbent slow{z.parents(),z.score()},fast=slow;
        vector<int> first,second;
        auto a=finish_exact(g,slow,Clock::time_point::max(),true,&first);
        auto b=finish_exact(g,fast,Clock::time_point::max(),false,&second);
        assert(a.accepted==b.accepted&&a.gain==b.gain&&first==second&&slow.p==fast.p&&slow.score==fast.score);
        assert(BoundedDepthForest(fast.p,w,H).score()==fast.score);
        terminal+=a.accepted;checks+=a.evaluations;
    }
    cout<<"Triangle strictly needs an atomic change; exact +"<<swap.score-2<<" score.\n"
        <<states<<" states, "<<pairs<<" pair optima, "<<certs<<" exact feasibility certificates, "
        <<singles<<" single checks (PASS).\n";
    cout<<"500 full-scan vs dirty-neighbourhood traces, "<<terminal
        <<" chosen updates / "<<checks<<" complete rescan pair evaluations (PASS).\n";
}
