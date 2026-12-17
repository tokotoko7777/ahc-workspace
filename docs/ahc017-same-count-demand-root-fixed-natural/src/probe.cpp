#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
using ll=long long;
using ui=uint32_t;
constexpr int INF=1'000'000'000;
struct Edge{int u,v,w;};
struct Arc{int v,w;};
using Adj=vector<vector<Arc>>;
struct Counter{ll sssp=0,checks=0,pops=0,push=0,bfs_scans=0,baseline_matrices=0;};
struct Graph{
    int n,m,D,K;
    vector<Edge> e;
    vector<pair<int,int>> xy;
    explicit Graph(istream& f){
        if(!(f>>n>>m>>D>>K))throw runtime_error("input header");
        assert(20<=n&&n<=1000&&m>0&&D>=3&&K>0);
        if(n>=500){
            const char* a=getenv("AHC017_ROOT_STUDY_APPROVED_NATURAL");
            if(!a||string(a)!="reserved-root-study")throw runtime_error("synthetic only");
        }
        e.resize(m);xy.resize(n);
        for(auto& [u,v,w]:e){if(!(f>>u>>v>>w))throw runtime_error("edge");--u;--v;assert(0<=u&&u<v&&v<n&&0<w&&w<=1000000);}
        for(auto& [x,y]:xy)if(!(f>>x>>y))throw runtime_error("xy");
    }
    Adj open(const vector<int>& tags,int day)const{
        Adj a(n);
        for(int i=0;i<m;++i)if(tags[i]!=day){
            auto[u,v,w]=e[i];a[u].push_back({v,w});a[v].push_back({u,w});
        }
        return a;
    }
};
struct Radix{
    array<vector<pair<ui,int>>,32> b;
    ui floor=0;int sz=0;
    void clear(){for(auto&v:b)v.clear();floor=0;sz=0;}
    void push(ui d,int u){
        assert(floor<=d);b[bit_width(d^floor)].emplace_back(d,u);++sz;
    }
    pair<ui,int> pop(){
        if(b[0].empty()){
            int i=1;while(b[i].empty())++i;
            ui w=UINT_MAX;
            for(auto[d,u]:b[i])w=min(w,d);
            floor=w;
            for(auto[d,u]:b[i])b[bit_width(d^floor)].emplace_back(d,u);
            b[i].clear();
        }
        auto p=b[0].back();b[0].pop_back();--sz;return p;
    }
};
struct Rows{
    Counter& s;Radix h;
    void run(const Adj& a,int u,ui* d){
        ++s.sssp;h.clear();
        fill_n(d,a.size(),INF);h.push(d[u]=0,u);++s.push;
        while(h.sz){
            auto[w,v]=h.pop();++s.pops;
            if(w!=d[v])continue;
            for(auto e:a[v]){
                ++s.checks;
                if(w+e.w<d[e.v]){h.push(d[e.v]=w+e.w,e.v);++s.push;}
            }
        }
    }
};
bool conn(const Adj& a,Counter& s){
    vector<bool> seen(a.size());vector<int> q{0};seen[0]=true;
    for(size_t i=0;i<q.size();++i)for(auto e:a[q[i]]){
        ++s.bfs_scans;
        if(!seen[e.v]){seen[e.v]=true;q.push_back(e.v);}
    }
    return q.size()==a.size();
}
vector<int> snapshot(istream& f,const Graph& g){
    string x;int step,m;
    if(!(f>>x>>step>>m))throw runtime_error("snapshot");
    assert(x=="S"&&step==1167&&m==g.m);
    vector<int> tag(m),count(g.D);
    for(int& t:tag){if(!(f>>t))throw runtime_error("assignment");assert(0<=t&&t<g.D&&++count[t]<=g.K);}
    // Native probe never reads old roots from the snapshot.
    return tag;
}
struct Event{int a,b,layer;};
vector<Event> tape(istream& f,const Graph& g,const vector<int>& s){
    int m;if(!(f>>m))throw runtime_error("tape");
    assert(m==12);vector<Event> t(m);set<pair<int,int>> distinct;
    for(auto& [a,b,l]:t){
        if(!(f>>a>>b>>l))throw runtime_error("event");
        assert(0<=a&&a<g.m&&0<=b&&b<g.m&&s[a]!=s[b]&&distinct.emplace(min(a,b),max(a,b)).second);
        assert(l==0||l==1);
    }
    assert(count_if(t.begin(),t.end(),[](auto p){return p.layer==0;})==6);
    return t;
}
using Arms=array<array<pair<int,int>,20>,4>;
Arms roots(istream& f,int n){
    Arms r;
    for(auto& a:r){
        int sum=0;set<int> seen;
        for(auto& [u,w]:a){if(!(f>>u>>w))throw runtime_error("roots");assert(0<=u&&u<n&&w>0&&seen.insert(u).second);sum+=w;}
        assert(sum==n);
    }
    return r;
}
struct Change {
    int d0,d1;Adj a,b;bool valid;
};
Change put_swap(const Graph& g,vector<int>& s,Event e,Counter& W){
    int x=s[e.a],y=s[e.b];swap(s[e.a],s[e.b]);
    auto a=g.open(s,x),b=g.open(s,y);
    swap(s[e.a],s[e.b]);
    const bool c0=conn(a,W),c1=conn(b,W);
    return {x,y,move(a),move(b),c0&&c1};
}
void diagnostic(const string& mode,const Counter& s){
    cerr<<"phase="<<mode<<" sssp="<<s.sssp<<" adjacency_checks="<<s.checks<<" push="<<s.push<<" pop="<<s.pops
        <<" bfs_scans="<<s.bfs_scans<<" baseline_matrices_loaded="<<s.baseline_matrices<<'\n';
}
void prediction(const Graph& g,vector<int>& tags,const vector<Event>& t,const Arms& r){
    cout<<"id,a,b,layer,d0,d1,legal,A,Arot,B,C\n";
    Counter c;Rows rows{c};
    vector<unordered_map<int,ll>> cache(g.D);
    vector<optional<Adj>> baseline(g.D);
    vector<ui> d(g.n);
    auto sum=[&](const Adj& x,int u){
        rows.run(x,u,d.data());
        ll z=0;for(ui w:d){assert(w!=INF);z+=w;}return z;
    };
    auto old=[&](int p,int u){
        if(cache[p].contains(u))return cache[p][u];
        if(!baseline[p])baseline[p]=g.open(tags,p);
        return cache[p][u]=sum(*baseline[p],u);
    };
    for(size_t i=0;i<t.size();++i){
        const auto e=t[i];
        auto x=put_swap(g,tags,e,c);
        cout<<i<<','<<e.a<<','<<e.b<<','<<e.layer<<','<<x.d0<<','<<x.d1<<','<<int(x.valid);
        if(!x.valid){cout<<",,,,\n";continue;}
        // Reuse overlapping representative IDs across arms; every arm still has
        // exactly 20 weighted origins, and shared receipt work is explicit.
        unordered_map<int,ll> delta;
        for(const auto& a:r){
            ll acc=0;
            for(auto [u,w]:a){
                if(!delta.contains(u)){
                    delta[u]=sum(x.a,u)-old(x.d0,u)+sum(x.b,u)-old(x.d1,u);
                }
                acc+=ll(w)*delta[u];
            }
            cout<<','<<acc;
        }
        cout<<'\n';
    }
    // Never computes a full N×N matrix in this mode.
    assert(c.baseline_matrices==0 && c.sssp<=4*80*int(t.size()));
    diagnostic("prediction",c);
}
int median2(vector<int> v){
    sort(v.begin(),v.end());return v[(v.size()-1)/2]+v[v.size()/2];
}
void truth(const Graph& g,vector<int>& tags,const vector<Event>& t){
    cout<<"id,a,b,layer,d0,d1,legal,truth,near_noncut,near_cut,mid_noncut,mid_cut,far_noncut,far_cut\n";
    Counter c;Rows rows{c};int n=g.n;
    vector<ui> d(n);
    vector<pair<ui,int>> od;od.reserve(n*(n-1)/2);
    auto f=g.open(tags,-1);
    for(int a=0;a+1<n;++a){
        rows.run(f,a,d.data());
        for(int b=a+1;b<n;++b){assert(d[b]!=INF);od.emplace_back(d[b],a*n+b);}
    }
    sort(od.begin(),od.end());vector<uint8_t> classes(n*n,255);
    vector<int> xx,yy;for(auto[x,y]:g.xy){xx.push_back(x);yy.push_back(y);}
    const int cx=median2(xx),cy=median2(yy);
    for(size_t k=0;k<od.size();++k){
        int i=od[k].second,a=i/n,b=i%n;auto[x0,y0]=g.xy[a];auto[x1,y1]=g.xy[b];
        const bool cross=(2*x0<=cx)!=(2*x1<=cx)||(2*y0<=cy)!=(2*y1<=cy);
        int band=k<od.size()/3?0:k<(2*od.size())/3?1:2;
        classes[i]=uint8_t(2*band+cross);
    }
    vector<vector<ui>> before(g.D);
    auto base=[&](int day)->const vector<ui>&{
        if(before[day].empty()){
            ++c.baseline_matrices;
            auto a=g.open(tags,day);
            auto& b=before[day];b.assign(size_t(n)*n,INF);
            for(int u=0;u+1<n;++u)rows.run(a,u,b.data()+u*n);
        }
        return before[day];
    };
    for(size_t i=0;i<t.size();++i){
        const auto e=t[i];auto x=put_swap(g,tags,e,c);
        cout<<i<<','<<e.a<<','<<e.b<<','<<e.layer<<','<<x.d0<<','<<x.d1<<','<<int(x.valid);
        if(!x.valid){cout<<",,,,,,,\n";continue;}
        array<ll,6> part{};
        auto consume=[&](int day,const Adj& after){
            auto& b=base(day);
            for(int u=0;u+1<n;++u){
                rows.run(after,u,d.data());
                for(int v=u+1;v<n;++v){
                    const size_t j=u*n+v;
                    assert(d[v]!=INF&&b[j]!=INF&&classes[j]<6);
                    part[classes[j]]+=2*(ll(d[v])-ll(b[j]));
                }
            }
        };
        consume(x.d0,x.a);consume(x.d1,x.b);
        cout<<','<<accumulate(part.begin(),part.end(),0LL);
        for(ll a:part)cout<<','<<a;
        cout<<'\n';
    }
    assert(c.sssp<=(1+4*int(t.size()))*n);
    assert(c.checks<=ll(1+4*int(t.size()))*n*2*g.m);
    diagnostic("truth",c);
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    try{
        if(argc<5)return 1;
        string mode=argv[1];
        ifstream f(argv[2]),s(argv[3]),a(argv[4]);
        Graph g(f);
        auto x=snapshot(s,g);auto t=tape(a,g,x);
        if(mode=="predict"&&argc==6){ifstream w(argv[5]);prediction(g,x,t,roots(w,g.n));return 0;}
        if(mode=="truth"&&argc==5){truth(g,x,t);return 0;}
        return 1;
    }catch(exception& e){cerr<<e.what()<<'\n';return 2;}
}
