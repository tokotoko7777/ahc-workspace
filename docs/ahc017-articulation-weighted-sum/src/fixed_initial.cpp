#define AHC017_NO_MAIN
#include "protected.cpp"

int main(){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Roads r;
    if(!r.read())return 1;
    std::vector<std::pair<int,int>> xy(r.n);
    for(auto& p:xy)if(!(std::cin>>p.first>>p.second))return 2;
    Graph g(r);
    const auto sites=sparse17::balanced(xy);
    // Compare both evaluators on the same old initial schedule.
    // The call, objective and tie order are the protected source; no clock cut.
    const auto x=monotone17::build(r,g,sites,TP::max());
    if(x.size()!=size_t(r.m))return 3;
    for(int i=0;i<r.m;++i)std::cout<<x[i]+1<<(i+1==r.m?'\n':' ');
    std::cerr<<"fixed_monotone_placed="<<monotone17::stat.placed<<" candidate_evals="<<monotone17::stat.choices<<'\n';
}
