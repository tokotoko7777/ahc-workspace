#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>
using namespace std;
using Clock=chrono::steady_clock;
constexpr int M=100, EMAX=180;
constexpr int R[4]={0,-1,0,1}, C[4]={-1,0,1,0};
constexpr char MOVE[4]={'L','U','R','D'};

#ifndef AHC011_TREE_INVENTORY
#define AHC011_TREE_INVENTORY 1
#endif
#ifndef AHC011_BUDGET_MS
#define AHC011_BUDGET_MS 840
#endif

struct Board {
    uint8_t a[M]{};
    [[gnu::always_inline]] inline int operator[](int i) const {return a[i];}
    [[gnu::always_inline]] inline uint8_t& operator[](int i){return a[i];}
};
struct Links {
    int p[M],sz[M],count[M];
    void start(int m){for(int i=0;i<m;++i){p[i]=i;sz[i]=1;count[i]=0;}}
    [[gnu::always_inline]] inline int find(int i){
        while(p[i]!=i){p[i]=p[p[i]];i=p[i];}return i;
    }
    [[gnu::always_inline]] inline bool add(int a,int b){
        a=find(a);b=find(b);
        if(a==b){++count[a];return false;}
        if(sz[a]<sz[b])swap(a,b);
        p[b]=a;sz[a]+=sz[b];count[a]+=count[b]+1;return true;
    }
};
struct Eval {int tree=0,edges=0,cycles=0,parts=0;};
struct Grid {
    struct Edge{int a,b,mask_a,mask_b;};
    int n,m,t,blank,tail,edge_ct=0;
    int adj[M][4]{},eid[M][4]{},stock[16]{},nearby[M][16]{};
    Edge es[EMAX]{};
    Board input;
    int md(int a,int b) const{return abs(a/n-b/n)+abs(a%n-b%n);}
    bool read(){
        if(!(cin>>n>>t))return false;
        if(n<6||n>10||t!=2*n*n*n)throw runtime_error("bad size");
        m=n*n;tail=m-1;blank=-1;
        for(int r=0;r<n;++r){
            string s;if(!(cin>>s)||int(s.size())!=n)throw runtime_error("bad grid");
            for(int c=0;c<n;++c){
                int x=s[c]>='a'?s[c]-'a'+10:s[c]-'0';
                if(x<0||x>=16)throw runtime_error("bad mask");
                int v=r*n+c;input[v]=x;
                ++stock[x];if(!x)blank=v;
            }
        }
        if(stock[0]!=1)throw runtime_error("bad blank");
        initialize();return true;
    }
    void initialize(){
        for(int x=0;x<m;++x)for(int k=0;k<4;++k){
            int r=x/n+R[k], c=x%n+C[k];
            adj[x][k]=(0<=r&&r<n&&0<=c&&c<n)?r*n+c:-1;
            eid[x][k]=-1;
        }
        for(int x=0;x<tail;++x)for(int k:{2,3}){
            int y=adj[x][k];if(y<0||y==tail)continue;
            eid[x][k]=eid[y][k^2]=edge_ct;
            es[edge_ct++]={x,y,1<<k,1<<(k^2)};
        }
        for(int x=0;x<m;++x)for(int k=0;k<16;++k){
            int d=2*n;
            for(int y=0;y<m;++y)if(input[y]==k)d=min(d,md(x,y));
            nearby[x][k]=d;
        }
    }
    Eval eval(const Board& b)const {
        Links uf;uf.start(m);Eval e;
        for(int i=0;i<m;++i) {
            if(b[i]&4){int j=adj[i][2];if(j>=0&&(b[j]&1)){++e.edges;uf.add(i,j);}}
            if(b[i]&8){int j=adj[i][3];if(j>=0&&(b[j]&2)){++e.edges;uf.add(i,j);}}
        }
        for(int i=0;i<m;++i)if(b[i]&&uf.p[i]==i){
            ++e.parts;
            if(uf.count[i]==uf.sz[i]-1)e.tree=max(e.tree,uf.sz[i]);
            else e.cycles+=uf.count[i]-uf.sz[i]+1;
        }
        return e;
    }
    int value(int s,int k)const {
        if(s==m-1)return int((1000000LL*t-500000LL*k+t/2)/t);
        return int((500000LL*s+(m-1)/2)/(m-1));
    }
    int distance(const Board& b)const {
        int cost=0;for(int i=0;i<tail;++i)cost+=nearby[i][b[i]];
        return cost;
    }
    bool valid_stock(const Board& b)const {
        int count[16]={};
        for(int i=0;i<m;++i)++count[b[i]];
        for(int c=0;c<16;++c)if(count[c]!=stock[c])return false;
        return true;
    }
};

