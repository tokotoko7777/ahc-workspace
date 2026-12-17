#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <queue>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
using namespace std;

using LL=long long;
using Bits=uint64_t;
using I128=__int128_t;
constexpr int INF=1000000000;
Bits bit(int z){assert(0<=z&&z<63);return Bits(1)<<z;}

struct Edge{int u,v,w,d;};
struct Work{int rows=0;LL scans=0;};
struct Row{vector<int> dist,pred,order;};
struct Toy {
    string name;
    int n=0,d=0,k=0,a=0,b=0,back=0,slots=0;
    vector<Edge> edges;
    vector<int> pool;
    array<vector<int>,2> roots;
};
string items(vector<int> const& xs) {
    string ret;
    for(int x:xs){if(!ret.empty())ret+=','; ret+=to_string(x);}
    return ret.empty()?"-":ret;
}
struct Graph {
    Toy const& q;
    vector<vector<pair<int,int>>> adj;
    explicit Graph(Toy const& in):q(in),adj(in.n){
        for(int e=0;e<int(in.edges.size());++e){
            auto [u,v,w,d]=in.edges[e];
            assert(0<=u&&u<in.n&&0<=v&&v<in.n&&u!=v&&w>0&&LL(w)*(in.n-1)<INF&&0<=d&&d<in.d);
            adj[u].emplace_back(v,e); adj[v].emplace_back(u,e);
        }
    }
    Row dijkstra(int src,vector<char> const& closed,Work& cost)const{
        Row r; r.dist.assign(q.n,INF);r.pred.assign(q.n,-1);
        ++cost.rows;
        priority_queue<pair<int,int>,vector<pair<int,int>>,greater<>> pq;
        r.dist[src]=0;pq.emplace(0,src);
        while(!pq.empty()){
            auto [d,u]=pq.top();pq.pop();if(d!=r.dist[u])continue;
            r.order.push_back(u);
            for(auto [v,e]:adj[u]){
                ++cost.scans;
                if(closed[e])continue;
                int nd=d+q.edges[e].w;
                if(nd<r.dist[v]){
                    r.dist[v]=nd;r.pred[v]=e;
                    pq.emplace(nd,v);
                }
            }
        }
        return r;
    }
    vector<char> day(int d)const{
        vector<char> v(q.edges.size(),false);
        for(int e=0;e<int(q.edges.size());++e)if(q.edges[e].d==d)v[e]=true;
        return v;
    }
    pair<LL,bool> total(vector<char> const& closed,Work& cost)const{
        LL s=0;bool conn=true;
        for(int i=0;i<q.n;++i){
            auto r=dijkstra(i,closed,cost);
            for(int d:r.dist){s+=d;conn&=(d<INF);}
        }
        return {s,conn};
    }
    LL samples(vector<char> const& closed,vector<int> const& roots,Work& cost)const{
        LL s=0;
        for(int i:roots){
            assert(0<=i&&i<q.n);
            for(int z:dijkstra(i,closed,cost).dist)s+=z;
        }
        return s;
    }
};
struct Root {
    Row row;
    vector<char> old_path_ok,tight_ok;
};
struct Cert {
    LL lower=0,pairs=0;
    Bits src=0,dst=0;
    int sorted_items=0,sort_comparisons=0,search_steps=0;
};
Cert certificate(Root const& ru,Root const& rv,int edgeLen,int mode){
    auto keep=[&](Root const& r,int i){
        return mode==0 || (mode==1?r.old_path_ok[i]:r.tight_ok[i]);
    };
    Cert c;
    vector<pair<LL,int>> col;
    for(int v=0;v<int(ru.row.dist.size());++v){
        if(keep(rv,v))col.emplace_back(LL(ru.row.dist[v])-rv.row.dist[v]-edgeLen,v);
    }
    c.sorted_items=int(col.size());
    sort(col.begin(),col.end(),[&](auto x,auto y){++c.sort_comparisons;return x<y;});
    vector<LL> p(1,0);
    for(auto [value,_]:col)p.push_back(p.back()+value);
    LL minA=numeric_limits<LL>::max();
    for(int s=0;s<int(ru.row.dist.size());++s){
        if(!keep(ru,s))continue;
        LL a=LL(2)*ru.row.dist[s];minA=min(minA,a);
        size_t l=0,r=col.size();
        while(l<r){
            ++c.search_steps;
            auto m=(l+r)/2;
            if(col[m].first<=a)l=m+1;else r=m;
        }
        LL ct=LL(col.size()-l);
        if(ct>0)c.src|=bit(s);
        c.pairs+=ct;c.lower+=p.back()-p[l]-a*ct;
    }
    if(minA!=numeric_limits<LL>::max())
        for(auto [value,t]:col)if(value>minA)c.dst|=bit(t);
    assert(c.lower>=0 && (c.src&c.dst)==0);
    return c;
}
bool overlap(Cert const& a,Cert const& b){
    return ((a.src&b.src)&&(a.dst&b.dst))||((a.src&b.dst)&&(a.dst&b.src));
}
LL score(Toy const& q,LL raw){
    LL de=LL(q.d)*q.n*(q.n-1);
    assert(raw>=0);return LL((I128(2000)*raw+de)/(2*de));
}
struct Candidate {
    int e=0;
    LL old_proxy=0,gap=0;
    array<array<Cert,2>,3> c;
    int canonical_dir()const{return c[1][0].lower>=c[1][1].lower?0:1;}
    Cert const& canonical()const{return c[1][canonical_dir()];}
};

