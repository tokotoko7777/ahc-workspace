#pragma GCC optimize("O3")
#include <bits/stdc++.h>
// Independent binary-heap all-pairs control. No native probe/estimator includes.
using namespace std;
using I64=int64_t;
constexpr int faraway=1'000'000'000;

struct SideData {
    bool connected;
    I64 distance_total;
};
struct Roads {
    int n,m,d,k;
    vector<array<int,3>> p;
    vector<int> labels;
    uint64_t relaxed=0,runs=0;
    explicit Roads(istream& a,istream& b){
        if(!(a>>n>>m>>d>>k))throw runtime_error("input header");
        assert(500<=n&&n<=1000&&500<=m&&m<=3000&&5<=d&&d<=30);
        const char* approval=getenv("AHC017_ROOT_STUDY_APPROVED_NATURAL");
        if(!approval||string(approval)!="reserved-root-study")throw runtime_error("no natural approval");
        p.resize(m);labels.resize(m);
        for(auto& z:p){
            if(!(a>>z[0]>>z[1]>>z[2]))throw runtime_error("edge");
            --z[0];--z[1];assert(0<=z[0]&&z[0]<z[1]&&z[1]<n&&0<z[2]&&z[2]<=1000000);
        }
        string marker;int iter,m0;
        if(!(b>>marker>>iter>>m0)||marker!="S"||iter!=1167||m0!=m)throw runtime_error("legacy snapshot");
        vector<int> sizes(d);
        for(auto& t:labels){
            if(!(b>>t))throw runtime_error("label");
            assert(0<=t&&t<d&&++sizes[t]<=k);
        }
    }
    auto daygraph(int a,int b,int day) const{
        vector<vector<pair<int,int>>> adj(n);
        for(int i=0;i<m;++i){
            int x=i==a?b:i==b?a:i;
            if(labels[x]==day)continue;
            auto[u,v,w]=p[i];adj[u].emplace_back(v,w);adj[v].emplace_back(u,w);
        }
        return adj;
    }
    bool reach(const vector<vector<pair<int,int>>>& adj) const {
        vector<int> stack{0};vector<uint8_t> seen(n);seen[0]=1;int count=1;
        while(!stack.empty()){
            int u=stack.back();stack.pop_back();
            for(auto[v,w]:adj[u])if(!seen[v]){seen[v]=1;stack.push_back(v);++count;}
        }
        return count==n;
    }
    I64 sum(const vector<vector<pair<int,int>>>& adj){
        vector<int> dist(n);
        I64 total=0;
        for(int s=0;s+1<n;++s){
            ++runs;
            priority_queue<pair<int,int>,vector<pair<int,int>>,greater<>> todo;
            fill(dist.begin(),dist.end(),faraway);dist[s]=0;todo.emplace(0,s);
            while(!todo.empty()){
                auto[w,u]=todo.top();todo.pop();
                if(w!=dist[u])continue;
                for(auto[v,len]:adj[u]){
                    ++relaxed;
                    if(w+len<dist[v]){dist[v]=w+len;todo.emplace(dist[v],v);}
                }
            }
            for(int v=s+1;v<n;++v){assert(dist[v]!=faraway);total+=dist[v];}
        }
        return total; // unordered; multiply by two after the differences.
    }
};
int main(int argc,char**argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    if(argc!=4)return 1;
    try {
        ifstream f(argv[1]),g(argv[2]),t(argv[3]);
        Roads r(f,g);
        int count;if(!(t>>count)||count!=12)return 2;
        vector<optional<I64>> memo(r.d);
        cout<<"id,a,b,layer,d0,d1,legal,truth\n";
        for(int i=0;i<count;++i){
            int a,b,layer;if(!(t>>a>>b>>layer))return 3;
            assert(0<=a&&a<r.m&&0<=b&&b<r.m&&a!=b);
            int da=r.labels[a],db=r.labels[b];assert(da!=db);
            auto x=r.daygraph(a,b,da),y=r.daygraph(a,b,db);
            const bool con_a=r.reach(x),con_b=r.reach(y);
            cout<<i<<','<<a<<','<<b<<','<<layer<<','<<da<<','<<db<<','<<int(con_a&&con_b)<<',';
            if(con_a&&con_b){
                auto reference=[&](int day){
                    if(!memo[day]){
                        auto z=r.daygraph(-1,-1,day);
                        assert(r.reach(z));memo[day]=r.sum(z);
                    }
                    return *memo[day];
                };
                cout<<2*(r.sum(x)+r.sum(y)-reference(da)-reference(db));
            }
            cout<<'\n';
        }
        cerr<<"phase=independent_binary_heap sssp="<<r.runs<<" adjacency_checks="<<r.relaxed<<'\n';
    } catch(const exception&e){cerr<<e.what()<<'\n';return 4;}
}