struct Answer {
    int score=0, tree=0;
    string path;
    void improve(const Grid& g,int s,string p){
        if(int(p.size())>g.t)return;
        int v=g.value(s,p.size());
        if(v>score||(v==score&&p.size()<path.size())){
            score=v;tree=s;path=move(p);
        }
    }
};

void fallback_search(const Grid& g,Clock::time_point deadline,Answer& out) {
    // Small independent beam over legal slides. Both target-search arms use it.
    struct Step{int parent;char d;};
    struct State{Board b;uint64_t hash;int z,last,trace,rank;Eval e;};
    mt19937_64 random(457705341);
    uint64_t key[M][16];
    for(int x=0;x<g.m;++x)for(auto& h:key[x])h=random();
    vector<Step> history;
    vector<State> layer,nxt;
    vector<uint64_t> used;
    constexpr int width=128;
    layer.reserve(width);nxt.reserve(4*width);used.reserve(4*width);
    history.reserve(280*width);
    State init{g.input,0,g.blank,-1,-1,0,g.eval(g.input)};
    for(int x=0;x<g.m;++x)init.hash^=key[x][init.b[x]];
    layer.push_back(init);out.improve(g,init.e.tree,{});
    const auto path_of=[&](int key,char last){
        string p(1,last);
        for(int id=key;id>=0;id=history[id].parent)p+=history[id].d;
        reverse(p.begin(),p.end());return p;
    };
    int depth=0;
    while(depth<g.t && !layer.empty() && Clock::now()<deadline) {
        nxt.clear();
        for(const auto& s:layer)for(int d=0;d<4;++d) {
            int q=g.adj[s.z][d];if(q<0||d==(s.last^2))continue;
            auto a=s;
            const int mask=s.b[q];
            a.hash^=key[s.z][0]^key[q][mask]^key[s.z][mask]^key[q][0];
            a.b[s.z]=mask;a.b[q]=0;
            a.z=q;a.last=d;a.e=g.eval(a.b);
            a.rank=20*a.e.tree+6*a.e.edges-12*a.e.cycles;
            uint64_t jitter=a.hash^(a.hash>>32);
            a.rank=16*a.rank+int(jitter&15);
            if(g.value(a.e.tree,depth+1)>out.score)
                out.improve(g,a.e.tree,path_of(a.trace,MOVE[d]));
            nxt.push_back(a);
        }
        if(out.tree==g.m-1)return;
        sort(nxt.begin(),nxt.end(),[](const State& a,const State& b){return a.rank>b.rank;});
        layer.clear();used.clear();
        for(auto s:nxt){
            if(int(layer.size())>=width)break;
            if(std::find(used.begin(),used.end(),s.hash)!=used.end())continue;
            used.push_back(s.hash);
            history.push_back({s.trace,MOVE[s.last]});s.trace=int(history.size())-1;
            layer.push_back(s);
        }
        ++depth;
    }
}
struct Goal {
    Board b;
    int tree,prox,missing;
};
struct Goals {
    vector<Goal> set;
    int seen_full=0, best_tree=0, near=100000, seen=0;
    void offer(const Grid& g,const Board& b,int largest,int missing,int prox){
        ++seen;
        best_tree=max(best_tree,largest);seen_full+=(largest==g.m-1);
        const auto rank=[](const Goal& x){return pair(-x.tree, x.prox);};
        const Goal goal{b,largest,prox,missing};
        if(set.size()>=18 && rank(goal)>=rank(set.back()))return;
        for(const auto& x:set)if(!memcmp(x.b.a,b.a,g.m))return;
        auto ptr=lower_bound(set.begin(),set.end(),goal,[&](const Goal& x,const Goal& y){return rank(x)<rank(y);});
        set.insert(ptr,goal);if(set.size()>18)set.pop_back();
    }
};
inline bool accept(double d,double t,mt19937& rng){
    return d<=0. || generate_canonical<double,32>(rng)<exp(-d/t);
}
void end_match(const Grid& g,Clock::time_point deadline,Goals& goals,mt19937& rng){
    Board start=g.input;swap(start[g.blank],start[g.tail]);
    auto links=[&](const Board& b,int k){
        auto e=g.es[k];return bool((b[e.a]&e.mask_a)&&(b[e.b]&e.mask_b));
    };
    static constexpr int steps=20000;
    int boot=0;
    while(Clock::now()<deadline){
        Board b=(boot%3&& !goals.set.empty())?goals.set.front().b:start;
        if(boot++)for(int k=0;k<8;++k)swap(b[rng()%g.tail],b[rng()%g.tail]);
        auto v=g.eval(b); int miss=g.tail-1-v.edges;
        int prox=g.distance(b);
        goals.near=min(goals.near,miss);
        goals.offer(g,b,v.tree,miss,prox);
        for(int i=0;i<steps;++i){
            if((i&127)==0&&Clock::now()>=deadline)return;
            int a=rng()%g.tail,z=rng()%g.tail;
            int x=b[a],y=b[z];if(x==y)continue;
            int ids[8],ct=0;
            for(int v:{a,z})for(int j=0;j<4;++j){
                const int f=g.eid[v][j];
                if(f>=0&&(v==a||(g.es[f].a!=a&&g.es[f].b!=a)))ids[ct++]=f;
            }
            int d=0;for(int j=0;j<ct;++j)d+=links(b,ids[j]);
            const int dp=g.nearby[a][y]+g.nearby[z][x]-g.nearby[a][x]-g.nearby[z][y];
            swap(b[a],b[z]);
            for(int j=0;j<ct;++j)d-=links(b,ids[j]);
            const double t=1.6-1.4*i/steps;
            if(accept(d+.035*dp,t,rng)){
                miss+=d;prox+=dp;
                if(miss<goals.near || miss==0 || (i%17==0 && miss<=goals.near+2)){
                    goals.near=min(goals.near,miss);
                    auto now=g.eval(b);
                    assert(g.tail-1-now.edges==miss);
                    goals.offer(g,b,now.tree,miss,prox);
                }
            }else swap(b[a],b[z]);
        }
    }
}

