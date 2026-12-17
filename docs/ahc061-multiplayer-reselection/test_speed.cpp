#define AHC061_DIFFERENTIAL
#include "v5.cpp"
#include <iomanip>
#include <random>
using namespace std;
Problem::Mask independent(const Problem::Compact& b,int p){
    // Explicit grid distances, no bitset neighbour operator.
    bool visited[100]={};
    int queue[100],tail=0;
    queue[tail++]=b.piece[p];visited[b.piece[p]]=true;
    Problem::Mask out=0;
    for(int i=0;i<tail;i++){
        int here=queue[i];
        out|=Problem::Mask(1)<<here;
        for(int step:{-10,10,-1,1}){
            int next=here+step;
            if(next<0||next>=100||visited[next]||b.owner[next]!=p)continue;
            if(abs(here/10-next/10)+abs(here%10-next%10)!=1)continue;
            visited[next]=true;queue[tail++]=next;
        }
    }
    return out;
}
int main(){
    Problem p;
    if(!p.init()) return 3;
    using Moves=array<int,8>;
    array<Moves,100> trace;
    long long density=0,loss=0,disconnected=0,all=0,modelChecks=0;
    auto state=p.s;
    auto b=p.compact(state);
    for(auto& action:trace){
        for(int j=0;j<p.M;j++){
            assert(cin>>action[j]);
            if(!j)continue;
            p.choices[j]=p.allowed(p.s,j);
            const auto expected=p.original_forecast(j);
            const auto fast=p.grouped_forecast(j);
            assert(expected==fast);modelChecks+=p.profiles;
        }
        for(int j=1;j<p.M;j++)p.observe(j,action[j]);
        p.s=p.simulate(p.s,action);p.evolve(b,action);
        assert(p.land(p.s)==b.score);
    }
    mt19937 rng(47103);
    vector<Moves> actions;
    for(int iteration=0;iteration<30;iteration++){
        b=p.compact(state);
        for(int i=0;i<p.T;i++){
            Moves a{};
            for(int j=0;j<p.M;j++){
                const auto active=b.whole;
                const auto reach=p.connected(b,j);
                const auto cold=p.uncached(b,j);
                assert(reach==cold&&reach==independent(b,j));
                all++;
                density+=bool(active&(1u<<j));
                disconnected+=(cold!=b.mine[j]);
                const auto legal=p.legal(b,j);
                int k=p.select(legal,rng()%p.pop(legal));
                if(iteration==0)k=trace[i][j];
                a[j]=k;
            }
            const auto before=b.whole;
            p.evolve(b,a);
            loss+=__builtin_popcount(before&~b.whole);
            actions.push_back(a);
        }
    }
    double tm[2]{};
    unsigned long long checksum[2]{};
    for(int c=0;c<12;c++){
        const int mode=(c%4==0||c%4==3)?0:1;
        const auto start=chrono::steady_clock::now();
        for(int trial=0;trial<24;trial++){
            for(int i=0;i<int(actions.size());i++){
                if(i%100==0)b=p.compact(state);
                for(int j=0;j<p.M;j++){
                    auto v=mode?p.connected(b,j):p.uncached(b,j);
                    checksum[mode]+=uint64_t(v)^uint64_t(v>>64);
                }
                p.evolve(b,actions[i]);
            }
        }
        tm[mode]+=chrono::duration<double>(chrono::steady_clock::now()-start).count();
    }
    assert(checksum[0]==checksum[1]);
    cout<<setprecision(12)<<p.M<<' '<<p.U<<' '<<all<<' '<<density<<' '<<disconnected<<' '<<loss<<' '<<modelChecks<<' '<<tm[0]<<' '<<tm[1]<<' '<<checksum[0]<<'\n';
}
