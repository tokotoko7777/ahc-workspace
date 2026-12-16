// Post-mortem only. Do not feed original system inputs or per-case scores here.
#define AHC017_NO_MAIN
#include "frozen.cpp"
#include <fstream>
#include <iomanip>
namespace {
int rank_index(const Sites& sites,int u){
    for(int j=0;j<sites.count;++j)if(sites.source[j]==u)return j;
    return -1;
}
}
int main(int argc,char** argv){
    if(argc!=4)return 1;
    std::ifstream f(argv[1]);
    std::cin.rdbuf(f.rdbuf());
    Roads roads;
    if(!roads.read())return 2;
    std::vector<std::pair<int,int>> xy(roads.n);
    for(auto& [x,y]:xy)std::cin>>x>>y;
    const auto sites=sparse17::balanced(xy);
    const Graph g(roads);
    std::vector<int> old(g.m),now(g.m);
    std::ifstream fa(argv[2]),fb(argv[3]);
    int changes=0;
    for(int j=0;j<g.m;++j){assert(fa>>old[j]&&fb>>now[j]);--old[j];--now[j];changes+=old[j]!=now[j];}
    Distances a(g,old),b(g,now);
    Tree before{},after{};
    int outside=0,mismatch=0;
    I64 total_true=0,total_train=0;
    std::cout<<"day,changes,true_delta,training_delta,x_west_to_east,y_north_to_south,worst_source,worst_source_delta\n";
    for(int d=0;d<g.d;++d){
        I64 full=0,sample=0,x=0,y=0,max=std::numeric_limits<I64>::min();
        int count=0,arg=-1;
        for(int j=0;j<g.m;++j)count+=(old[j]==d)!=(now[j]==d);
        for(int j=0;j<g.n;++j){
            assert(a.initialize(before,j,d)&&b.initialize(after,j,d));
            const I64 q=after.sum-before.sum;
            const int k=rank_index(sites,j);
            if(k>=0)sample+=I64(sites.weight[k])*q;
            full+=q;
            if(q>max){max=q;arg=j;}
            for(int k=j+1;k<g.n;++k){
                const auto dx=after.dist[k]-before.dist[k];
                if(std::min(xy[j].first,xy[k].first)<375&&std::max(xy[j].first,xy[k].first)>625)x+=dx;
                if(std::min(xy[j].second,xy[k].second)<375&&std::max(xy[j].second,xy[k].second)>625)y+=dx;
            }
        }
        assert(full%2==0);
        total_true+=full/2;total_train+=sample/2;
        mismatch+=(full>0&&sample<0)||(full<0&&sample>0);
        outside+=sample<=0&&full>0;
        std::cout<<d+1<<','<<count<<','<<full/2<<','<<sample/2<<','<<x<<','<<y<<','<<arg+1<<','<<max<<'\n';
    }
    std::cerr<<"total_absolute_pair_delta="<<total_true<<" total_sampled_pair_delta="<<total_train
             <<" different_sign_days="<<mismatch<<" adverse_missed_days="<<outside<<" moved_edges="<<changes<<"\n";
}