// A spanning tree is the state: the only moves are matroid basis exchanges.
// The tile at a vertex is induced by the chosen incident edges, not stored independently.
struct Tree {
    const Grid& g;
    bool use[EMAX]{};
    int par[M]{},dep[M]{},how[M]{},count[16]{},error=0,prox=0;
    Board b;
    explicit Tree(const Grid& g):g(g){}
    void orient(){
        int q[M],r=0,w=1;q[0]=0;par[0]=-1;dep[0]=0;how[0]=-1;
        while(r<w){
            const int x=q[r++];
            for(int d=0;d<4;++d){
                const int k=g.eid[x][d];
                if(k<0||!use[k]||g.adj[x][d]==par[x])continue;
                const int y=g.adj[x][d];
                dep[y]=dep[x]+1;par[y]=x;how[y]=k;q[w++]=y;
            }
        }
        assert(w==g.tail);
    }
    void load(const Board& masks){
        b=masks;
        for(int i=0;i<g.edge_ct;++i){
            auto e=g.es[i];use[i]=(b[e.a]&e.mask_a)&&(b[e.b]&e.mask_b);
        }
        for(int i=0;i<16;++i)count[i]=0;
        for(int i=0;i<g.m;++i)++count[b[i]];
        int sum=0;for(int i=0;i<16;++i)sum+=abs(count[i]-g.stock[i]);
        error=sum/2;prox=g.distance(b);orient();
    }
    void init(mt19937& rng,bool preserve){
        Links ds;ds.start(g.m);Board scratch;
        int order[EMAX];
        for(int i=0;i<g.edge_ct;++i)order[i]=i;
        shuffle(order,order+g.edge_ct,rng);
        auto add=[&](int k){
            auto e=g.es[k];
            if(ds.find(e.a)!=ds.find(e.b)){
                ds.add(e.a,e.b);scratch[e.a]|=e.mask_a;scratch[e.b]|=e.mask_b;
            }
        };
        if(preserve)for(int j=0;j<g.edge_ct;++j){
            const int i=order[j];auto e=g.es[i];
            if((g.input[e.a]&e.mask_a)&&(g.input[e.b]&e.mask_b))add(i);
        }
        for(int i=0;i<g.edge_ct;++i)add(order[i]);
        load(scratch);
    }
    int cycle(int x,int list[M]) const{
        auto e=g.es[x];int u=e.a,v=e.b,k=0;
        while(u!=v){
            if(dep[u]>=dep[v]){list[k++]=how[u];u=par[u];}
            else {list[k++]=how[v];v=par[v];}
        }
        return k;
    }
    struct Delta {
        int de=0,dp=0,sz=0;
        int indices[4]{},value[4]{};
    };
    Delta effect(int a,int z) const{
        Delta d;
        auto put=[&](int i,int m){
            int k=0;while(k<d.sz && d.indices[k]!=i)++k;
            if(k==d.sz){d.indices[k]=i;d.value[k]=b[i];++d.sz;}
            d.value[k]^=m;
        };
        auto x=g.es[a],y=g.es[z];
        put(x.a,x.mask_a);put(x.b,x.mask_b);put(y.a,y.mask_a);put(y.b,y.mask_b);
        // Some edits share endpoints or masks; accumulate signed counts first.
        int c[16]={};unsigned diff=0;
        for(int j=0;j<d.sz;++j){
            int i=d.indices[j],x=b[i],y=d.value[j];
            --c[x];++c[y];
            diff|=1u<<x | 1u<<y;
            d.dp+=g.nearby[i][y]-g.nearby[i][x];
        }
        while(diff){
            int i=__builtin_ctz(diff);diff&=diff-1;
            int old=count[i]-g.stock[i];
            d.de+=abs(old+c[i])-abs(old);
        }
        d.de/=2;return d;
    }
    void apply(int a,int z,const Delta& d){
        use[a]=true;use[z]=false;
        for(int j=0;j<d.sz;++j){
            int i=d.indices[j];--count[b[i]];b[i]=d.value[j];++count[b[i]];
        }
        error+=d.de;prox+=d.dp;orient();
    }
};
void grow_trees(const Grid& g,Clock::time_point deadline,Goals& goals,mt19937& rng){
    Tree current(g);Board best;
    int restart=0,nearprox=1<<28;
    const int steps=18000;
    while(Clock::now()<deadline){
        if(restart%3==2 && goals.near<100000){
            current.load(best);
            // Small shake in the same feasible spanning-tree space.
            for(int j=0;j<7;++j){
                int a=rng()%g.edge_ct;if(current.use[a])continue;
                int path[M],n=current.cycle(a,path),z=path[rng()%n];
                current.apply(a,z,current.effect(a,z));
            }
        }else current.init(rng,restart%3==0);
        ++restart;
        auto save=[&]{
            if(current.error<goals.near || (current.error==goals.near&&current.prox<nearprox)){
                goals.near=current.error;nearprox=current.prox;best=current.b;
            }
            if(current.error==0)goals.offer(g,current.b,g.tail,0,current.prox);
        };
        save();
        for(int i=0;i<steps;++i){
            if((i&127)==0&&Clock::now()>=deadline)return;
            int a=rng()%g.edge_ct;if(current.use[a])continue;
            int path[M],n=current.cycle(a,path);
            int z=path[rng()%n];auto d=current.effect(a,z);
            for(int j=0;j<2;++j) {
                int v=path[rng()%n];auto f=current.effect(a,v);
                if(f.de+.035*f.dp<d.de+.035*d.dp){z=v;d=f;}
            }
            const double t=1.6-1.4*i/steps;
            if(accept(d.de+.035*d.dp,t,rng)){
                current.apply(a,z,d);save();
            }
        }
    }
}

