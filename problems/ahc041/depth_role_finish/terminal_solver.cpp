#pragma GCC optimize("O3")
#include <bits/stdc++.h>
// MIT, from own library: https://github.com/tokotoko7777/ahc-workspace/blob/3e6e4f9ea3ea3d9e65c0bd7e7a07e1e2fdccf908/library/bounded-depth-forest.hpp
#ifndef AHC041_TIME
#define AHC041_TIME 1350
#endif
#ifndef AHC041_MODE
#define AHC041_MODE 4
#endif
#ifndef AHC041_TRACE
#define AHC041_TRACE 0
#endif
#include <cassert>
#include <vector>

// Incrementally reparent subtrees of a forest with a depth bound. Depth of
// roots is zero. Objective is sum(weight[v] * (1 + depth[v])).
// Does not store the underlying graph: the caller decides which edges exist.
class BoundedDepthForest {
    int cap_;
    std::vector<int> parent_,depth_,first_,next_,previous_,buffer_;
    std::vector<long long> weights_;
    long long score_=0;
    void attach(int v,int p) {
        parent_[v]=p;
        previous_[v]=-1;
        next_[v]=p<0 ? -1 : first_[p];
        if(next_[v]>=0) previous_[next_[v]]=v;
        if(p>=0) first_[p]=v;
    }
    void detach(int v) {
        const int l=previous_[v],r=next_[v],p=parent_[v];
        if(l>=0) next_[l]=r;
        else if(p>=0) first_[p]=r;
        if(r>=0) previous_[r]=l;
    }
public:
    BoundedDepthForest(const std::vector<int>& parents,const std::vector<long long>& weights,
                       int cap)
        : cap_(cap),parent_(parents.size(),-1),depth_(parents.size()),
          first_(parents.size(),-1),next_(parents.size(),-1),previous_(parents.size(),-1),
          weights_(weights) {
        const int n=parents.size();
        assert(cap>=0 && int(weights.size())==n);
        buffer_.reserve(n);
        for(int i=0;i<n;++i) {
            const int p=parents[i];
            assert(-1<=p && p<n && p!=i);
            attach(i,p);
            if(p<0) buffer_.push_back(i);
        }
        for(int i=0;i<int(buffer_.size());++i) {
            const int v=buffer_[i];
            assert(depth_[v]<=cap_);
            score_+=weights_[v]*(depth_[v]+1);
            for(int u=first_[v];u>=0;u=next_[u]) {
                depth_[u]=depth_[v]+1;
                buffer_.push_back(u);
            }
        }
        assert(int(buffer_.size())==n);
    }
    const std::vector<int>& parents() const {return parent_;}
    const std::vector<int>& depths() const {return depth_;}
    long long score() const {return score_;}
    template<class Function>
    void for_each_child(int v,Function action) const {
        assert(0<=v && v<int(parent_.size()));
        for(int u=first_[v];u>=0;u=next_[u]) action(u);
    }

    // O(size of moved subtree); rejects no-ops, cycles and excessive depth.
    // Accept receives the exact signed change only if this move is feasible.
    template<class Accept>
    bool try_reparent(int v,int p,Accept accept) {
        const int n=parent_.size();
        assert(0<=v && v<n && -1<=p && p<n);
        if(p==v || parent_[v]==p) return false;
        const int delta=(p<0 ? 0 : depth_[p]+1)-depth_[v];
        buffer_.clear();
        buffer_.push_back(v);
        long long weight=0;
        for(int i=0;i<int(buffer_.size());++i) {
            const int u=buffer_[i];
            if(u==p || depth_[u]+delta>cap_) return false;
            weight+=weights_[u];
            for(int child=first_[u];child>=0;child=next_[child]) buffer_.push_back(child);
        }
        const long long gain=weight*delta;
        if(!accept(gain)) return false;
        detach(v);attach(v,p);
        for(int u:buffer_) depth_[u]+=delta;
        score_+=gain;
        return true;
    }
};

