#define AHC045_UNIT
#include "../src/speed.cpp"
#include "../src/latent_exact_reference.inc"
#include <fstream>
#include <cstring>
using namespace std;
using Clock=certified_mst::Clock;
// Public-only fixed workload. Length-order examples built from public centres,
// not the true oracle. CPU benchmarks here are *not* quality evidence.
static void comparisons(Model& m,const vector<int>& q){
    vector<int> p(m.n);iota(p.begin(),p.end(),0);
    auto root=[&](int x){while(p[x]!=x)x=p[x];return x;};
    vector<pair<int,int>> edges;
    for(int i:q)for(int j:q)if(i<j)edges.emplace_back(int(m.length(i,j)),m.edge(i,j));
    sort(edges.begin(),edges.end());
    vector<vector<pair<int,int>>> adj(m.n);
    for(auto [len,id]:edges){
        const int u=id/m.n,v=id%m.n;
        if(root(u)==root(v))continue;
        p[root(u)]=root(v);adj[u].emplace_back(v,id);adj[v].emplace_back(u,id);
    }
    for(int u:q){
        vector<int> path;
        auto dfs=[&](auto&& rec,int x,int parent)->void{
            if(x>u&&path.size()>1)for(int e:path)m.inequalities.emplace_back(m.edge(u,x),e);
            for(auto [y,e]:adj[x])if(y!=parent){
                path.push_back(e);rec(rec,y,x);path.pop_back();
            }
        };
        dfs(dfs,u,-1);
    }
}
int main(){
    std::ios::sync_with_stdio(false);cin.tie(nullptr);
    string path;
    cout<<"file,l,observed,inequalities,particle_values,cost_values,original_panel_us,fast_panel_us,original_model_us,fast_model_us\n";
    int r=0;
    while(cin>>path){
        ifstream f(path);
        Model m;f>>m.n>>m.m>>m.budget>>m.limit>>m.width;
        m.sizes.resize(m.m);m.pos.resize(m.n);
        for(int& k:m.sizes)f>>k;
        for(auto& a:m.pos)f>>a.lx>>a.rx>>a.ly>>a.ry;
        assert(f.good());
        m.measure();auto parents=m.groups();
        vector<int> seen(m.n);
        auto u=iq045::plan<1>(m,parents,iq045::budget(m),seen,Clock::now(),Clock::time_point::max(),
            [&](const auto& q){comparisons(m,q);});
        using P=vector<vector<array<int,2>>>;
        P pa,pb;auto a=m,b=m;
        int t[4]{};
        for(int k=0;k<4;++k){
            int i=k^(r%2);
            auto st=Clock::now();
            if(i==0)reference_latent(a,&pa);
            if(i==1)latent(b,&pb);
            if(i==2)reference_latent(a);
            if(i==3)latent(b);
            t[i]=chrono::duration_cast<chrono::microseconds>(Clock::now()-st).count();
        }
        assert(pa.size()==8&&pb==pa&&a.cost==b.cost);
        assert(memcmp(a.cost.data(),b.cost.data(),a.cost.size()*sizeof(float))==0);
        assert(Clock::now()+chrono::milliseconds(120)<m.stop);
        cout<<path<<','<<m.limit<<','<<u.queried<<','<<m.inequalities.size()<<','<<pa.size()*m.n*2<<','<<m.n*(m.n-1)/2;
        for(int x:t)cout<<','<<x;
        cout<<endl;++r;
    }
}