struct Assignment {
    Board want; // labels, not tile masks
    int lb=0,parity_fix=0;
};
Assignment assign(const Grid& g,const Board& goal){
    Assignment a;
    if(!g.valid_stock(goal) || goal[g.tail]!=0)throw runtime_error("goal inventory/blank");
    a.want[g.tail]=g.blank;
    for(int k=1;k<16;++k){
        int s[M],d[M],ct=0,n=0;
        for(int i=0;i<g.m;++i){
            if(g.input[i]==k)s[ct++]=i;
            if(goal[i]==k)d[n++]=i;
        }
        assert(ct==n);
        // Minimum Manhattan bipartite assignment, separately for every color.
        int u[M+1]{},v[M+1]{},p[M+1]{},from[M+1]{};
        for(int i=1;i<=n;++i){
            p[0]=i;
            int value[M+1];
            std::fill_n(value,n+1,1<<29);
            bool used[M+1]{};
            int j=0;
            do {
                used[j]=true;
                const int x=p[j];
                int c=1<<28,next=-1;
                for(int y=1;y<=n;++y)if(!used[y]){
                    int z=g.md(s[x-1],d[y-1])-u[x]-v[y];
                    if(z<value[y]){value[y]=z;from[y]=j;}
                    if(value[y]<c){c=value[y];next=y;}
                }
                for(int y=0;y<=n;++y) {
                    if(used[y]){u[p[y]]+=c;v[y]-=c;}
                    else value[y]-=c;
                }
                j=next;
            }while(p[j]);
            do{
                int prev=from[j];p[j]=p[prev];j=prev;
            }while(j);
        }
        for(int j=1;j<=n;++j)a.want[d[j-1]]=s[p[j]-1];
    }
    int parity=0;
    for(int i=0;i<g.m;++i)for(int j=0;j<i;++j)parity^=a.want[i]<a.want[j];
    if(parity!=(g.md(g.blank,g.tail)&1)){
        // Same masks are interchangeable. Flip the identity permutation with
        // the least extra Manhattan cost, without changing the target board.
        int bi=-1,bj=-1,best=1<<29;
        for(int i=0;i<g.tail;++i)for(int j=0;j<i;++j)if(goal[i]==goal[j]){
            int x=a.want[i],y=a.want[j];
            int d=g.md(i,y)+g.md(j,x)-g.md(i,x)-g.md(j,y);
            if(d<best){best=d;bi=i;bj=j;}
        }
        if(bi<0)throw runtime_error("cannot correct parity");
        swap(a.want[bi],a.want[bj]);a.parity_fix=1;
    }
    for(int i=0;i<g.tail;++i)a.lb+=g.md(i,a.want[i]);
    return a;
}

