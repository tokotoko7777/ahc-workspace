#define AHC017_NO_MAIN
#define AHC017_SHIFT_RUNTIME
#define AHC017_FIXED_PROPOSALS 4200
#include "mixed.cpp"
#include <ctime>
#include <fstream>
#include <iomanip>
using namespace std;
int main(int argc,char** argv){
    if(argc<2)return 1;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Roads r;if(!r.read())return 2;vector<pair<int,int>> xy(r.n);
    for(auto& p:xy)cin>>p.first>>p.second;
    vector<int> x(r.m);
    ifstream f(argv[1]);for(auto& a:x){assert(f>>a);--a;}
    const Graph g(r);const auto sites=sparse17::balanced(xy);
    int offset=argc>2?atoi(argv[2]):0;
    vector<int> previous;int updates=-1,accepted=-1;I64 score=-1;std::uint64_t digest=0;
    const std::array base{0,1,3};std::array<int,3> order;
    for(int i=0;i<3;i++)order[i]=base[(i+offset)%3];
    for(int k=0;k<6;k++){
        const int mode=order[k<3?k:5-k];
        shift17::arm=mode;
        shift17::stat={};rot17::stat={};rot17::phase.clear();
        dest17::stats={};
        SearchStats s;sparse17::Profile p;cut_screen17::Profile q;eligibility17::More a;
        const auto t=clock();
        auto plan=floor17::search(r,g,sites,x,SearchClock::now()+std::chrono::seconds(15),s,p,q,a,xy);
        const auto used=clock()-t;
        assert(s.proposals==AHC017_FIXED_PROPOSALS);
        if(!previous.empty())assert(previous==plan&&updates==s.update.calls&&score==s.sampled_after&&accepted==s.accepted);
        else{
            previous=plan;updates=s.update.calls;accepted=s.accepted;score=s.sampled_after;
            digest=1469598103934665603ULL;
            for(int v:plan)digest=(digest^std::uint64_t(v+1))*1099511628211ULL;
        }
        std::cout<<mode<<' '<<std::setprecision(9)<<double(used)/CLOCKS_PER_SEC<<' '
            <<s.proposals<<' '<<s.update.calls<<' '<<s.accepted<<' '<<s.update.pops<<' '<<digest<<' '
            <<shift17::stat.calls<<' '<<shift17::stat.eligible<<' '<<shift17::stat.hit<<' '
            <<shift17::stat.hit_size<<' '<<shift17::stat.boundary_arcs<<' '<<shift17::stat.tight_scan<<' '
            <<shift17::stat.tight_alts<<' '<<shift17::stat.mixed_hit<<' '<<shift17::stat.mixed<<' '<<s.sampled_after<<'\n';
    }
}
