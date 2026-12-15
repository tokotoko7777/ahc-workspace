#define AHC023_GATE_TEST_ONLY
#include "hot_phase.cpp"
using namespace std;
using namespace gate_lns;
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    int t,h,w,z;if(!(cin>>t>>h>>w>>z))return 1;
    int root=z*w,n=h*w;
    vector<vector<int>> graph(n);
    auto edge=[&](int a,int b){graph[a].push_back(b);graph[b].push_back(a);};
    for(int i=0;i<h-1;++i){
        string s;cin>>s;
        for(int j=0;j<w;++j)if(s[j]=='0')edge(i*w+j,(i+1)*w+j);
    }
    for(int i=0;i<h;++i){
        string s;cin>>s;
        for(int j=0;j+1<w;++j)if(s[j]=='0')edge(i*w+j,i*w+j+1);
    }
    int k;cin>>k;
    vector<Crop> crop(k);
    for(auto& x:crop)cin>>x.start>>x.end;
    int N;cin>>N;
    vector<Task> task;
    while(N--){
        int q,x,y,p;cin>>q>>x>>y>>p;task.push_back({q-1,x*w+y,p});
    }
    assert(exact_valid(root,t,crop,graph,task));
    vector<int> bfs{root},par(n,-2);par[root]=-1;
    for(int i=0;i<(int)bfs.size();++i)for(int u:graph[bfs[i]])if(par[u]==-2){
        par[u]=bfs[i];bfs.push_back(u);
    }
    PhaseAccess real(t,root,crop,graph,task);
    LocalMeter meter;
    const auto a=Clock::now();real.joint(task,par,Clock::time_point::max(),meter,96);
    const auto b=Clock::now();
    int sum=0;for(auto x:task)sum+=crop[x.crop].end-crop[x.crop].start+1;
    assert(exact_valid(root,t,crop,graph,task));
    cout<<task.size()<<'\n';
    for(auto x:task)cout<<x.crop+1<<' '<<x.cell/w<<' '<<x.cell%w<<' '<<x.start<<'\n';
    cerr<<"fixed_us="<<chrono::duration_cast<chrono::microseconds>(b-a).count()<<" frames="<<meter.frames
     <<" proposals="<<meter.proposals<<" gain="<<meter.gain<<" accepted="<<meter.accepted<<" area="<<sum<<'\n';
}