struct Restore {
    const Grid& g;
    const int m;
    Board live,want;
    bool locked[M]{};
    int loc[M],home[M],blank,stamp=0;
    long long flex_switches=0,flex_parities=0;
    vector<int> seen,prev,queue,temp;
    vector<uint8_t> direction;
    int* mark=nullptr;int* last=nullptr;uint8_t* via=nullptr;
    string path;
    Clock::time_point stop;
    enum Status { OK, DISTANCE_BUDGET, PAIR_UNREACHABLE, DEADLINE, SUFFIX_UNREACHABLE };

    Restore(const Grid& g,Clock::time_point stop)
       :g(g),m(g.m),seen(m*m*m),prev(m*m*m),direction(m*m*m),stop(stop) {
        queue.reserve(m*m*m/4);temp.reserve(m*4);path.reserve(g.t+128);
        mark=seen.data();last=prev.data();via=direction.data();
    }
    void reset(const Assignment& a){
        want=a.want;blank=g.blank;path.clear();
        for(int i=0;i<m;++i){live[i]=i;loc[i]=i;locked[i]=false;home[want[i]]=i;}
    }
    void move_blank(int d){
        int j=g.adj[blank][d];
        assert(j>=0&&!locked[j]);
        int x=live[j],y=live[blank];
        live[j]=y;live[blank]=x;loc[x]=blank;loc[y]=j;blank=j;
        if(!path.empty()&&d==(int(find(MOVE,MOVE+4,path.back())-MOVE)^2))path.pop_back();
        else path.push_back(MOVE[d]);
    }
    Status place(int ga,int gb,int order){
        int a=loc[want[ga]],b=(gb>=0?loc[want[gb]]:-1);
        if(a==ga&&(gb<0||b==gb)){locked[ga]=true;if(gb>=0)locked[gb]=true;return OK;}
        const bool pair=gb>=0;
        auto encode=[&](int x,int y,int z){return pair?(x*m+y)*m+z:x*m+z;};
        const int origin=encode(a,b,blank);
        ++stamp;queue.clear();queue.push_back(origin);mark[origin]=stamp;
        int target=-1;
        for(size_t h=0;h<queue.size();++h){
            if((h&511)==0 && Clock::now()>=stop)return DEADLINE;
            const int z=queue[h];
            int c=z/m, h0=z%m, h1=-1;
            if(pair){h1=c%m;c/=m;}
            if(c==ga&&(!pair||h1==gb)){target=z;break;}
            for(int j=0;j<4;++j){
                const int d=(j+order)&3, k=g.adj[h0][d];
                if(k<0||locked[k])continue;
                int y=encode(c==k?h0:c,h1==k?h0:h1,k);
                if(mark[y]==stamp)continue;
                mark[y]=stamp;last[y]=z;via[y]=d;queue.push_back(y);
            }
        }
        if(target<0)return PAIR_UNREACHABLE;
        temp.clear();
        while(target!=origin){temp.push_back(via[target]);target=last[target];}
        for(auto it=temp.rbegin();it!=temp.rend();++it)move_blank(*it);
        assert(live[ga]==want[ga] && (gb<0||live[gb]==want[gb]));
        locked[ga]=true;if(gb>=0)locked[gb]=true;
        return int(path.size())>g.t+64?DISTANCE_BUDGET:OK;
    }
    void change_goal(int j,int identity){
        const int k=home[identity],v=want[j];
        if(k==j)return;
        want[j]=identity;want[k]=v;home[identity]=j;home[v]=k;
    }
    Status place_flexible(int ga,int gb,int order){
        // Reverse BFS starts at every legal finishing blank location. The two
        // tracked positions are interchangeable by color only at the start.
        const bool pair=gb>=0;
        if(live[ga]==want[ga]&&(!pair||live[gb]==want[gb]))return place(ga,gb,order);
        const int c0=g.input[want[ga]],c1=pair?g.input[want[gb]]:-1;
        int n0=0,n1=0,first[16],ua=-1,ub=-1;
        std::fill_n(first,16,-1);
        for(int j=0;j<m;++j)if(!locked[j]){
            const int k=g.input[live[j]];n0+=k==c0;n1+=k==c1;
            if(j!=ga&&j!=gb&&j!=g.tail&&ua<0){
                const int y=g.input[want[j]];
                if(first[y]<0)first[y]=j;
                else{ua=j;ub=first[y];}
            }
        }
        if(n0==1&&(!pair||n1==1))return place(ga,gb,order);
        auto encode=[&](int a,int b,int h){return pair?(a*m+b)*m+h:a*m+h;};
        ++stamp;queue.clear();
        for(int k=0;k<m;++k)if(!locked[k]&&k!=ga&&k!=gb){
            const int s=encode(ga,gb,k);queue.push_back(s);mark[s]=stamp;last[s]=-1;
        }
        int target=-1,lab0=-1,lab1=-1;bool repair=false;
        const int want0=want[ga],want1=pair?want[gb]:-1;
        for(size_t i=0;i<queue.size();++i){
            if((i&511)==0 && Clock::now()>=stop)return DEADLINE;
            const int q=queue[i];int a=q/m,b=-1,h=q%m;
            if(pair){b=a%m;a/=m;}
            if(h==blank && g.input[live[a]]==c0 && (!pair||g.input[live[b]]==c1)){
                const int x=live[a],y=pair?live[b]:-1;
                bool odd=x!=want0;
                if(pair){const int prev_b=(want1==x?want0:want1);odd^=y!=prev_b;}
                if(!odd||ua>=0){target=q;lab0=x;lab1=y;repair=odd;break;}
            }
            for(int j=0;j<4;++j){
                const int d=(order+j)&3, k=g.adj[h][d];
                if(k<0||locked[k])continue;
                int id=encode(a==k?h:a,b==k?h:b,k);
                if(mark[id]==stamp)continue;
                mark[id]=stamp;last[id]=q;via[id]=d^2;queue.push_back(id);
            }
        }
        if(target<0)return PAIR_UNREACHABLE;
        flex_switches+=(lab0!=want0)+(pair&&lab1!=want1);
        change_goal(ga,lab0);if(pair)change_goal(gb,lab1);
        if(repair){change_goal(ua,want[ub]);++flex_parities;}
        while(last[target]>=0){move_blank(via[target]);target=last[target];}
        assert(live[ga]==want[ga]&&(!pair||live[gb]==want[gb]));
        locked[ga]=true;if(pair)locked[gb]=true;
        return int(path.size())>g.t+64?DISTANCE_BUDGET:OK;
    }
    Status finish(){
        int cells[4],index[M];std::fill_n(index,m,-1);int ct=0;
        for(int i=0;i<m;++i)if(!locked[i]){index[i]=ct;cells[ct++]=i;}
        assert(ct==4);
        struct State { uint8_t a[4];int z,pre,d; };
        State q[24];int tail=1;
        q[0].z=index[blank];q[0].pre=-1;
        for(int i=0;i<4;++i)q[0].a[i]=live[cells[i]];
        for(int i=0;i<tail;++i){
            bool equal=true;
            for(int j=0;j<4;++j)equal&=q[i].a[j]==want[cells[j]];
            if(equal){
                int directions[24],w=0;for(int k=i;q[k].pre>=0;k=q[k].pre)directions[w++]=q[k].d;
                while(w)move_blank(directions[--w]);
                if(memcmp(live.a,want.a,m))throw runtime_error("wrong identity layout after restore");
                return int(path.size())>g.t?DISTANCE_BUDGET:OK;
            }
            for(int d=0;d<4;++d){
                int j=g.adj[cells[q[i].z]][d];if(j<0||index[j]<0)continue;
                auto f=q[i];swap(f.a[f.z],f.a[index[j]]);f.z=index[j];f.pre=i;f.d=d;
                bool new_state=true;for(int k=0;k<tail;++k)if(!memcmp(f.a,q[k].a,4)){new_state=false;break;}
                if(new_state){assert(tail<24);q[tail++]=f;}
            }
        }
        return SUFFIX_UNREACHABLE;
    }
    Status build(const Assignment& a,int way){
        if(way<2&&a.lb>g.t)return DISTANCE_BUDGET;
        reset(a);
        auto pos=[&](int r,int c){return way&1?c*g.n+r:r*g.n+c;};
        const int order=(2*way+1)&3;
        auto fixing=[&](int first,int second){
            return way<2?place(first,second,order):place_flexible(first,second,order);
        };
        auto place2=[&](int r,int c,int r2,int c2){return fixing(pos(r,c),pos(r2,c2));};
        for(int r=0;r<g.n-2;++r){
            for(int c=0;c<g.n-2;++c) {
                Status s=fixing(pos(r,c),-1);if(s!=OK)return s;
            }
            Status s=place2(r,g.n-2,r,g.n-1);if(s!=OK)return s;
        }
        for(int c=0;c<g.n-2;++c){
            Status s=place2(g.n-2,c,g.n-1,c);if(s!=OK)return s;
        }
        return finish();
    }
};