using namespace std;
using Clock=chrono::steady_clock;
constexpr int DMAX=10;
struct RNG {
    uint32_t s=134917841;
    uint32_t next(){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
    double unit(){return (next()+0.5)/4294967296.0;}
};
struct Board {
    int n,H,words;
    vector<vector<int>> adj;
    vector<uint64_t> bits;
    vector<long long> weight;
    Board(int N,int h,vector<long long> w):n(N),H(h),words((N+63)/64),adj(N),bits(N*words),weight(move(w)){}
    void add(int a,int b){
        adj[a].push_back(b);adj[b].push_back(a);
        bits[a*words+b/64]|=1ULL<<(b%64);
        bits[b*words+a/64]|=1ULL<<(a%64);
    }
    bool edge(int a,int b)const{return bits[a*words+b/64]>>(b%64)&1ULL;}
    BoundedDepthForest construct(RNG& rng)const{
        vector<int> order(n),cost(n),p(n,-2);
        for(int i=0;i<n;i++)order[i]=i,cost[i]=int(weight[i])*3+rng.next()%120;
        auto comp=[&](int a,int b){return pair(cost[a],a)<pair(cost[b],b);};
        sort(order.begin(),order.end(),comp);
        auto dfs=[&](auto&& self,int v,int d)->void{
            if(d==H)return;
            vector<int> q;
            for(int a:adj[v])if(p[a]==-2)q.push_back(a);
            sort(q.begin(),q.end(),comp);
            for(int u:q)if(p[u]==-2)p[u]=v,self(self,u,d+1);
        };
        for(int v:order)if(p[v]==-2)p[v]=-1,dfs(dfs,v,0);
        return {p,weight,H};
    }
};

struct Certificate {
    unsigned maskV=1,maskU=1,shared=0;
    int mustV=-1,mustU=-1;
    bool connected=false;
};
struct PairMove {int a,b,score;};

struct DepthLabels {
    const Board& g;
    vector<int> level;
    vector<array<uint16_t,DMAX+1>> count;
    long long score=0;
    DepthLabels(const Board& board,const vector<int>& d):g(board),level(d),count(g.n){
        for(int i=0;i<g.n;i++){
            assert(0<=d[i]&&d[i]<=g.H);
            score+=g.weight[i]*(d[i]+1);
            for(int j:g.adj[i])++count[i][d[j]];
        }
    }
    bool legal_one(int v,int a)const{
        if(a<0||a>g.H||(a>0&&count[v][a-1]==0))return false;
        const int d=level[v];
        if(d==a)return true;
        for(int y:g.adj[v])if(level[y]==d+1&&count[y][d]==1)return false;
        return true;
    }
    // Used only as part of an accepted atomic change. The transient half-state
    // in a pair commit does not need to be a forest.
    void apply(int v,int a){
        const int b=level[v];
        if(a==b)return;
        for(int y:g.adj[v]){assert(count[y][b]>0);--count[y][b];++count[y][a];}
        score+=g.weight[v]*(a-b);
        level[v]=a;
    }
    Certificate certificate(int v,int u)const{
        Certificate c;
        c.connected=g.edge(v,u);
        const int dv=level[v],du=level[u];
        for(int h=0;h<g.H;h++){
            if(count[v][h]>(c.connected&&du==h))c.maskV|=2U<<h;
            if(count[u][h]>(c.connected&&dv==h))c.maskU|=2U<<h;
        }
        for(int y:g.adj[v])if(y!=u&&level[y]>0){
            const int a=level[y]-1;
            const bool both=g.edge(u,y);
            if(count[y][a]==int(dv==a)+int(both&&du==a)){
                if(both)c.shared|=1U<<a;
                else c.mustV=a;
            }
        }
        for(int y:g.adj[u])if(y!=v&&level[y]>0&&!g.edge(v,y)){
            const int a=level[y]-1;
            if(count[y][a]==int(du==a))c.mustU=a;
        }
        return c;
    }
    bool feasible_pair(const Certificate& c,int a,int b)const{
        if(a<0||a>g.H||b<0||b>g.H)return false;
        if((c.mustV>=0&&c.mustV!=a)||(c.mustU>=0&&c.mustU!=b))return false;
        if(c.shared&~((1U<<a)|(1U<<b)))return false;
        if(!(c.maskV&(1U<<a))&&!(c.connected&&b+1==a))return false;
        if(!(c.maskU&(1U<<b))&&!(c.connected&&a+1==b))return false;
        return true;
    }
    // O(H + deg(u) + deg(v)): fix a; each remaining outside requirement
    // either forces one b or contradicts another requirement. Among allowed
    // b the largest is best because the official weights are positive.
    PairMove best_pair(int v,int u,uint32_t tie)const{
        const auto c=certificate(v,u);
        const int wv=g.weight[v],wu=g.weight[u];
        PairMove best{level[v],level[u],wv*level[v]+wu*level[u]};
        const int lo=c.mustV<0?0:c.mustV,hi=c.mustV<0?g.H:c.mustV;
        for(int i=lo;i<=hi;i++){
            const int a=(tie&1)?i:hi-(i-lo);
            unsigned options=c.maskU;
            if(c.connected&&a<g.H)options|=2U<<a;
            if(c.mustU>=0)options&=1U<<c.mustU;
            if(!(c.maskV&(1U<<a))){
                if(!c.connected||a==0)continue;
                options&=1U<<(a-1);
            }
            const unsigned wanted=c.shared&~(1U<<a);
            if(wanted){
                if(wanted&(wanted-1))continue;
                options&=wanted;
            }
            if(options){
                const int b=std::bit_width(options)-1;
                int s=a*wv+b*wu;
                if(s>best.score||(s==best.score&&a!=level[v]&&(tie&2)))
                    best={a,b,s};
            }
        }
        return best;
    }
    vector<int> parents(const vector<int>& prefer)const{
        vector<int> p(g.n,-1);
        for(int i=0;i<g.n;i++)if(level[i]>0){
            const int q=prefer[i];
            if(q>=0&&g.edge(i,q)&&level[q]+1==level[i])p[i]=q;
            else for(int j:g.adj[i])if(level[j]+1==level[i]){p[i]=j;break;}
            assert(p[i]>=0);
        }
        return p;
    }
};

struct Stats {
    long long tree=0,treeOK=0,treeMoved=0,single=0,singleOK=0,singleMoved=0,
              pairs=0,pairMoved=0,pairGain=0,both=0,pairRequired=0;
};
struct Incumbent {
    vector<int> p;
    long long score;
    void maybe(const BoundedDepthForest& t){
        if(t.score()>score){score=t.score();p=t.parents();}
    }
};
uint64_t hash_parents(const vector<int>& p){
    uint64_t h=1469598103934665603ULL;
    for(int i:p){h^=uint64_t(i+3);h*=1099511628211ULL;}
    return h;
}
void old_steps(const Board& g,RNG& rng,BoundedDepthForest& forest,Incumbent& best,Stats& log,double temp,int count){
    for(int k=0;k<count;k++){
        int v=rng.next()%g.n,d=g.adj[v].size();
        unsigned x=rng.next()%(d+1);
        int p=int(x)==d?-1:g.adj[v][x];
        auto accept=[&](long long z){++log.treeOK;return z>=0||rng.unit()<exp(z/temp);};
        ++log.tree;
        if(forest.try_reparent(v,p,accept)){++log.treeMoved;best.maybe(forest);}
    }
}
void label_stage(const Board& g,RNG& rng,Incumbent& best,const Clock::time_point& global,
                 const Clock::time_point& deadline,Stats& log){
    const auto previous=best.p;
    const BoundedDepthForest forest(previous,g.weight,g.H);
    DepthLabels here(g,forest.depths());
    vector<int> bestLevel;
    long long saved=best.score;
    while(Clock::now()<deadline){
        const double ms=chrono::duration<double,milli>(Clock::now()-global).count();
        const double temp=48.*pow(.046,clamp(ms/AHC041_TIME,0.,1.));
        for(int iter=0;iter<192;iter++){
            const int v=rng.next()%g.n,d=here.level[v],deg=g.adj[v].size();
            if(AHC041_MODE==2&&iter%4==0){
                ++log.pairs;
                // Prefer a pair that can share an exclusive dependent, but
                // also try adjacent pairs and unconstrained distance 2 pairs.
                const uint32_t route=rng.next();
                int u=g.adj[v][route%deg];
                if(route&0x100){
                    if(route&0x200)
                        for(int j:g.adj[v])if(here.level[j]==d+1&&here.count[j][d]==1){u=j;break;}
                    const auto& targets=g.adj[u];
                    u=targets[rng.next()%targets.size()];
                    if(u==v)u=g.adj[v][rng.next()%deg];
                }
                auto chosen=here.best_pair(v,u,rng.next());
                const bool A=chosen.a!=d,B=chosen.b!=here.level[u];
                if(!A&&!B)continue;
                ++log.pairMoved;
                if(A&&B){
                    ++log.both;
                    if(AHC041_TRACE&&(!here.legal_one(v,chosen.a)||!here.legal_one(u,chosen.b)))
                        ++log.pairRequired;
                }
                if(chosen.score>g.weight[v]*d+g.weight[u]*here.level[u])++log.pairGain;
                here.apply(v,chosen.a);here.apply(u,chosen.b);
            }else{
                ++log.single;
                const int q=rng.next()%(deg+1);
                const int a=q==deg?0:here.level[g.adj[v][q]]+1;
                if(a==d||!here.legal_one(v,a))continue;
                ++log.singleOK;
                const long long z=g.weight[v]*(a-d);
                if(z>=0||rng.unit()<exp(z/temp)){here.apply(v,a);++log.singleMoved;}
            }
            if(here.score>saved){saved=here.score;bestLevel=here.level;}
        }
    }
    if(saved>best.score){
        DepthLabels final(g,bestLevel);
        best.p=final.parents(previous);
        best.score=saved;
    }
}

struct PairCatalog {
    vector<pair<int,int>> pairs;
    vector<vector<int>> incidence;
    vector<vector<int>> ball;
    bool complete=true;
    explicit PairCatalog(const Board& g,const Clock::time_point deadline):incidence(g.n),ball(g.n){
        vector<int> marker(g.n,-1);
        for(int a=0;a<g.n;a++){
            if((a&15)==0&&Clock::now()>=deadline){complete=false;return;}
            auto& list=ball[a];
            auto add=[&](int b){if(marker[b]!=a){marker[b]=a;list.push_back(b);}};
            add(a);
            for(int b:g.adj[a]){add(b);for(int c:g.adj[b])add(c);}
            sort(list.begin(),list.end());
            for(int b:list)if(a<b){
                int id=pairs.size();
                pairs.emplace_back(a,b);incidence[a].push_back(id);incidence[b].push_back(id);
            }
        }
    }
};

struct FinishStats {
    long long count=0, evaluations=0, accepted=0, gain=0, both=0, required=0;
};

// Exact greedy: best two-label improvement over every distance<=2 pair.
// A one-vertex improvement is included by leaving the other label unchanged.
// Pair constraints depend only on levels within distance two of an endpoint.
FinishStats finish_exact(const Board& g,Incumbent& best,const Clock::time_point deadline,
                         bool rescan=false, vector<int>* tape=nullptr){
    const auto orig=best.p;
    const BoundedDepthForest prior(orig,g.weight,g.H);
    DepthLabels state(g,prior.depths());
    const PairCatalog catalog(g,deadline);
    FinishStats stats;
    if(!catalog.complete)return stats;
    const int M=catalog.pairs.size();
    stats.count=M;
    using Entry=tuple<int,int,int,int,int>; // gain, -ID, generation, new_a,new_b
    priority_queue<Entry> heap;
    vector<int> revision(M),marked(M);
    int iteration=0;
    bool time_left=true;
    auto update=[&](int j){
        if((stats.evaluations&127)==0&&Clock::now()>=deadline){time_left=false;return;}
        ++stats.evaluations;
        const auto [a,b]=catalog.pairs[j];
        const auto q=state.best_pair(a,b,0);
        const int gain=q.score-g.weight[a]*state.level[a]-g.weight[b]*state.level[b];
        ++revision[j];
        if(gain>0)heap.emplace(gain,-j,revision[j],q.a,q.b);
    };
    for(int j=0;j<M&&time_left;j++)update(j);
    while(time_left&&!heap.empty()&&Clock::now()<deadline){
        auto [delta,antiId,version,x,y]=heap.top();heap.pop();
        const int id=-antiId;
        if(version!=revision[id])continue;
        const auto [a,b]=catalog.pairs[id];
        const bool changeA=state.level[a]!=x,changeB=state.level[b]!=y;
        if(AHC041_TRACE||tape){
            assert(state.feasible_pair(state.certificate(a,b),x,y));
            if(changeA&&changeB){
                ++stats.both;
                if(!state.legal_one(a,x)||!state.legal_one(b,y))++stats.required;
            }
        }
        if(tape){tape->push_back(id);tape->push_back(x);tape->push_back(y);tape->push_back(delta);}
        state.apply(a,x);state.apply(b,y);
        ++stats.accepted;stats.gain+=delta;
        assert(state.score==best.score+stats.gain);
        if(rescan){
            heap=priority_queue<Entry>{};
            for(int j=0;j<M&&time_left;j++)update(j);
        }else{
            ++iteration;
            auto edges=[&](int a){
                for(int q:catalog.ball[a])for(int j:catalog.incidence[q])if(marked[j]!=iteration){
                    marked[j]=iteration;update(j);
                    if(!time_left)return;
                }
            };
            if(changeA)edges(a);
            if(changeB&&time_left)edges(b);
        }
    }
    if(stats.gain>0){
        best.p=state.parents(orig);
        best.score=state.score;
    }
    return stats;
}

void continuous(const Board& g,RNG& rng,const Clock::time_point start,BoundedDepthForest& forest,
                Incumbent& best,Stats& log,const Clock::time_point stop){
    while(Clock::now()<stop){
        const double ms=chrono::duration<double,milli>(Clock::now()-start).count();
        const double temp=124.*pow(.018,clamp(ms/AHC041_TIME,0.,1.));
        old_steps(g,rng,forest,best,log,temp,256);
    }
}

#ifndef AHC041_TEST
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    int n,m,H;
    if(!(cin>>n>>m>>H))return 1;
    vector<long long> w(n);
    for(auto& v:w)cin>>v;
    Board g(n,H,move(w));
    for(int i=0,a,b;i<m;i++){cin>>a>>b;g.add(a,b);}
    const auto start=Clock::now();
    const auto end=start+chrono::milliseconds(AHC041_TIME);
    RNG rng;
    auto forest=g.construct(rng);
    Incumbent best{forest.parents(),forest.score()};
    for(int i=0;i<12;i++){
        auto other=g.construct(rng);
        if(other.score()>forest.score())forest=move(other);
        best.maybe(forest);
    }
    Stats log;
    if(AHC041_MODE>=3){
        constexpr int FINISH_MS=62;
        const auto split=end-chrono::milliseconds(FINISH_MS);
        continuous(g,rng,start,forest,best,log,split);
        const long long pre=best.score+1;
        const auto hash=hash_parents(best.p);
        FinishStats stats;
        if(AHC041_MODE==4)stats=finish_exact(g,best,end);
        else continuous(g,rng,start,forest,best,log,end);
        for(int v=0;v<n;v++)cout<<best.p[v]<<(v+1==n?'\n':' ');
        if(AHC041_TRACE){
            cerr<<"Model = "<<best.score+1<<'\n';
            cerr<<"prefix "<<pre<<' '<<hash<<'\n';
            cerr<<"finish "<<stats.count<<' '<<stats.evaluations<<' '<<stats.accepted<<' '
                <<stats.gain<<' '<<stats.both<<' '<<stats.required<<'\n';
            cerr<<"counts "<<log.tree<<' '<<log.treeOK<<' '<<log.treeMoved<<" 0 0 0 0 0 0 0 0\n";
        }
        return 0;
    }
    // Fixed-work, same complete initial depth-label and parent state on all
    // staged arms, unaffected by wall-time interpolation jitter.
    for(int i=0;i<384;i++)
        old_steps(g,rng,forest,best,log,124.*pow(.40,i/383.),256);
    const long long common=best.score;
    const auto hash=hash_parents(best.p);
    for(int stage=0;stage<6&&Clock::now()<end;stage++){
        const auto phase_end=start+chrono::microseconds(1000L*AHC041_TIME*(stage+1)/6);
        if(AHC041_MODE>0&&stage%2==0)label_stage(g,rng,best,start,phase_end,log);
        else{
            forest=BoundedDepthForest(best.p,g.weight,g.H);
            while(Clock::now()<phase_end){
                const double ms=chrono::duration<double,milli>(Clock::now()-start).count();
                const double temp=48.*pow(.046,clamp(ms/AHC041_TIME,0.,1.));
                old_steps(g,rng,forest,best,log,temp,192);
            }
        }
    }
    for(int v=0;v<n;v++)cout<<best.p[v]<<(v+1==n?'\n':' ');
    if(AHC041_TRACE){
        cerr<<"Model = "<<best.score+1<<'\n';
        cerr<<"common "<<common+1<<' '<<hash<<'\n';
        cerr<<"counts "<<log.tree<<' '<<log.treeOK<<' '<<log.treeMoved<<' '<<log.single<<' '
            <<log.singleOK<<' '<<log.singleMoved<<' '<<log.pairs<<' '<<log.pairMoved<<' '
            <<log.pairGain<<' '<<log.both<<' '<<log.pairRequired<<'\n';
    }
}
#endif
