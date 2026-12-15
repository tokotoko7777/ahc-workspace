// old.hpp
#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <queue>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include <algorithm>
#include <utility>
#include <vector>

// Return one flag per edge. Works for disconnected graphs, parallel edges
// and self-loops. Vertices must be in [0, n); uses recursive DFS.
inline std::vector<bool> undirected_bridges(int n,const std::vector<std::pair<int,int>>& edges) {
    std::vector<std::vector<std::pair<int,int>>> adj(n);
    for(int id=0;id<int(edges.size());++id) {
        auto [a,b]=edges[id];
        adj[a].push_back({b,id});
        adj[b].push_back({a,id});
    }
    std::vector<int> discovery(n,-1),low(n);
    std::vector<bool> bridge(edges.size());
    int time=0;
    auto dfs=[&](auto&& self,int a,int parent)->void {
        discovery[a]=low[a]=time++;
        for(auto [b,id]:adj[a]) {
            if(id==parent) continue;
            if(discovery[b]<0) {
                self(self,b,id);
                low[a]=std::min(low[a],low[b]);
                bridge[id]=low[b]>discovery[a];
            } else low[a]=std::min(low[a],discovery[b]);
        }
    };
    for(int a=0;a<n;++a) if(discovery[a]<0) dfs(dfs,a,-1);
    return bridge;
}