#ifndef AHC011_NO_MAIN
int main(){
    const auto start=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Grid g;if(!g.read())return 0;
    constexpr auto budget=chrono::milliseconds(AHC011_BUDGET_MS);
    constexpr bool tree_mode=AHC011_TREE_INVENTORY!=0;
    Answer best;
    fallback_search(g,start+budget/11,best);
    const int fallback=best.score;
    const auto search_start=Clock::now();
    const auto boundary=start+budget*73/100;
    mt19937 rng(497619);
    Goals candidates;
    if constexpr(tree_mode)grow_trees(g,boundary,candidates,rng);
    else end_match(g,boundary,candidates,rng);
    const double search_ms=chrono::duration<double,milli>(Clock::now()-search_start).count();
    int legal=0,legal_full=0,full_attempts=0,attempts=0,fix=0,move_fail=0,pair_fail=0,time_fail=0;
    int lower=(1<<29),min_full_moves=-1;
    long long flex_switches=0,flex_parities=0;
    const auto end=start+budget;
    if(!candidates.set.empty()&&Clock::now()<end) {
        Restore restore(g,end);
        struct Ticket {int index,loss;Assignment a;};
        vector<Ticket> samples;
        for(int i=0;i<int(candidates.set.size());++i){
            const auto& b=candidates.set[i];
            if(b.tree!=g.tail&&g.value(b.tree,0)<=best.score)continue;
            Assignment a=assign(g,b.b);
            if(b.tree==g.tail){fix+=a.parity_fix;lower=min(lower,a.lb);}
            samples.push_back({i,-b.tree,a});
        }
        stable_sort(samples.begin(),samples.end(),[](const Ticket& a,const Ticket& b){
            return pair(a.loss,a.a.lb)<pair(b.loss,b.a.lb);
        });
        // Preserve both ordinary schedules on the best candidate if time
        // permits, then spend the remaining equal budget on both new modes.
        vector<pair<int,int>> plan;
        if(!samples.empty()){
            plan.emplace_back(0,0);plan.emplace_back(1,0);
        }
        for(int way=2;way<4;++way)for(int j=0;j<int(samples.size());++j)plan.emplace_back(way,j);
        for(auto [way,j]:plan){
            const auto& s=samples[j];
            if(Clock::now()>=end)break;
            const auto& b=candidates.set[s.index];
            if(way<2 && b.tree==g.tail && min_full_moves>=0 && s.a.lb>=min_full_moves)continue;
            if(b.tree!=g.tail&&g.value(b.tree,0)<=best.score)continue;
            ++attempts;full_attempts+=(b.tree==g.tail);
            const auto result=restore.build(s.a,way);
            if(result==Restore::DEADLINE){++time_fail;break;}
            if(result==Restore::DISTANCE_BUDGET){++move_fail;continue;}
            if(result!=Restore::OK){++pair_fail;continue;}
            ++legal;
            if(b.tree==g.tail){
                ++legal_full;
                int k=restore.path.size();
                min_full_moves=min_full_moves<0?k:min(k,min_full_moves);
            }
            best.improve(g,b.tree,restore.path);
        }
        flex_switches=restore.flex_switches;flex_parities=restore.flex_parities;
    }
    // Validate emitted moves, not merely the high-scoring unconstrained goal.
    Board v=g.input;int blank=g.blank;
    for(char d:best.path){
        int k=find(MOVE,MOVE+4,d)-MOVE;
        if(k>=4||g.adj[blank][k]<0)throw runtime_error("bad emitted move");
        int j=g.adj[blank][k];swap(v[j],v[blank]);blank=j;
    }
    auto e=g.eval(v);
    if(int(best.path.size())>g.t||e.tree!=best.tree||best.score!=g.value(e.tree,best.path.size()))
        throw runtime_error("bad emitted score");
    cout<<best.path<<'\n';
    cerr<<"{\"tree_mode\":"<<tree_mode<<",\"n\":"<<g.n<<",\"t\":"<<g.t
        <<",\"actual\":"<<best.score<<",\"s\":"<<best.tree<<",\"k\":"<<best.path.size()
        <<",\"fallback\":"<<fallback<<",\"goal_peak\":"<<candidates.best_tree<<",\"goal_near\":"<<candidates.near
        <<",\"goals_seen\":"<<candidates.seen<<",\"full_seen\":"<<candidates.seen_full
        <<",\"goals_kept\":"<<candidates.set.size()<<",\"full_attempts\":"<<full_attempts
        <<",\"attempts\":"<<attempts<<",\"legal_restorations\":"<<legal<<",\"legal_full\":"<<legal_full
        <<",\"parity_fixes\":"<<fix<<",\"move_fail\":"<<move_fail<<",\"reach_fail\":"<<pair_fail<<",\"time_fail\":"<<time_fail
        <<",\"lower_bound\":"<<(lower==(1<<29)?-1:lower)<<",\"best_full_k\":"<<min_full_moves
        <<",\"flex_switches\":"<<flex_switches<<",\"flex_parities\":"<<flex_parities
        <<",\"target_ms\":"<<fixed<<setprecision(3)<<search_ms<<"}\n";
}
#endif
