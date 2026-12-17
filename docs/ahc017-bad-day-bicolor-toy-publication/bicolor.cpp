#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
using namespace std;
using LL = long long;
using Mask = unsigned;
using Wide = __int128_t;
constexpr int INF = 1000000000;
constexpr int COMPLETE = -1;
constexpr int LEAF_QUOTA = 2;

struct Road { int u,v,w,day; };
struct Input {
    string name; int n,d,k; array<int,2> day{};
    vector<Road> edge; vector<int> work;
    array<vector<int>,2> roots;
};
struct Graph {
    vector<vector<pair<int,int>>> adj;
    vector<Road> const& edge;
    explicit Graph(Input const& t): adj(t.n), edge(t.edge) {
        for (int e=0;e<int(edge.size());++e) {
            auto const& [u,v,w,day]=edge[e]; (void)w; (void)day;
            adj[u].emplace_back(v,e); adj[v].emplace_back(u,e);
        }
    }
    vector<int> distance(int src, vector<char> const& closed) const {
        vector<int> ds(adj.size(),INF);
        priority_queue<pair<int,int>, vector<pair<int,int>>, greater<>> pq;
        ds[src]=0; pq.emplace(0,src);
        while (!pq.empty()) {
            auto [di,u]=pq.top(); pq.pop();
            if (di!=ds[u]) continue;
            for (auto [v,e]:adj[u]) if (!closed[e]) {
                int nd=di+edge[e].w;
                if (nd<ds[v]) { ds[v]=nd; pq.emplace(nd,v); }
            }
        }
        return ds;
    }
    bool reachable(int src, int goal, vector<char> const& closed) const {
        vector<char> visited(adj.size(),false);
        vector<int> q(1,src); visited[src]=true;
        for (size_t i=0;i<q.size();++i) {
            int u=q[i];
            if (u==goal) return true;
            for (auto [v,e]:adj[u]) if (!closed[e] && !visited[v]) {
                visited[v]=true; q.push_back(v);
            }
        }
        return goal<0 && q.size()==adj.size();
    }
};
LL den(int n, int d) { return LL(d)*n*(n-1); }
LL round_score(LL raw, int n, int d) {
    LL q=den(n,d); assert(raw>=0 && q>0);
    return LL((Wide(2000)*raw+q)/(Wide(2)*q));
}
LL bound_cap(LL score, int n, int d) {
    assert(score>=0);
    auto ret=((Wide(2)*score+1)*den(n,d)-1)/2000;
    if (ret>numeric_limits<LL>::max()) throw overflow_error("bound cap");
    return LL(ret);
}
int pop(Mask m) { return std::popcount(m); }
string list(vector<int> const& xs) {
    if(xs.empty()) return "-";
    string s;
    for(int x:xs) { if(!s.empty()) s+=','; s+=to_string(x); }
    return s;
}
struct Result {
    Mask selected=0;
    LL raw=0, points=0, bestRaw=0, bestPoints=0;
    vector<int> rawOpt, roundedOpt;
    int exact=0, samp=0, bound=0, bridges=0, capacity=0, counts=0, guard=0, reach=0;
    bool complete=true;
};

