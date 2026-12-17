
namespace demand_observer { bool captured=false; }
void study_snapshot(const std::vector<int>& x,const Sites& a,const Sites& b,int proposals){
    using demand_observer::captured;
    assert(!captured && proposals==2048*57/100 && a.count==20 && b.count==20);
    captured=true;
    std::cout<<"S "<<proposals<<' '<<x.size();
    for(int d:x)std::cout<<' '<<d;
    for(const auto* s:{&a,&b}){
        std::cout<<'\n'<<s->count;
        for(int i=0;i<s->count;++i)std::cout<<' '<<s->source[i]<<' '<<s->weight[i];
    }
    std::cout<<'\n';
}
int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Roads r;if(!r.read())return 1;
    if(r.n<20 || r.n>1000)return 2;
    if(r.n>=500){
        const char* ok=std::getenv("AHC017_ROOT_STUDY_APPROVED_NATURAL");
        if(!ok || std::string(ok)!="reserved-root-study")return 3;
    }
    std::vector<std::pair<int,int>> xy(r.n);
    for(auto& p:xy)if(!(std::cin>>p.first>>p.second))return 4;
    SparseGroupConflicts conflict(r.m);
    for(const auto& a:r.adj)for(int i=0;i<int(a.size());++i)for(int j=i+1;j<int(a.size());++j)
        conflict.add(a[i].second,a[j].second,10+50/(int(a.size())-1));
    auto [start,ok]=archived_warm(r,conflict);
    if(!ok)return 5;
    // Fixed legacy work; the distant stop is a safety limit only.
    const auto safety=SearchClock::now()+std::chrono::hours(1);
    Graph g(r);const auto roots=sparse17::balanced(xy);
    const auto first=monotone17::build(r,g,roots,safety);
    start=monotone17::select(g,roots,start,first,safety);
    SearchStats ss;sparse17::Profile p;cut_screen17::Profile q;eligibility17::More extra;
    floor17::search(r,g,roots,start,safety,ss,p,q,extra,xy);
    std::cerr<<"legacy_fixed_proposals="<<ss.proposals<<" legacy_check="<<ss.checked
             <<" legacy_patches="<<ss.update.calls<<" legacy_heap_pops="<<ss.update.pops<<'\n';
    return demand_observer::captured?0:6;
}
