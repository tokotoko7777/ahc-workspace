#define AHC017_NO_MAIN 1
#include "engine-destination-bound.cpp"
int main(){
    std::mt19937 rng(747938573u);
    int checks=0,tight=0,positive=0,disconnect=0;
    for(int it=0;it<900;++it){
        Roads r;r.n=12+rng()%31;r.d=6;r.k=1000;r.adj.resize(r.n);
        std::vector<int> labels;
        auto add=[&](int a,int b,int w,int c){
            int id=r.e.size();
            r.e.push_back({a,b,w});labels.push_back(c);
            r.adj[a].emplace_back(b,id);r.adj[b].emplace_back(a,id);
        };
        for(int j=0;j+1<r.n;++j)add(j,j+1,1+rng()%91,r.d-1);
        for(int j=0;j<r.n*2;++j){
            int a=rng()%r.n,b=rng()%(r.n-1);b+=b>=a;
            add(a,b,1+rng()%130,rng()%r.d);
        }
        r.m=r.e.size();
        Graph g(r);Sites total{};total.count=5;
        for(int i=0;i<total.count;++i)total.source[i]=rng()%r.n,total.weight[i]=1+rng()%7;
        std::vector<Tree> original(r.d*total.count);
        Distances sys(g,labels);
        const int day=rng()%(r.d-1);
        for(int i=0;i<total.count;++i)
            assert(sys.initialize(original[day*total.count+i],total.source[i],day));
        for(int t=0;t<40;++t){
            int id=rng()%r.m,was=labels[id];
            if(was==day||id<r.n-1)continue;
            const I64 lower=dstbound17::bound(g,total,original,labels,day,id);
            labels[id]=day;
            I64 exact=0;
            for(int i=0;i<total.count;++i){
                const auto v=sys.full_sum(total.source[i],day);
                if(v>=I64(INF_D))++disconnect;
                exact+=I64(total.weight[i])*(v-original[day*total.count+i].sum);
            }
            labels[id]=was;
            assert(lower<=exact);
            tight+=lower==exact;++checks;positive+=lower>0;
        }
    }
    std::cout<<checks<<" comparisons, "<<tight<<" exact tight, "<<positive<<" positive, "<<disconnect<<" disconnected root evaluations\n";
}
