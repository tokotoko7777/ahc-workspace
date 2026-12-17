#define AHC017_NO_MAIN
#include "kernel.cpp"
#include <fstream>
#include <iomanip>
using namespace std;
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    int took=0;
    Roads roads;if(!roads.read())return 2;
    vector<pair<int,int>> xy(roads.n);
    for(auto& [a,b]:xy)cin>>a>>b;
    const Graph g(roads);
    vector<int> x;bool valid=false;
    if(argc>1){
        ifstream f(argv[1]);x.resize(roads.m);
        for(int& y:x){assert(f>>y);--y;}
        valid=true;
    }else{
        SparseGroupConflicts conflict(roads.m);
        for(const auto& near:roads.adj)
            for(int i=0;i<int(near.size());i++)for(int j=i+1;j<int(near.size());j++)
                conflict.add(near[i].second,near[j].second,10+50/(int(near.size())-1));
        tie(x,valid)=archived_warm(roads,conflict);
    }
    assert(valid);
    const auto sites=sparse17::balanced(xy);
    const auto initial=x;
    auto job=repair17::plan(g,roads,sites,x,SearchClock::now()+chrono::seconds(4));
    assert(x==initial&&!job.empty());
    vector<int> root(g.n),weight(g.n,1);
    iota(root.begin(),root.end(),0);
    if(argc==1){root.resize(min(g.n,144));weight.resize(root.size());}
    int idx=0;
    bool used[32]{};
    auto hardstop=SearchClock::now()+chrono::seconds(30);
    Distances sys(g,x);
    for(auto& j:job){
        if(used[j.day[0]]||used[j.day[1]])continue;
        used[j.day[0]]=used[j.day[1]]=true;
        ++idx;
        repair17::Costs old{},best{};
        cout<<idx<<' '<<g.n<<' '<<g.m<<' '<<g.d<<' '<<x.size()<<' '<<root.size()<<' '
            <<j.day[0]<<' '<<j.day[1]<<' '<<j.sample_pick<<' ';
        for(int a:j.edge)cout<<a<<' ';
        int mode=(idx%2==1);
        for(int v:{mode,1-mode,2,3}){
            envelope17::Kernel k;
            const auto start=SearchClock::now();
            const auto c=repair17::score(sys,x,j,root,weight,hardstop,k,v);
            const auto elapsed=repair17::micros(start);
            assert(c.done&&x==initial);
            if(v==mode)old=c;
            else for(auto i=0;i<6;i++)assert(c.ok[i]==old.ok[i]&&(!c.ok[i]||c.v[i]==old.v[i]));
            best=c;
            const auto st=k.stats;
            cout<<v<<' '<<elapsed<<' '<<st.certified<<' '<<st.skip<<' '<<st.impossible<<' '<<st.queries<<' '
                <<st.inspected<<' '<<st.scanned<<' '<<st.fallback<<' ';
        }
        for(int i=0;i<6;i++)cout<<(best.ok[i]?best.v[i]:-1)<<' ';
        cout<<best.best()<<'\n';cout.flush();
        if(++took==(argc==1?2:3))break;
    }
}
