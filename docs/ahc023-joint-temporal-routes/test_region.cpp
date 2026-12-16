#pragma GCC optimize("O3")
#define AHC023_GATE_TEST_ONLY
#include "generated-region.cpp"
int main() {
    using namespace gate_lns;
    mt19937 rng(1729107);
    int checked=0;
    for(int test=0;test<2600;++test){
        const int T=6+rng()%3;
        vector<vector<int>> g{{1,2,3},{0},{0},{0}};
        vector<Crop> crop;
        const int k=5+rng()%5;
        for(int i=0;i<k;++i){
            const int s=1+rng()%(T-1),e=s+1+rng()%(T-s);
            crop.push_back({s,e});
        }
        vector<Task> locked;
        vector<int> active(k);
        int occ[4]{};
        for(int i=0;i<k;++i)if(rng()%3==0){
            const auto [s,e]=crop[i];
            const int cell=1+rng()%3, m=((1<<(e-s+1))-1)<<s;
            if(!(occ[cell]&m))occ[cell]|=m,locked.push_back({i,cell,s}),active[i]=1;
        }
        PhaseAccess phase(T,0,crop,g,locked);
        Rng random;
        phase.buildWitness(random,0,0);
        const int lo=1+rng()%2, hi=T-rng()%2;
        auto [x,res]=phase.regionCalendar({1,2,3},lo,hi,Clock::time_point::max());
        int brute=0;
        auto rec=[&](auto&& self,int i,int p)->void{
            if(i==k){brute=max(brute,p);return;}
            self(self,i+1,p);
            const auto [s,e]=crop[i];
            if(active[i]||s<lo||e>hi)return;
            const int m=((1<<(e-s+1))-1)<<s;
            for(int v=1;v<=3;++v)if((m&occ[v])==0){
                occ[v]^=m;self(self,i+1,p+e-s+1);occ[v]^=m;
            }
        };
        rec(rec,0,0);
        assert(x==brute);
        int weight=0;
        for(int v=1;v<=3;++v)for(auto z:res[v-1]){
            locked.push_back({z.id,v,z.p});
            weight+=crop[z.id].end-crop[z.id].start+1;
        }
        assert(weight==x&&exact_valid(0,T,crop,g,locked));
        ++checked;
    }
    cerr<<"region exact objective and replay "<<checked<<"/"<<checked<<"\n";
}