struct Check {
    Input const& t;
    Graph g;
    Mask full=0, oldA=0;
    array<int,2> fixedSize{}, oldCount{};
    vector<vector<int>> orig;
    array<vector<char>,2> fix;
    array<vector<vector<int>>,2> baseDistances;
    array<LL,2> baseLoss{}, oldLocal{};
    array<vector<LL>,2> price;
    vector<int> order;
    LL other=0,oldRaw=0,oldScore=0;
    int preOriginal=0,preOpen=0,preFixed=0,preOrder=0;
    int nw() const { return int(t.work.size()); }
    explicit Check(Input const& x): t(x),g(x) {
        assert(1<=nw()&&nw()<=6 && t.day[0]!=t.day[1] && t.n>=2 && t.d>=2 && t.k>=1);
        const int m=int(t.edge.size());
        full=(1u<<nw())-1;
        vector<char> around(m,false), none(m,false);
        for(int j=0;j<nw();++j){
            int e=t.work[j];
            assert(0<=e&&e<m&&!around[e]);
            around[e]=true;
            int d=t.edge[e].day;
            assert(d==t.day[0]||d==t.day[1]);
            if(d==t.day[0]) oldA|=1u<<j;
        }
        oldCount={pop(oldA),nw()-pop(oldA)};
        for(auto const& r:t.edge){
            assert(0<=r.u&&r.u<t.n&&0<=r.v&&r.v<t.n&&r.u!=r.v);
            assert(1<=r.w&&LL(r.w)*(t.n-1)<INF);
            assert(0<=r.day&&r.day<t.d);
        }
        orig=all_paths(none,preOriginal);
        bool original_ok=g.reachable(0,-1,none);
        assert(original_ok);
        for(int d=0;d<t.d;++d){
            vector<char> co(m,false);
            int size=0;
            for(int i=0;i<m;++i) if(t.edge[i].day==d){co[i]=true;++size;}
            assert(size<=t.k && g.reachable(0,-1,co));
            LL result=loss(all_paths(co,preFixed));
            if(d==t.day[0]) oldLocal[0]=result;
            else if(d==t.day[1]) oldLocal[1]=result;
            else other+=result;
        }
        for(int side=0;side<2;++side){
            fix[side].assign(m,false);
            for(int i=0;i<m;++i) if(t.edge[i].day==t.day[side]&&!around[i]){
                fix[side][i]=true; ++fixedSize[side];
            }
            vector<char> seen(t.n,false);
            for(int q:t.roots[side]){
                assert(0<=q&&q<t.n&&!seen[q]);
                seen[q]=true;
            }
            assert(g.reachable(0,-1,fix[side]));
            baseDistances[side]=all_paths(fix[side],preOpen);
            baseLoss[side]=loss(baseDistances[side]);
        }
        oldRaw=other+oldLocal[0]+oldLocal[1];
        oldScore=round_score(oldRaw,t.n,t.d);
        for(int side=0;side<2;++side)
            for(int j=0;j<nw();++j)
                price[side].push_back(increase(side,1u<<j,preOrder));
        order.resize(nw());
        for(int j=0;j<nw();++j)order[j]=j;
        stable_sort(order.begin(),order.end(),[&](int i,int j){
            return llabs(price[0][i]-price[1][i])>llabs(price[0][j]-price[1][j]);
        });
    }
    vector<vector<int>> all_paths(vector<char> const& closed, int& counter) const {
        vector<vector<int>> out;
        for(int i=0;i<t.n;++i) {
            out.push_back(g.distance(i,closed));
            ++counter;
        }
        return out;
    }
    LL loss(vector<vector<int>> const& dist) const {
        LL sum=0;
        for(int i=0;i<t.n;++i) for(int j=0;j<t.n;++j) {
            auto z=dist[i][j]-orig[i][j];
            assert(z>=0);
            sum+=z;
        }
        return sum;
    }
    vector<char> closures(int side, Mask mask) const {
        auto co=fix[side];
        for(int j=0;j<nw();++j) if(mask&(1u<<j)) co[t.work[j]]=true;
        return co;
    }
    LL increase(int side, Mask mask, int& counter) const {
        LL sum=0; auto co=closures(side,mask);
        for(int root:t.roots[side]){
            auto row=g.distance(root,co); ++counter;
            for(int j=0;j<t.n;++j){
                auto z=row[j]-baseDistances[side][root][j];
                assert(z>=0); sum+=z;
            }
        }
        return sum;
    }
    pair<LL,LL> local(Mask a) const {
        int x=0;
        auto r=loss(all_paths(closures(0,a),x));
        auto s=loss(all_paths(closures(1,full^a),x));
        assert(x==2*t.n);
        return {r,s};
    }
    LL cheap(Mask a) const {
        LL p=0;
        for(int j=0;j<nw();++j) p+=price[(a&(1u<<j))?0:1][j];
        return p;
    }
    Result initial() const {
        Result r; r.selected=oldA; r.raw=r.bestRaw=oldRaw; r.points=r.bestPoints=oldScore;
        r.rawOpt={int(oldA)}; r.roundedOpt={int(oldA)};
        return r;
    }
    void leaf(Result& r, string const& label, int cap, Mask a) const {
        assert(a!=oldA);
        auto [ra,rb]=local(a);
        LL raw=other+ra+rb, score=round_score(raw,t.n,t.d);
        ++r.exact;
        cout<<"L\t"<<t.name<<'\t'<<label<<'\t'<<cap<<'\t'<<a<<'\t'
            <<ra<<'\t'<<rb<<'\t'<<raw<<'\t'<<score<<'\n';
        if(raw<r.bestRaw){r.bestRaw=raw;r.rawOpt.clear();}
        if(raw==r.bestRaw)r.rawOpt.push_back(int(a));
        if(score<r.bestPoints){r.bestPoints=score;r.roundedOpt.clear();}
        if(score==r.bestPoints)r.roundedOpt.push_back(int(a));
        if(score<r.points ||
           (score==r.points && r.selected!=oldA && make_pair(raw,a)<make_pair(r.raw,r.selected))){
            r.selected=a; r.raw=raw; r.points=score;
        }
    }
    void node(Result const& r,string const& label,int cap,int depth,Mask a,Mask b,
              string const& kind,LL lower=-1) const {
        cout<<"N\t"<<t.name<<'\t'<<label<<'\t'<<cap<<'\t'<<depth<<'\t'
            <<a<<'\t'<<b<<'\t'<<kind<<'\t'<<lower<<'\t'<<r.points<<'\t'
            <<bound_cap(r.points,t.n,t.d)<<'\n';
    }
    Result ordered(bool four,string const& label,int cap) const {
        Result r=initial();
        vector<int> v;
        for(Mask a=0;a<=full;++a) {
            if(pop(a)!=oldCount[0]) continue;
            if(four&&pop(a^oldA)>4) continue;
            v.push_back(int(a));
        }
        sort(v.begin(),v.end(),[&](int a,int b){
            return make_pair(cheap(Mask(a)),a)<make_pair(cheap(Mask(b)),b);
        });
        cout<<"O\t"<<t.name<<'\t'<<label<<'\t'<<cap<<'\t'<<list(v)<<'\n';
        for (int z:v) {
            Mask a=Mask(z);
            if(a==oldA) continue;
            auto c0=closures(0,a),c1=closures(1,full^a);
            r.reach+=2;
            bool f0=g.reachable(0,-1,c0),f1=g.reachable(0,-1,c1);
            if(!f0||!f1)continue;
            if(cap>=0&&r.exact==cap){r.complete=false;break;}
            leaf(r,label,cap,a);
        }
        return r;
    }
    Result branch(bool scoreBound,string const& label,int cap) const {
        Result r=initial();
        auto dfs=[&](auto&& self,int depth,Mask a,Mask b,LL xa,LL xb)->void{
            LL L=scoreBound?other+baseLoss[0]+baseLoss[1]+xa+xb:-1;
            if(scoreBound&&L>bound_cap(r.points,t.n,t.d)){
                ++r.bound; node(r,label,cap,depth,a,b,"bound",L); return;
            }
            if(depth==nw()){
                assert((a|b)==full);
                if(a==oldA){node(r,label,cap,depth,a,b,"old",L);return;}
                if(cap>=0&&r.exact==cap){
                    node(r,label,cap,depth,a,b,"stop",L);r.complete=false;return;
                }
                node(r,label,cap,depth,a,b,"leaf",L);
                leaf(r,label,cap,a);return;
            }
            node(r,label,cap,depth,a,b,"visit",L);
            int j=order[depth],first=price[0][j]<=price[1][j]?0:1;
            for(int i=0;i<2&&r.complete;++i){
                int s=first^i;
                Mask na=a,nb=b,bit=1u<<j;
                assert(((a|b)&bit)==0);
                if(s==0)na|=bit; else nb|=bit;
                array<int,2> nn{pop(na),pop(nb)};
                int rest=nw()-depth-1;
                int ca=t.k-fixedSize[0]-nn[0], cb=t.k-fixedSize[1]-nn[1];
                if(ca<0||cb<0||rest>ca+cb){
                    ++r.capacity;node(r,label,cap,depth+1,na,nb,"capacity");continue;
                }
                if(nn[0]>oldCount[0]||nn[1]>oldCount[1]||
                   nn[0]+rest<oldCount[0]||nn[1]+rest<oldCount[1]){
                    ++r.counts;node(r,label,cap,depth+1,na,nb,"old_count");continue;
                }
                auto co=closures(s,s==0?na:nb);
                auto [u,v,w,d]=t.edge[t.work[j]];(void)w;(void)d;
                ++r.bridges;
                if(!g.reachable(u,v,co)){
                    ++r.guard;node(r,label,cap,depth+1,na,nb,"bridge");continue;
                }
                LL ya=xa,yb=xb;
                if(scoreBound){
                    if(s==0)ya=increase(0,na,r.samp); else yb=increase(1,nb,r.samp);
                    assert(ya>=xa&&yb>=xb);
                }
                self(self,depth+1,na,nb,ya,yb);
            }
        };
        dfs(dfs,0,0,0,0,0);
        return r;
    }
    void report(string const& label,int cap,Result r) const {
        sort(r.rawOpt.begin(),r.rawOpt.end());
        sort(r.roundedOpt.begin(),r.roundedOpt.end());
        cout<<"R\t"<<t.name<<'\t'<<label<<'\t'<<cap<<'\t'<<r.selected<<'\t'<<r.raw
            <<'\t'<<r.points<<'\t'<<r.bestRaw<<'\t'<<list(r.rawOpt)
            <<'\t'<<r.bestPoints<<'\t'<<list(r.roundedOpt)<<'\t'<<r.exact
            <<'\t'<<r.samp<<'\t'<<r.bound<<'\t'<<r.bridges<<'\t'<<r.capacity
            <<'\t'<<r.counts<<'\t'<<r.guard<<'\t'<<r.reach<<'\t'<<r.complete<<'\n';
    }
    void run() const {
        cout<<"M\t"<<t.name<<'\t'<<oldA<<'\t'<<oldRaw<<'\t'<<oldScore
            <<'\t'<<other<<'\t'<<baseLoss[0]<<'\t'<<baseLoss[1]<<'\t'<<fixedSize[0]<<'\t'
            <<fixedSize[1]<<'\t'<<oldCount[0]<<'\t'<<oldCount[1]<<'\t'
            <<preOriginal<<'\t'<<preFixed<<'\t'<<preOpen<<'\t'<<preOrder<<'\t'<<list(order)<<'\n';
        for(int j=0;j<nw();++j)
            cout<<"P\t"<<t.name<<'\t'<<j<<'\t'<<price[0][j]<<'\t'<<price[1][j]<<'\n';
        for(int cap:{COMPLETE,LEAF_QUOTA,0}) {
            auto a=ordered(true,"A4",cap);report("A4",cap,a);
            report("Bstrong",cap,ordered(false,"Bstrong",cap));
            report("Breplay",cap,branch(false,"Breplay",cap));
            auto h=branch(true,"Hwork",cap);report("Hwork",cap,h);
            cout<<"H\t"<<t.name<<'\t'<<cap<<'\t'<<a.selected<<'\t'<<a.raw<<'\t'<<a.points<<'\n';
            report("C",cap,branch(true,"C",cap));
        }
    }
};

