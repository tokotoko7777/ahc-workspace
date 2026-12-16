#define AHC023_GATE_TEST_ONLY
#include "engine-libquotient.cpp"
#include <fstream>
int main(int argc,char** argv){
    if(argc!=3)return 2;
    const int arm=std::atoi(argv[2]);
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    int t,h,w,i;std::cin>>t>>h>>w>>i;
    int n=h*w,root=i*w;std::vector<std::vector<int>> adj(n);
    auto add=[&](int a,int b){adj[a].push_back(b);adj[b].push_back(a);};
    std::string s;
    for(int r=0;r+1<h;++r){std::cin>>s;for(int c=0;c<w;++c)if(s[c]=='0')add(r*w+c,(r+1)*w+c);}
    for(int r=0;r<h;++r){std::cin>>s;for(int c=0;c+1<w;++c)if(s[c]=='0')add(r*w+c,r*w+c+1);}
    int k;std::cin>>k;std::vector<Crop> c(k);for(auto& x:c)std::cin>>x.start>>x.end;
    std::ifstream input(argv[1]);unsigned m;input>>m;
    std::vector<Task> plan;plan.reserve(m);
    for(unsigned j=0;j<m;++j){int a,r,v,p;input>>a>>r>>v>>p;plan.push_back({a-1,r*w+v,p});}
    assert(input.good()&&gate_lns::exact_valid(root,t,c,adj,plan));
    auto z=turn23::run(root,t,h,w,c,adj,plan,turn23::Clock::now()+std::chrono::seconds(7),arm,96);
    assert(gate_lns::exact_valid(root,t,c,adj,plan));
    turn23::report(z);
    std::cout<<plan.size()<<'\n';for(auto x:plan)std::cout<<x.crop+1<<' '<<x.cell/w<<' '<<x.cell%w<<' '<<x.start<<'\n';
}