using Clock=std::chrono::steady_clock;
struct RNG {
    uint32_t value;
    uint32_t next() {value^=value<<13;value^=value>>17;value^=value<<5;return value;}
};
struct Layout {
    int steps=0;
    std::vector<std::pair<int,int>> doors,switches;
};
struct Problem {
    int N,M,K,area,dest;
    std::vector<std::string> map;
    std::vector<std::pair<int,int>> edges;
    std::vector<std::vector<std::pair<int,int>>> adjacency;
    bool read() {
        if(!(std::cin>>N>>M>>K)) return false;
        area=N*N;dest=area-1;
        map.resize(N);adjacency.resize(area);
        for(auto& s:map) std::cin>>s;
        for(int x=0;x<N;++x) for(int y=0;y<N;++y) if(map[x][y]=='.')
            for(auto [dx,dy]:std::array<std::pair<int,int>,2>{{{1,0},{0,1}}}) {
                int i=x+dx,j=y+dy;
                if(i>=N || j>=N || map[i][j]=='#') continue;
                int a=x*N+y,b=i*N+j,id=edges.size();
                edges.push_back({a,b});
                adjacency[a].push_back({b,id});adjacency[b].push_back({a,id});
            }
        return true;
    }
    struct Search {
        std::vector<int> dist,parent;
    };
    Search bfs(int from,const std::vector<bool>& closed,bool fast=false) const {
        Search s{std::vector<int>(area,-1),std::vector<int>(area,-1)};
        std::array<int,400> queue;
        int head=0,tail=1;
        s.dist[from]=0;queue[0]=from;
        while(head<tail) {
            int at=queue[head++];
            if(fast && at==dest) break;
            for(auto [to,e]:adjacency[at]) if(!closed[e] && s.dist[to]<0) {
                s.dist[to]=s.dist[at]+1;s.parent[to]=e;
                queue[tail++]=to;
            }
        }
        return s;
    }
    int opposite(int e,int at) const {return edges[e].first^edges[e].second^at;}
    std::vector<int> path(const Search& s) const {
        std::vector<int> list;
        if(s.dist[dest]<0) return list;
        for(int a=dest;a;) {
            int e=s.parent[a];list.push_back(e);a=opposite(e,a);
        }
        std::reverse(list.begin(),list.end());
        return list;
    }
    std::vector<bool> bridges(const std::vector<bool>& closed) const {
        std::vector<int> original;
        std::vector<std::pair<int,int>> active;
        for(int i=0;i<int(edges.size());++i) if(!closed[i]) {
            original.push_back(i);active.push_back(edges[i]);
        }
        auto flags=undirected_bridges(area,active);
        std::vector<bool> out(edges.size());
        for(unsigned i=0;i<flags.size();++i) if(flags[i]) out[original[i]]=true;
        return out;
    }
    void thin(std::vector<bool>& closed,int limit,RNG& rng,Clock::time_point stop) const {
        int total=std::count(closed.begin(),closed.end(),true);
        while(total<limit && Clock::now()<stop) {
            auto s=bfs(0,closed,true);
            auto toward=path(s);
            auto mandatory=bridges(closed);
            int best=-1,score=-1;
            uint32_t tie=0;
            for(int e:toward) if(!mandatory[e]) {
                closed[e]=true;
                auto next=bfs(0,closed,true);
                closed[e]=false;
                uint32_t r=rng.next();
                if(next.dist[dest]>score || (next.dist[dest]==score && r>tie))
                    best=e,score=next.dist[dest],tie=r;
            }
            if(best<0 || score<0) break;
            closed[best]=true;++total;
        }
    }
    Layout plain(const std::vector<bool>& closed) const {
        Layout p;
        p.steps=bfs(0,closed,true).dist[dest];
        for(int e=0;e<int(edges.size());++e) if(closed[e]) p.doors.push_back({e,2*K-1});
        return p;
    }
    Layout forced(const std::vector<bool>& closed) const {
        Layout out=plain(closed);
        int budget=std::min(K-1,M-int(out.doors.size()));
        if(!budget) return out;
        auto bridge=bridges(closed);
        struct Gate {int edge,left,right;};
        std::vector<Gate> gates{{-1,0,0}};
        int at=0;
        auto isolated=closed;
        for(int e:path(bfs(0,closed,true))) {
            int next=opposite(e,at);
            if(bridge[e]) {
                gates.push_back({e,at,next});
                isolated[e]=true;
            }
            at=next;
        }
        const int size=gates.size();
        std::vector<int> zone(area,-1);
        std::vector<Search> from,to;
        for(int k=0;k<size;++k) {
            from.push_back(bfs(gates[k].right,closed));
            to.push_back(bfs(gates[k].left,closed));
            const auto d=bfs(gates[k].right,isolated);
            for(int i=0;i<area;++i) if(d.dist[i]>=0) zone[i]=k;
        }
        struct Arc {int reward=-1,sw=-1;};
        std::vector<std::vector<Arc>> arcs(size,std::vector<Arc>(size));
        for(int a=0;a<size;++a) for(int b=a+1;b<size;++b) {
            const int direct=from[a].dist[gates[b].left];
            for(int i=0;i<area;++i) if(a<=zone[i] && zone[i]<b) {
                const int delta=1+from[a].dist[i]+to[b].dist[i]-direct;
                if(delta>arcs[a][b].reward) arcs[a][b]={delta,i};
            }
        }
        std::vector<std::vector<int>> dp(budget+1,std::vector<int>(size,-1));
        auto pred=dp;
        dp[0][0]=0;
        int last=0,used=0,gain=0;
        for(int count=0;count<budget;++count)
            for(int a=0;a<size;++a) if(dp[count][a]>=0)
                for(int b=a+1;b<size;++b) {
                    const int v=dp[count][a]+arcs[a][b].reward;
                    if(arcs[a][b].sw<0 || v<=dp[count+1][b]) continue;
                    dp[count+1][b]=v;pred[count+1][b]=a;
                    if(v>gain) gain=v,last=b,used=count+1;
                }
        out.steps+=gain;
        for(int c=used;c;--c) {
            int a=pred[c][last];
            out.doors.push_back({gates[last].edge,2*(c-1)+1});
            out.switches.push_back({arcs[a][last].sw,c-1});
            last=a;
        }
        return out;
    }
    Layout exchange(Layout record,std::vector<bool> closed,bool optimize_detours,
                    Clock::time_point stop) const {
        RNG rng{34164481};
        int current=optimize_detours ? forced(closed).steps : plain(closed).steps;
        for(int turn=0;turn<36 && Clock::now()<stop;++turn) {
            std::vector<int> occupied;
            for(int e=0;e<int(edges.size());++e) if(closed[e]) occupied.push_back(e);
            if(occupied.empty()) break;
            int open=occupied[rng.next()%occupied.size()];
            closed[open]=false;
            auto on_path=path(bfs(0,closed,true));
            auto mandatory=bridges(closed);
            std::vector<int> options;
            for(int e:on_path) if(e!=open && !mandatory[e]) options.push_back(e);
            if(options.empty() || rng.next()%3==0) {
                options.clear();
                for(int e=0;e<int(edges.size());++e)
                    if(e!=open && !closed[e] && !mandatory[e]) options.push_back(e);
            }
            if(options.empty()) {
                closed[open]=true;continue;
            }
            int close=options[rng.next()%options.size()];
            closed[close]=true;
            Layout trial=forced(closed);
            int value=optimize_detours ? trial.steps : plain(closed).steps;
            if(trial.steps>record.steps) record=std::move(trial);
            if(value>=current) current=value;
            else closed[close]=false,closed[open]=true;
        }
        return record;
    }
    Layout solve(Clock::time_point outer=Clock::time_point::max()) const {
        auto stop=std::min(outer,Clock::now()+std::chrono::milliseconds(1500));
        std::vector<bool> best_closed(edges.size());
        Layout best=plain(best_closed);
        for(int trial=0;trial<7 && Clock::now()<stop;++trial) {
            RNG rng{8478347u+734321u*unsigned(trial)};
            std::vector<bool> closed(edges.size());
            thin(closed,M-K+1,rng,stop);
#ifndef AHC067_STATIC
            Layout trial_gate=forced(closed);
            if(trial_gate.steps>best.steps) best=std::move(trial_gate),best_closed=closed;
#endif
            thin(closed,M,rng,stop);
            Layout p=plain(closed);
            if(p.steps>best.steps) best=std::move(p),best_closed=closed;
        }
#if defined(AHC067_SWAP_STATIC)
        best=exchange(std::move(best),std::move(best_closed),false,stop);
#elif !defined(AHC067_STATIC) && !defined(AHC067_NO_EXCHANGE)
        best=exchange(std::move(best),std::move(best_closed),true,stop);
#endif
        return best;
    }
    void print(const Layout& p) const {
        std::cout<<p.doors.size()<<'\n';
        for(auto [e,kind]:p.doors) {
            auto [a,b]=edges[e];
            std::cout<<(b-a==1?1:0)<<' '<<a/N<<' '<<a%N<<' '<<kind<<'\n';
        }
        std::cout<<p.switches.size()<<'\n';
        for(auto [p,kind]:p.switches) std::cout<<p/N<<' '<<p%N<<' '<<kind<<'\n';
        std::cerr<<"Steps = "<<p.steps<<'\n';
    }
};