void run(Toy const& q){
    assert(2<=q.n&&q.n<=40 && q.a!=q.b && 0<=q.a&&q.a<q.d&&0<=q.b&&q.b<q.d);
    assert(q.slots>0&&q.slots<=int(q.pool.size()));
    Graph g(q);
    assert(q.edges.at(q.back).d==q.b);
    auto ha=g.day(q.a),hb=g.day(q.b);
    vector<char> flex(q.edges.size(),false),full(q.edges.size(),false);
    for(int e:q.pool){assert(q.edges.at(e).d==q.a&&!flex[e]);flex[e]=true;}
    Work baseline, endpoints, oldSamples;
    auto [s0,connected]=g.total(full,baseline);assert(connected);
    LL raw=0;
    array<LL,2> oldAbs{};
    for(int d=0;d<q.d;++d){
        auto co=g.day(d);
        assert(count(co.begin(),co.end(),true)<=q.k);
        auto [length,ok]=g.total(co,baseline);assert(ok);
        LL val=length-s0;assert(val>=0);
        raw+=val;
        if(d==q.a)oldAbs[0]=val;
        if(d==q.b)oldAbs[1]=val;
    }
    LL unchanged=raw-oldAbs[0]-oldAbs[1];
    LL oldProxy=g.samples(ha,q.roots[0],oldSamples)+g.samples(hb,q.roots[1],oldSamples);
    auto swapped=[&](int e){
        array<vector<char>,2> state{ha,hb};
        state[0][e]=false;state[0][q.back]=true;
        state[1][e]=true;state[1][q.back]=false;
        return state;
    };
    map<int,Root> tape;
    LL parent_steps=0,dag_scans=0;
    auto get=[&](int r)->Root const&{
        if(tape.contains(r))return tape.at(r);
        Root t;t.row=g.dijkstra(r,ha,endpoints);
        t.old_path_ok.assign(q.n,false);t.tight_ok.assign(q.n,false);
        t.old_path_ok[r]=true;t.tight_ok[r]=true;
        assert(int(t.row.order.size())==q.n);
        for(int u:t.row.order){
            if(u==r)continue;
            const int edge=t.row.pred[u];auto [x,y,w,d]=q.edges[edge];(void)w;(void)d;
            int p=x==u?y:x;assert(!ha[edge]&&t.row.dist[p]<t.row.dist[u]);
            t.old_path_ok[u]=edge!=q.back&&t.old_path_ok[p];++parent_steps;
        }
        // Known-distance alternatives in the old graph after removing T only.
        for(int u:t.row.order)if(t.tight_ok[u]){
            for(auto [v,e]:g.adj[u]){
                ++dag_scans;
                if(e!=q.back&&!ha[e]&&t.row.dist[u]+q.edges[e].w==t.row.dist[v])t.tight_ok[v]=true;
            }
        }
        for(int v=0;v<q.n;++v){
            assert(!t.old_path_ok[v]||t.tight_ok[v]);
            // Canonical state 0 = unknown, 1 = proven old tree survives.
            // Audited state 2 = same-length alternative, 3 = no same length in old minus T.
            int pre=t.old_path_ok[v]?1:0;
            int final=pre==1?1:t.tight_ok[v]?2:3;
            cout<<"T\t"<<q.name<<'\t'<<r<<'\t'<<v<<'\t'<<t.row.dist[v]<<'\t'<<t.row.pred[v]<<'\t'<<pre<<'\t'<<final<<'\n';
        }
        return tape.emplace(r,std::move(t)).first->second;
    };
    vector<Candidate> cand;
    for(int e:q.pool){
        auto change=swapped(e);
        Candidate c;c.e=e;
        c.old_proxy=g.samples(change[0],q.roots[0],oldSamples)+g.samples(change[1],q.roots[1],oldSamples)-oldProxy;
        auto [u,v,w,d]=q.edges[e];(void)d;
        auto const& ru=get(u);auto const& rv=get(v);
        c.gap=ru.row.dist[v]-w;
        for(int mode=0;mode<3;++mode){
            c.c[mode]={certificate(ru,rv,w,mode),certificate(rv,ru,w,mode)};
            for(int dir=0;dir<2;++dir){
                auto const& p=c.c[mode][dir];
                cout<<"P\t"<<q.name<<'\t'<<e<<'\t'<<mode<<'\t'<<dir<<'\t'<<p.lower*2
                    <<'\t'<<p.pairs<<'\t'<<p.src<<'\t'<<p.dst<<'\t'<<p.sorted_items
                    <<'\t'<<p.sort_comparisons<<'\t'<<p.search_steps<<'\n';
            }
        }
        cout<<"E\t"<<q.name<<'\t'<<e<<'\t'<<c.old_proxy<<'\t'<<c.gap<<'\t'<<c.canonical_dir()<<'\n';
        cand.push_back(std::move(c));
    }
    vector<int> ar,br,cr;
    for(int i=0;i<int(cand.size());++i){ar.push_back(i);br.push_back(i);cr.push_back(i);}
    sort(ar.begin(),ar.end(),[&](int i,int j){
        return make_pair(cand[i].old_proxy,cand[i].e)<make_pair(cand[j].old_proxy,cand[j].e);
    });
    sort(br.begin(),br.end(),[&](int i,int j){
        return make_pair(-cand[i].gap,cand[i].e)<make_pair(-cand[j].gap,cand[j].e);
    });
    sort(cr.begin(),cr.end(),[&](int i,int j){
        return make_pair(-cand[i].canonical().lower,cand[i].e)<make_pair(-cand[j].canonical().lower,cand[j].e);
    });
    vector<int> diverse,skips,fills;
    int boundChecks=0;
    for(int i:cr){
        if(int(diverse.size())==q.slots)break;
        if(cand[i].canonical().lower<=0)continue;
        bool hit=false;
        for(int j:diverse){
            ++boundChecks;
            if(overlap(cand[i].canonical(),cand[j].canonical())){hit=true;break;}
        }
        if(hit){skips.push_back(cand[i].e);continue;}
        diverse.push_back(i);
    }
    for(int i:ar){
        if(int(diverse.size())==q.slots)break;
        if(find(diverse.begin(),diverse.end(),i)==diverse.end()){
            fills.push_back(cand[i].e);
            diverse.push_back(i);
        }
    }
    assert(int(diverse.size())==q.slots);
    const auto as_edges=[&](vector<int> const& ids){
        vector<int> out;for(int i:ids)out.push_back(cand[i].e);return out;
    };
    cout<<"D\t"<<q.name<<'\t'<<items(as_edges(cr))<<'\t'<<items(skips)<<'\t'<<items(fills)<<'\t'<<boundChecks<<'\n';
    auto exact_arm=[&](string const& label,vector<int> order){
        order.resize(q.slots);
        cout<<"W\t"<<q.name<<'\t'<<label<<'\t'<<items(as_edges(order))<<'\n';
        Work exact;
        int chosen=-1;LL val=raw,pts=score(q,raw);
        for(int i:order){
            const int e=cand[i].e;
            auto co=swapped(e);
            assert(count(co[0].begin(),co[0].end(),true)<=q.k && count(co[1].begin(),co[1].end(),true)<=q.k);
            auto [a,ok0]=g.total(co[0],exact);auto [b,ok1]=g.total(co[1],exact);
            LL da=a-s0-oldAbs[0],db=b-s0-oldAbs[1];
            LL now=unchanged+a+b-2*s0, p=score(q,now);
            cout<<"L\t"<<q.name<<'\t'<<label<<'\t'<<e<<'\t'<<da<<'\t'<<db
                <<'\t'<<now<<'\t'<<p<<'\t'<<(ok0&&ok1)<<'\n';
            if(ok0&&ok1 && (p<pts || (p==pts && chosen>=0 && make_pair(now,e)<make_pair(val,chosen)))){
                chosen=e;val=now;pts=p;
            }
        }
        cout<<"R\t"<<q.name<<'\t'<<label<<'\t'<<chosen<<'\t'<<val<<'\t'<<pts
            <<'\t'<<order.size()<<'\t'<<exact.rows<<'\t'<<exact.scans<<'\n';
    };
    exact_arm("Aold",ar);exact_arm("Bgap",br);exact_arm("Hshadow",ar);exact_arm("Crect",diverse);
    cout<<"M\t"<<q.name<<'\t'<<raw<<'\t'<<score(q,raw)<<'\t'<<oldAbs[0]<<'\t'<<oldAbs[1]
        <<'\t'<<unchanged<<'\t'<<baseline.rows<<'\t'<<baseline.scans
        <<'\t'<<endpoints.rows<<'\t'<<endpoints.scans<<'\t'<<oldSamples.rows<<'\t'<<oldSamples.scans
        <<'\t'<<parent_steps<<'\t'<<dag_scans<<'\n';
}

int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    int n=0;if(!(cin>>n)||n<=0)return 2;
    for(int c=0;c<n;++c){
        Toy q;int m=0,p=0;
        if(!(cin>>q.name>>q.n>>q.d>>q.k>>q.a>>q.b>>q.back>>q.slots>>m>>p)||m<=0||p<=0)return 3;
        for(int e=0;e<m;++e){Edge x{};if(!(cin>>x.u>>x.v>>x.w>>x.d))return 4;q.edges.push_back(x);}
        for(int e=0;e<p;++e){int i=0;if(!(cin>>i))return 5;q.pool.push_back(i);}
        for(auto& v:q.roots){
            int s=0;if(!(cin>>s)||s<1)return 6;
            for(int i=0;i<s;++i){int x=0;if(!(cin>>x))return 7;v.push_back(x);}
        }
        run(q);
    }
    string extra;if(cin>>extra)return 8;
}
