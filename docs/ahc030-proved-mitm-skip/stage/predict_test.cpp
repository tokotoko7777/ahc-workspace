#define AHC030_TEST
#include "formal_baseline.cpp"
#include "factor.inc"
#include "predict.inc"
static int direct(const factor30::Graph& g,int bound) {
    vector<pair<int,int>> order;
    for(int i=0;i<int(g.v.size());++i)order.emplace_back(-int(g.v[i].atoms.size()),i);
    stable_sort(order.begin(),order.end());
    vector<int> team[2];double loads[2]{};
    for(auto [c,i]:order){
        const int k=loads[1]<loads[0];team[k].push_back(i);loads[k]+=log(-c+.5);
    }
    int nodes=0;
    for(const auto& cur:team){
        vector<int> choose(g.v.size(),-1);
        auto go=[&](auto&& self,int i)->void{
            if(++nodes>bound)return;
            for(int j=0;j<int(g.c.size());++j){
                int lo=0,hi=0;
                for(int edge:g.c[j].adj){
                    int f=g.e[edge].v;
                    if(choose[f]>=0){
                        int b=g.v[f].atoms[choose[f]].key[j];
                        lo+=b;hi+=b;
                    }else{
                        int a=1,b=0;
                        for(const auto& x:g.v[f].atoms){a=min(a,int(x.key[j]));b=max(b,int(x.key[j]));}
                        lo+=a;hi+=b;
                    }
                }
                if(g.c[j].target<lo||g.c[j].target>hi)return;
            }
            if(i==int(cur.size()))return;
            const int f=cur[i];
            for(int x=0;x<int(g.v[f].atoms.size());++x){
                choose[f]=x;self(self,i+1);
                if(nodes>bound)break;
            }
            choose[f]=-1;
        };
        go(go,0);
        if(nodes>bound)break;
    }
    return nodes;
}
int main(){
    mt19937 rng(29341129);int over=0,done=0;
    for(int k=0;k<1200;++k){
        factor30::Graph g;g.v.resize(1+rng()%8);g.c.resize(rng()%7);
        for(int j=0;j<int(g.c.size());++j){
            for(int i=0;i<int(g.v.size());++i)if(rng()%2)g.join(i,j);
            g.c[j].target=int(rng()%(g.c[j].adj.size()+1));g.c[j].cell=j;
        }
        for(auto& v:g.v){
            for(int j=0,d=1+rng()%5;j<d;++j){
                factor30::Mask z;
                for(int e:v.adj)if(rng()%2)z.set(g.e[e].c);
                v.atoms.push_back({z,{j},{1.,z,z}});
            }
        }
        for(int cap:{1,3,9,24,80,800}){
            const auto z=predict30::nodes(g,cap,{65536,10000000,Clock::time_point::max()});
            assert(z.known&&z.nodes==uint64_t(direct(g,cap)));
            if(z.nodes>uint64_t(cap))++over;else ++done;
        }
        const auto incomplete=predict30::nodes(g,6,{65536,0,Clock::time_point::max()});
        assert(!incomplete.known&&incomplete.reason==1);
    }
    cout<<"synthetic_graphs=1200 cap_checks=7200 exact_over_cap="<<over<<" exact_within="<<done
        <<" budget_refusals=1200\n";
}
