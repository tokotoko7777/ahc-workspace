#define AHC023_GATE_TEST_ONLY
#include "gate.cpp"
using namespace gate_lns;

int main(){
    mt19937 rng(0x23261003);
    long long exhaustive=0;
    for(int trial=0;trial<1800;++trial){
        int t=5+rng()%6,n=5+rng()%8;
        int lo=1+rng()%(t-1),hi=lo+1+rng()%(t-lo);
        int reuse=trial&1 ? 0 : -1;
        vector<Crop> c(n);
        vector<int> owner(n);
        for(int i=0;i<n;++i){
            int s=1+rng()%(t-1);c[i]={s,s+1+int(rng()%(t-s))};owner[i]=int(rng()%4)-2;
        }
        Phases a,down;
        for(int d=1;d<=t;++d) {
            if(rng()%6==0)a.plant.set(d);
            if(rng()%6==0)a.harvest.set(d);
            if(rng()%5==0)down.plant.set(d);
            if(rng()%5==0)down.harvest.set(d);
        }
        const auto can=[&](int p,int j){
            if(p<lo||p>c[j].start||c[j].end>hi||
               (owner[j]>=0&&owner[j]!=reuse)||a.plant.has(p)||a.harvest.has(c[j].end))return false;
            for(int d=p+1;d<=c[j].end;++d)if(down.plant.has(d))return false;
            for(int d=p;d<c[j].end;++d)if(down.harvest.has(d))return false;
            return true;
        };
        const auto oracle=[&](auto&& self,int at)->int {
            ++exhaustive;
            if(at>hi)return 0;
            int best=self(self,at+1);
            for(int j=0;j<n;++j)if(can(at,j))
                best=max(best,c[j].end-c[j].start+1+self(self,c[j].end+1));
            return best;
        };
        auto [opt,plan]=CalendarPicker(t,c).solve(lo,hi,a,down,owner,reuse);
        assert(opt==oracle(oracle,lo));
        int score=0,end=lo-1;
        for(auto x:plan){
            assert(x.p>end&&can(x.p,x.id));
            end=c[x.id].end;score+=end-c[x.id].start+1;
        }
        assert(score==opt);
    }
    int root=0,t=10;
    vector<int> parent{-1,0,1,1},ord{0,1,2,3};
    vector<vector<int>> child{{1},{2,3},{},{}},adj{{1},{0,2,3},{1},{1}};
    {
        vector<Crop> c{{4,6},{5,8},{5,8},{5,9}};
        vector<Task> start{{0,1,4}};
        auto x=Planner(root,t,c,parent,child,ord,start);
        assert(x.tryGate(1,0,{2,3})&&x.diag.opened==2&&x.total()==13);
        assert(exact_valid(root,t,c,adj,x.tasks()));
    }
    {
        vector<Crop> c{{3,8},{1,9},{1,4},{5,10}};
        vector<Task> start{{0,1,3},{1,2,1}};
        auto x=Planner(root,t,c,parent,child,ord,start);
        auto own=x.owner;
        for(int t=0;t<3;++t){
            assert(!x.tryGate(1,0,{2})&&x.owner==own&&x.total()==15);
            assert(x.diag.usable==t+1&&exact_valid(root,10,c,adj,x.tasks()));
        }
    }
    {
        vector<Crop> c{{3,5},{3,5},{5,6},{1,3}};
        assert(exact_valid(root,t,c,adj,{{0,1,3},{1,2,3}}));
        assert(!exact_valid(root,t,c,adj,{{0,1,3},{2,2,5}}));
        assert(!exact_valid(root,t,c,adj,{{0,1,3},{3,2,1}}));
    }
    cout<<"1800 exact small calendar comparisons, "<<exhaustive
        <<" exhaustive states, same-phase legality, gain and rollback fixtures passed\n";
}