int main(){
    ios::sync_with_stdio(false); cin.tie(nullptr);
    int nc=0;if(!(cin>>nc)||nc<1) return 2;
    for(int i=0;i<nc;++i){
        Input t;int m=0,w=0;
        if(!(cin>>t.name>>t.n>>t.d>>t.k>>t.day[0]>>t.day[1]>>m>>w) || m<1 || w<1 || w>6)return 3;
        for(int j=0;j<m;++j){Road r{};if(!(cin>>r.u>>r.v>>r.w>>r.day))return 4;t.edge.push_back(r);}
        for(int j=0;j<w;++j){int a=0;if(!(cin>>a))return 5;t.work.push_back(a);}
        for(auto& roots:t.roots){int q=0;if(!(cin>>q)||q<0)return 6;for(int j=0;j<q;++j){int a=0;if(!(cin>>a))return 7;roots.push_back(a);}}
        Check(t).run();
    }
    int q=0;if(!(cin>>q)||q<1)return 8;
    for(int i=0;i<q;++i){
        LL r=0;int n=0,d=0;if(!(cin>>r>>n>>d))return 9;
        LL p=round_score(r,n,d);
        cout<<"T\t"<<r<<'\t'<<n<<'\t'<<d<<'\t'<<p<<'\t'<<bound_cap(p,n,d)<<'\n';
    }
    string extra;if(cin>>extra)return 10;
}
