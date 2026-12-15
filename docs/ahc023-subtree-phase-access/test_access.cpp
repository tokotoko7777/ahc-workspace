#define AHC023_GATE_TEST_ONLY
#include "candidate.cpp"
using namespace std;
using namespace gate_lns;

int main(){
    mt19937_64 rng(239816413);
    int tests=0,feasible=0,checkedPlans=0,checkedFast=0;
    for(int s=0;s<320;++s){
        const int n=4+rng()%12,t=5+rng()%7,root=rng()%n;
        vector<vector<int>> adj(n);
        auto edge=[&](int a,int b){adj[a].push_back(b);adj[b].push_back(a);};
        for(int i=1;i<n;++i)edge(i,rng()%i);
        for(int a=0;a<n;++a)for(int b=a+1;b<n;++b)
            if(rng()%5==0&&find(adj[a].begin(),adj[a].end(),b)==adj[a].end())edge(a,b);
        vector<Crop> crop;
        vector<Task> schedule;
        const int m=12+rng()%26;
        for(int j=0;j<m;++j){
            int d=2+rng()%(t-1),x=1+rng()%(d-1);crop.push_back({x,d});
            if(rng()%3==0)continue;
            Task a{j,int(rng()%n),1+int(rng()%x)};
            schedule.push_back(a);
            if(!exact_valid(root,t,crop,adj,schedule))schedule.pop_back();
        }
        PhaseAccess state(t,root,crop,adj,schedule);
        vector<char> in(crop.size());
        for(auto x:schedule)in[x.crop]=1;
        for(int v=0;v<n;++v){
            vector<int> best(t+1);
            vector<vector<pair<int,int>>> choices(t+1);
            for(int id=0;id<m;++id)if(!in[id])for(int p=1;p<=crop[id].start;++p){
                auto test=schedule;test.push_back({id,v,p});
                const bool direct=exact_valid(root,t,crop,adj,test);
                const bool cached=state.singleAllowed(v,id,p);
                assert(direct==cached);
                ++tests;feasible+=direct;
                if(direct)choices[crop[id].end].push_back({p,id});
            }
            for(int d=1;d<=t;++d){
                best[d]=best[d-1];
                for(auto [p,id]:choices[d])best[d]=max(best[d],best[p-1]+d-crop[id].start+1);
            }
            auto [vbest,plan]=state.proposal(v);
            assert(best[t]==vbest);
            auto test=schedule;
            for(auto q:plan)test.push_back({q.id,v,q.p});
            assert(exact_valid(root,t,crop,adj,test));
            ++checkedPlans;
        }

        // Independent original-ID DP including exact tie behavior.
        CalendarPicker picker(t,crop);
        for(int rep=0;rep<24;++rep){
            int lo=1+rng()%t,hi=lo+rng()%(t+1-lo),reuse=(rng()%4)-1;
            Phases up,down;
            for(int d=1;d<=t;++d){
                if(rng()%4==0)up.plant.set(d);
                if(rng()%4==0)up.harvest.set(d);
                if(rng()%4==0)down.plant.set(d);
                if(rng()%4==0)down.harvest.set(d);
            }
            vector<int> owner(m);
            for(auto& x:owner)x=(rng()%4)-1;
            vector<int> score(t+1),take(t+1,-1),at(t+1);
            for(int d=lo;d<=hi;++d){
                score[d]=score[d-1];
                for(int j=0;j<m;++j)if(crop[j].end==d&&(owner[j]<0||owner[j]==reuse)){
                    if(up.harvest.has(d))continue;
                    for(int p=crop[j].start;p>=lo;--p){
                        if(up.plant.has(p))continue;
                        bool ok=true;
                        for(int k=p+1;k<=d;++k)if(down.plant.has(k))ok=false;
                        for(int k=p;k<d;++k)if(down.harvest.has(k))ok=false;
                        if(!ok)continue;
                        int value=score[p-1]+d-crop[j].start+1;
                        if(value>score[d])score[d]=value,take[d]=j,at[d]=p;
                        break;
                    }
                }
            }
            auto [res,trace]=picker.solve(lo,hi,up,down,owner,reuse);
            assert(res==score[hi]);
            reverse(trace.begin(),trace.end());
            int atTrace=0;
            for(int d=hi;d>=lo;){
                if(take[d]<0){--d;continue;}
                assert(atTrace<int(trace.size())&&trace[atTrace].id==take[d]&&trace[atTrace].p==at[d]);
                ++atTrace;d=at[d]-1;
            }
            assert(atTrace==int(trace.size()));
            ++checkedFast;
        }
    }
    cout<<"insertion_checks="<<tests<<" feasible="<<feasible<<" single_lane_plans="<<checkedPlans
        <<" picker_fixed_transitions="<<checkedFast<<'\n';
}