// comb.hpp
#include <bits/stdc++.h>
using namespace std;
#ifndef AHC067_MS
#define AHC067_MS 1680
#endif
#ifndef AHC067_ARM
#define AHC067_ARM 8
#endif
#ifndef AHC067_FIXED
#define AHC067_FIXED 0
#endif
struct Witness {
    Layout layout;
    int bits=0,static_count=0,root_switch=-1,suffix=-1;
    vector<int> spine,branch_types,positions;
};
struct Maker : Problem {
    struct Branch {int zone,edge,deep;};
    struct Home {int zone,which,point;};
    struct Spine {vector<int> edges;vector<Branch> sides;vector<Home> homes;int zones=0;};
    Spine analyze(const vector<bool>& gone)const{
       Spine s;
       auto mandatory=bridges(gone);
       vector<int> seeds{0};
       vector<bool> cut(edges.size());
       int p=0;
       for(int e:path(bfs(0,gone,true))){
          int q=opposite(e,p);
          if(mandatory[e])s.edges.push_back(e),seeds.push_back(q),cut[e]=true;
          p=q;
       }
       s.zones=seeds.size();
       vector<bool> seen(area);
       array<int,400> q{},z{};
       for(int j=0;j<s.zones;++j){
          int l=0,r=1;
          seen[seeds[j]]=true;q[0]=seeds[j];
          while(l<r){
             int p=q[l++];
             s.homes.push_back({j,-1,p});
             for(auto [v,e]:adjacency[p])if(!gone[e]&&!cut[e]&&!seen[v]){
                 seen[v]=true;
                 if(!mandatory[e])q[r++]=v;
                 else{
                    int h=0,t=1;z[0]=v;
                    // The bridge guarantees that this flood cannot leak
                    // onto the spine or a different branch.
                    while(h<t){
                       int w=z[h++];
                       for(auto [u,f]:adjacency[w])if(!gone[f]&&!seen[u]){
                           seen[u]=true;z[t++]=u;
                       }
                    }
                    int leaf=z[t-1];
                    s.homes.push_back({j,int(s.sides.size()),leaf});
                    s.sides.push_back({j,e,leaf});
                 }
             }
          }
       }
       return s;
    }
    optional<vector<pair<int,int>>> guard_static(const vector<bool>& gone,
         const Spine& s,const vector<pair<int,int>>& route,int suffix)const{
       // A bridge is first traversed in the direction out of the root.
       // Its requirement remains true on its far side: the switch for
       // that bit is strictly on the near side of the bridge.
       vector<int> condition(edges.size(),-1);
       for(int i=0;i<int(route.size());++i){
          condition[route[i].first]=2*i;
          condition[s.sides[route[i].second].edge]=2*i+1;
       }
       condition[suffix]=2*route.size()+1;
       vector<int> zero(area,-1),one(area,-1);
       array<int,400> q;
       int l=0,r=1;q[0]=0;zero[0]=one[0]=0;
       while(l<r){
           int p=q[l++];
           for(auto [v,e]:adjacency[p])if(!gone[e]&&zero[v]<0){
              int g=condition[e],z=zero[p],o=one[p];
              if(g>=0){if(g&1)o|=1<<(g/2);else z|=1<<(g/2);}
              assert((z&o)==0);
              zero[v]=z;one[v]=o;q[r++]=v;
           }
       }
       vector<pair<int,int>> doors;
       for(int e=0;e<int(edges.size());++e)if(gone[e]){
           auto [a,b]=edges[e];
           assert(zero[a]>=0&&zero[b]>=0);
           int z=zero[a]&zero[b],o=one[a]&one[b];
           if(z)doors.push_back({e,2*countr_zero(unsigned(z))+1});
           else if(o)doors.push_back({e,2*countr_zero(unsigned(o))});
           else return nullopt;
       }
       return doors;
    }
    Witness comb(const vector<bool>& gone,int variant=0)const{
       Witness ans;ans.static_count=count(gone.begin(),gone.end(),true);
       const int maxQ=min((variant>=2||!ans.static_count)?K-1:K-2,(M-ans.static_count-1)/2);
       if(maxQ<1)return ans;
       auto s=analyze(gone);
       const int J=s.zones-2;
       if(J<=0)return ans;
       vector<int> by_zone(J);
       for(auto b:s.sides)if(b.zone<J)by_zone[b.zone]=1;
       if(!accumulate(by_zone.begin(),by_zone.end(),0))return ans;
       int dp[10][400],prev[10][400],bs[400],bd[400];
       int best=0;vector<pair<int,int>> route,guarded;
       for(auto a:s.homes){
          if(a.zone>=J)continue;
          auto d=bfs(a.point,gone);
          fill_n(bs,J,-1);fill_n(bd,J,-1);
          for(int k=0;k<int(s.sides.size());++k){
             auto b=s.sides[k];
             if(b.zone<a.zone||b.zone>=J||k==a.which)continue;
             int v=d.dist[b.deep];
             if(v>bd[b.zone])bd[b.zone]=v,bs[b.zone]=k;
          }
          const int constDist=d.dist[0]+d.dist[dest];
          for(int q=1;q<=maxQ;++q){
             int pref=-1,arg=-1;bool found=false;
             for(int j=a.zone;j<J;++j){
                int score=bs[j]<0?-1:q==1?2*bd[j]:pref<0?-1:2*pref+2*bd[j];
                dp[q][j]=score;prev[q][j]=arg;
                if(score>=0){
                    found=true;
                    int gain=constDist+score+(1<<(q+1))-1;
                    // The optional form gauges whether maximizing only
                    // the number of bits misses an important long switch walk.
                    if((variant==1?pair{q,gain}:pair{gain,q})>
                       (variant==1?pair{ans.bits-1,best}:pair{best,ans.bits-1})){
                        vector<pair<int,int>> cand;
                        int suffix=s.edges[j+1];
                        for(int at=j,u=q;u;--u){
                          assert(at>=0&&bs[at]>=0);
                          cand.push_back({s.edges[at],bs[at]});at=prev[u][at];
                        }
                        reverse(cand.begin(),cand.end());
                        if(q+1<K){
                           best=gain;ans.bits=q+1;ans.root_switch=a.point;ans.suffix=suffix;
                           route=move(cand);
                        }else if(auto z=guard_static(gone,s,cand,suffix)){
                           best=gain;ans.bits=q+1;ans.root_switch=a.point;ans.suffix=suffix;
                           route=move(cand);guarded=move(*z);
                        }
                    }
                }
                if(q>1&&dp[q-1][j]>pref)pref=dp[q-1][j],arg=j;
             }
             if(!found)break;
          }
       }
       if(!best)return ans;
       ans.layout=plain(gone);
       if(ans.bits==K)ans.layout.doors=move(guarded);
       ans.layout.steps=best;
       ans.layout.switches.push_back({ans.root_switch,0});
       for(int i=0;i<int(route.size());++i){
          auto [open,slot]=route[i];
          const auto b=s.sides[slot];
          ans.layout.doors.push_back({open,2*i});
          ans.layout.doors.push_back({b.edge,2*i+1});
          ans.layout.switches.push_back({b.deep,i+1});
          ans.spine.push_back(open);
          ans.branch_types.push_back(b.edge);
          ans.positions.push_back(b.deep);
       }
       ans.layout.doors.push_back({ans.suffix,2*(ans.bits-1)+1});
       assert(int(ans.layout.doors.size())<=M);
       return ans;
    }
    vector<bool> tree(RNG& random,int profile,int cap)const{
       vector<bool> use(edges.size()),seen(area);
       if(profile==0||profile==2){
          auto graph=adjacency;
          for(auto& ls:graph)for(int i=int(ls.size())-1;i>0;--i)swap(ls[i],ls[random.next()%(i+1)]);
          auto dfs=[&](auto&& self,int v)->void{
            seen[v]=true;
            for(auto [u,e]:graph[v])if(!seen[u])use[e]=true,self(self,u);
          };
          dfs(dfs,0);
       }else{
          vector<pair<uint32_t,int>> s;
          vector<int> pa(area,-1);
          auto leader=[&](auto&& self,int v)->int{return pa[v]<0?v:pa[v]=self(self,pa[v]);};
          for(int e=0;e<int(edges.size());++e)s.push_back({random.next(),e});
          sort(s.begin(),s.end());
          for(auto [r,e]:s){
             auto [a,b]=edges[e];a=leader(leader,a);b=leader(leader,b);
             if(a!=b){if(pa[a]>pa[b])swap(a,b);pa[a]+=pa[b];pa[b]=a;use[e]=true;}
          }
       }
       vector<int> extra;
       for(int e=0;e<int(edges.size());++e)if(!use[e])extra.push_back(e);
       if(int(extra.size())>cap){
          if(profile==2){
             // A back edge bypasses many potential gates if its two tree
             // endpoints are far apart. Remove such shortcuts first.
             vector<pair<int,int>> a;
             for(int e:extra){auto [v,u]=edges[e];a.push_back({bfs(v,use_invert(use)).dist[u],e});}
             sort(a.begin(),a.end(),greater<>());
             extra.clear();for(auto [d,e]:a)extra.push_back(e);
          }else for(int i=int(extra.size())-1;i>0;--i)swap(extra[i],extra[random.next()%(i+1)]);
          extra.resize(cap);
       }
       vector<bool> gone(edges.size());
       for(int e:extra)gone[e]=true;
       return gone;
    }
    static vector<bool> use_invert(vector<bool> v){v.flip();return v;}
    vector<int> walk_path(int a,int b,const vector<bool>& gone)const{
       auto d=bfs(a,gone);
       vector<int> v;
       if(d.dist[b]<0)return v;
       while(b!=a){int e=d.parent[b];v.push_back(e);b=opposite(e,b);}
       return v;
    }
    bool alter(vector<bool>& gone,RNG& rng,int mode)const{
       vector<int> omitted;
       for(int e=0;e<int(edges.size());++e)if(gone[e])omitted.push_back(e);
       if(omitted.empty())return false;
       int e=omitted[rng.next()%omitted.size()];
       auto [a,b]=edges[e];
       auto pool=walk_path(a,b,gone);
       if(pool.empty())return false;
       int w=pool[rng.next()%pool.size()];
       if(mode&&pool.size()>2){
          auto d=bfs(0,gone);
          for(int t=0;t<2;++t){
             int x=pool[rng.next()%pool.size()];
             auto u=edges[x].first,v=edges[w].first;
             if(d.dist[u]<d.dist[v])w=x;
          }
       }
       gone[e]=false;gone[w]=true;
       return true;
    }
    struct Flat {
       struct Edge {uint16_t v,e;};array<array<Edge,4>,400> g{};array<uint8_t,400> degree{};
       const Maker& w;
       explicit Flat(const Maker& w_):w(w_){
         for(int p=0;p<w.area;++p)for(auto [v,e]:w.adjacency[p])
            g[p][degree[p]++]={uint16_t(v),uint16_t(e)};
       }
       int route(int a,int b,const vector<char>& c,int omit=-1,int* path=nullptr)const{
          short d[400],q[400];fill_n(d,w.area,-1);
          int l=0,r=1;q[0]=a;d[a]=0;
          if(a==b)return 0;
          while(l<r){
            int v=q[l++],z=d[v]+1;
            for(int j=0;j<degree[v];++j){
               const auto [to,e]=g[v][j];
               if(c[e]||e==omit||d[to]>=0)continue;
               if(path)path[to]=e;
               if(to==b)return z;
               d[to]=z;q[r++]=to;
            }
          }
          return -1;
       }
       void thin(vector<bool>& gone,int cap,RNG& rng,Clock::time_point stop)const{
          vector<char> c(gone.begin(),gone.end());int k=count(c.begin(),c.end(),1);
          while(k<cap&&Clock::now()<stop){
              int parent[400];
              int z=route(0,w.dest,c,-1,parent);
              if(z<0)break;
              vector<int> path;path.reserve(z);
              for(int p=w.dest;p;){int e=parent[p];path.push_back(e);p=w.opposite(e,p);}
              reverse(path.begin(),path.end());
              auto b=w.bridges(gone);
              int hi=-1,winner=-1;uint32_t tie=0;
              for(int e:path)if(!b[e]){
                 int dist=route(0,w.dest,c,e);
                 auto u=rng.next();
                 if(dist>hi||(dist==hi&&u>tie))hi=dist,tie=u,winner=e;
              }
              if(winner<0)break;
              c[winner]=true;gone[winner]=true;++k;
          }
       }
    };
    bool targeted(vector<bool>& gone,const Witness& w,RNG& rng,const Flat& fast)const{
       if(w.bits<2||w.positions.empty())return false;
       vector<int> omitted;
       for(int e=0;e<int(edges.size());++e)if(gone[e])omitted.push_back(e);
       if(omitted.empty())return false;
       int e=omitted[rng.next()%omitted.size()];
       gone[e]=false;
       int wanted=(rng.next()%4==0&&w.positions.size()>1)?1:0;
       const auto target=w.positions[wanted];
       vector<char> c(gone.begin(),gone.end());int parent[400];
       int z=fast.route(w.root_switch,target,c,-1,parent);
       vector<int> options;
       if(z>0){
          auto b=bridges(gone);
          for(int p=target;p!=w.root_switch;){
              int f=parent[p];p=opposite(f,p);
              if(f!=e&&!b[f])options.push_back(f);
          }
       }
       if(options.empty()){
           gone[e]=true;return alter(gone,rng,0);
       }
       int wclose=-1,hi=-1;
       for(int k=0;k<3;++k){
          int f=options[rng.next()%options.size()];
          int score=fast.route(w.root_switch,target,c,f);
          if(score>hi)hi=score,wclose=f;
       }
       if(wclose<0){gone[e]=true;return false;}
       gone[wclose]=true;return true;
    }
    struct Result {Layout p;int bits=0,plans=0,changes=0,failed=0,initial=0,rank=0;};
    Result run()const{
       auto started=Clock::now(),stop=started+chrono::milliseconds(AHC067_MS);
       Result r;r.p=Problem::solve(AHC067_FIXED?Clock::time_point::max():started+chrono::milliseconds(min(90,AHC067_MS/6)));r.initial=r.p.steps;
       if constexpr(AHC067_FIXED==1)return r;
       RNG rng{478129811};
       const Flat fast(*this);
       if constexpr(AHC067_ARM==0||AHC067_ARM==7){
          for(int t=0;Clock::now()<stop;++t){
            vector<bool> close(edges.size());
            int end=29+rng.next()%13;
            if constexpr(AHC067_ARM==7)fast.thin(close,end,rng,stop);
            else thin(close,end,rng,stop);
            auto u=forced(close);
            if(u.steps>r.p.steps)r.p=move(u);
            ++r.plans;
            if(Clock::now()<stop)r.p=exchange(move(r.p),close,true,stop);
          }
       }else{
          vector<bool> bestShape;
          Witness search;
          auto accept=[&](const Witness& a){
              if(a.layout.steps>r.p.steps)r.p=a.layout,r.bits=a.bits;
          };
          for(int t=0;Clock::now()<stop;++t){
             if(AHC067_ARM!=1&&AHC067_ARM!=6&&t%6!=0&&!bestShape.empty()){
                auto shape=bestShape;
                if(!(AHC067_ARM==8&&t%3!=0?targeted(shape,search,rng,fast):alter(shape,rng,t%3==2)))continue;
                ++r.changes;
                auto u=comb(shape,(AHC067_ARM==4||AHC067_ARM==5)?2:0);
                ++r.plans;r.failed+=(u.bits==0);
                accept(u);
                int temperature=search.layout.steps/100+1;
                uint32_t p=rng.next();
                if(u.layout.steps>0&&(u.layout.steps>=search.layout.steps||
                   (AHC067_ARM>=3 && double(p)*2.3283064365386963e-10<exp(double(u.layout.steps-search.layout.steps)/temperature)))){
                    bestShape=move(shape);search=move(u);
                }
             }else{
                vector<bool> shape;
                if constexpr(AHC067_ARM==1||AHC067_ARM>=6){
                    shape.assign(edges.size(),false);
                    const int lim=24+rng.next()%10;
                    if constexpr(AHC067_ARM>=6)fast.thin(shape,lim,rng,stop);
                    else thin(shape,lim,rng,stop);
                }else if(AHC067_ARM>=5&&(t/6)%2==1){
                    shape.assign(edges.size(),false);
                    thin(shape,17+rng.next()%16,rng,stop);
                }else shape=tree(rng,(t/6)%3,33);
                auto u=comb(shape,(AHC067_ARM==4||AHC067_ARM==5)?2:0);
                ++r.plans;r.failed+=(u.bits==0);
                accept(u);
                if(u.bits>0 && (bestShape.empty()||t%18==0||u.layout.steps>=search.layout.steps))
                    bestShape=move(shape),search=move(u);
             }
          }
       }
       return r;
    }
};
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Maker p;if(!p.read())return 0;
    auto r=p.run();p.print(r.p);
    cerr<<"before="<<r.initial<<" bits="<<r.bits<<" plans="<<r.plans<<" changes="<<r.changes<<" failed="<<r.failed<<"\n";
    return 0;
}

