#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <bitset>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <tuple>
#include <unordered_set>
#include <vector>

static constexpr int Cells=900,Robots=10,Keys=10,Depth=3;
static constexpr std::array<int,4> reverse_dir{1,0,3,2};
static constexpr char Symbol[]="UDLRS";
using Clock=std::chrono::steady_clock;
using Position=std::array<int,Robots>;
using Controller=std::array<std::array<int,Robots>,Keys>;

uint64_t scramble(uint64_t x) {
    x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
    x=(x^(x>>27))*0x94d049bb133111ebULL;
    return x^(x>>31);
}
struct State {
    Position pos{};
    std::bitset<Cells> seen;
    uint64_t signature=0;
    int gained=0;
    int neighborhood=0;
    std::array<int,Depth> commands{};
};
struct Solution {
    Controller keys{};
    std::vector<int> route;
};

struct Problem {
    int n,m,k;
    Position start{};
    std::vector<std::array<int,4>> grid;
    std::vector<uint64_t> token;
    bool read() {
        if(!(std::cin>>n>>m>>k) || n*n>Cells || m!=Robots || k!=Keys) return false;
        grid.resize(n*n);
        token.resize(n*n);
        for(int v=0;v<n*n;++v) {
            grid[v].fill(v);
            token[v]=scramble(0x9e3779b97f4a7c15ULL+v);
        }
        for(int i=0,r,c;i<m;++i) {std::cin>>r>>c;start[i]=r*n+c;}
        for(int r=0;r<n;++r) {
            std::string row;std::cin>>row;
            for(int c=0;c+1<n;++c) if(row[c]=='0') grid[r*n+c][3]=r*n+c+1,grid[r*n+c+1][2]=r*n+c;
        }
        for(int r=0;r+1<n;++r) {
            std::string row;std::cin>>row;
            for(int c=0;c<n;++c) if(row[c]=='0') grid[r*n+c][1]=(r+1)*n+c,grid[(r+1)*n+c][0]=r*n+c;
        }
        return true;
    }
    Controller layouts(int mode,bool different) const {
        Controller a{};
        for(int button=0;button<k;++button) a[button].fill(button%4);
        if(!different) return a;
        constexpr int compass[]{0,3,1,2};
        for(int i=0;i<m;++i) {
            int r=start[i]/n,c=start[i]%n;
            int rotation=((r>=n/2)?2:0)^((c>=n/2)?1:0);
            if(mode>0) rotation=scramble(912324ULL*(mode+9)+43233ULL*i)%4;
            for(int j=0;j<4;++j) a[j+4][i]=compass[(rotation+j)%4];
            for(int j=8;j<10;++j) a[j][i]=scramble(9173ULL*(mode+1)+1153ULL*i+5893ULL*j)%5;
        }
        return a;
    }
    State initial() const {
        State s;
        s.pos=start;
        for(int v:start) if(!s.seen[v]) {
            s.seen.set(v);s.signature^=token[v];++s.gained;
        }
        return s;
    }
    bool move(State& s,const Controller& c,int button) const {
        bool any=false;
        for(int i=0;i<m;++i) {
            int p=s.pos[i];
            int direction=c[button][i];
            int v=(direction==4) ? p : grid[p][direction];
            any|=p!=v;
            s.pos[i]=v;
            if(!s.seen[v]) s.seen.set(v),++s.gained,s.signature^=token[v];
        }
        return any;
    }
    int fallback_dir(const State& s,int mode) const {
        std::vector<int> dist(n*n,-1),action(n*n,-1),q;
        for(int i=0;i<n*n;++i) if(!s.seen[i]) {
            dist[i]=0;
            q.push_back(i);
        }
        for(int j=0;j<int(q.size());++j) for(int step=0;step<4;++step) {
            int direction=(step+mode)%4;
            int p=q[j],v=grid[p][direction];
            if(dist[v]<0) dist[v]=dist[p]+1,action[v]=reverse_dir[direction],q.push_back(v);
        }
        int best=-1;
        for(int p:s.pos) if(best<0 || dist[p]<dist[best]) best=p;
        return action[best];
    }
    std::vector<int> find_actions(const State& current,const Controller& config,
                                  const std::vector<int>& keys,int mode) const {
        std::vector<State> beam{current},next;
        const int width=std::max(7,120/int(keys.size()));
        double highest=0.;
        std::vector<int> chosen;
        for(int depth=0;depth<Depth && !beam.empty();++depth) {
            next.clear();
            std::unordered_set<uint64_t> checked;
            checked.reserve(2*width*keys.size());
            for(const State& base:beam) for(int key:keys) {
                State node=base;
                if(!move(node,config,key)) continue;
                uint64_t hash=node.signature;
                node.neighborhood=0;
                for(int i=0;i<m;++i) {
                    int v=node.pos[i];
                    hash^=scramble(8921ULL*(i+300)+v);
                    for(int u:grid[v]) node.neighborhood+=!node.seen[u];
                }
                if(!checked.insert(hash).second) continue;
                node.commands[depth]=key;
                const int gain=node.gained-current.gained;
                const double score=gain/(depth+1.75)+.0001*node.neighborhood;
                if(gain>0 && score>highest) {
                    highest=score;
                    chosen.assign(node.commands.begin(),node.commands.begin()+depth+1);
                }
                next.push_back(std::move(node));
            }
            const auto cmp=[&](const State& a,const State& b) {
                return std::tuple(a.gained,a.neighborhood,scramble(a.signature+mode))>
                       std::tuple(b.gained,b.neighborhood,scramble(b.signature+mode));
            };
            if(int(next.size())>width) {
                std::nth_element(next.begin(),next.begin()+width,next.end(),cmp);
                next.resize(width);
            }
            beam.swap(next);
        }
        return chosen;
    }
    Solution dfs() const {
        Solution result{layouts(0,false),{}};
        State s=initial();
        std::vector<unsigned char> visited(n*n);
        auto browse=[&](auto&& self,int v)->void {
            visited[v]=1;
            for(int direction=0;direction<4;++direction) {
                int u=grid[v][direction];
                if(visited[u] || s.gained==n*n) continue;
                result.route.push_back(direction);move(s,result.keys,direction);
                self(self,u);
                if(s.gained<n*n) {
                    result.route.push_back(reverse_dir[direction]);
                    move(s,result.keys,reverse_dir[direction]);
                }
            }
        };
        browse(browse,start[0]);
        return result;
    }
    Solution optimize_layout(int mode,const Controller& config,Clock::time_point stop) const {
        Solution result{config,{}};
        std::vector<int> keys;
        for(int i=0;i<k;++i)
            if(std::none_of(keys.begin(),keys.end(),[&](int j){return result.keys[i]==result.keys[j];}))
                keys.push_back(i);
        State cur=initial();
        while(cur.gained<n*n && int(result.route.size())<2*n*n) {
            if(Clock::now()>=stop) return {};
            auto picks=find_actions(cur,result.keys,keys,mode);
            if(picks.empty()) picks.push_back(fallback_dir(cur,mode));
            for(int j:picks) {
                result.route.push_back(j);
                move(cur,result.keys,j);
                if(cur.gained==n*n || int(result.route.size())==2*n*n) break;
            }
        }
        if(cur.gained<n*n) return {};
        return result;
    }
    Solution optimize(int mode,bool different,Clock::time_point stop) const {
        return optimize_layout(mode,layouts(mode,different),stop);
    }
#ifdef AHC052_ADAPT_KEYS
    Controller adapt(const Solution& prior,int phase) const {
        Controller next=prior.keys;
        State point=initial();
        std::array<int,Keys> times{};
        const auto length=int(prior.route.size());
        const int fraction[]{3,4,5,6,7,5,6,7};
        const int prefix=std::min(std::max(0,length-1),length*fraction[phase]/8);
        for(int t=0;t<length;++t) {
            const int key=prior.route[t];
            ++times[key];
            if(t<prefix) move(point,prior.keys,key);
        }
        std::vector<int> free_keys{4,5,6,7,8,9};
        std::stable_sort(free_keys.begin(),free_keys.end(),[&](int a,int b){
            return times[a]<times[b];
        });
        const int key=free_keys[phase%3];
        std::vector<unsigned char> assigned(n*n);
        for(int step=0;step<m;++step) {
            const int i=(step+phase)%m,origin=point.pos[i];
            std::vector<int> q{origin},distance(n*n,-1),direction(n*n,-1);
            distance[origin]=0;
            for(int d=0;d<int(q.size());++d) for(int a=0;a<4;++a) {
                int v=grid[q[d]][(a+phase)%4];
                if(distance[v]<0) {
                    distance[v]=distance[q[d]]+1;
                    direction[v]=(q[d]==origin)?(a+phase)%4:direction[q[d]];
                    q.push_back(v);
                }
            }
            int target=-1;
            long long rank=std::numeric_limits<long long>::max();
            for(int v=0;v<n*n;++v) if(!point.seen[v]) {
                long long priority=(distance[v]+10*assigned[v])*64+
                    (scramble(20157ULL*v+81*phase+143*i)&31);
                if(priority<rank) target=v,rank=priority;
            }
            if(target>=0) {
                assigned[target]=1;
                const int a=direction[target];
                if(a>=0 && (phase<5 || i%2==phase%2)) next[key][i]=a;
            }
        }
        if(std::count(next.begin(),next.end(),next[key])>1) {
            int i=int(scramble(2174236+phase*813ULL)%m);
            next[key][i]=(next[key][i]+1+phase%3)%5;
        }
        return next;
    }
#endif

};

// AHC052: exact evaluation of changing a short block of a fixed controller word.
// https://atcoder.jp/contests/ahc052/tasks/ahc052_a
#include <cmath>
#include <cassert>
namespace trace_edit {
constexpr int MaxLength=2*Cells;
constexpr int Stride=MaxLength+1;
struct Edit {int at=0,erase=0,insert=0,add[6]{};};
struct Meter {
    long long candidates=0, shortsteps=0, fullsuffix=0, dirty=0, accepted=0;
    long long deletes=0, repaired=0, repairs_offered=0, complete_improved=0;
    int max_missing=0;
};
struct Random {
    uint64_t word;
    uint64_t next() {
        word^=word<<13;word^=word>>7;word^=word<<17;
        return word;
    }
    int below(int n){ return n>0?int(next()%unsigned(n)):0; }
    double real(){return double(next()>>11)*0x1.0p-53;}
};
struct Trace {
    const Problem& problem;
    const Controller& keys;
    std::vector<int> route;
    int ncell=0,length=0,missing=0,num_missing=0;
    uint16_t jump[Robots][Keys][Cells];
    uint16_t trace[Robots][Stride];
    int mark[Cells]{},delta[Cells]{},touched[Cells],count[Cells]{};
    int head[Cells],link[Robots][Stride],missed[Cells],action_mask[Robots][5]{};
    int epoch=0,used=0;
    Trace(const Problem& p,const Solution& s):problem(p),keys(s.keys),route(s.route),ncell(p.n*p.n){
        for(int r=0;r<Robots;++r)for(int k=0;k<Keys;++k){
            int a=keys[k][r];
            action_mask[r][a]|=1<<k;
            auto* dst=jump[r][k];
            const auto* g=p.grid.data();
            for(int v=0;v<ncell;++v)dst[v]=(a==4?v:g[v][a]);
        }
        reset();
    }
    void reset() {
        length=int(route.size());
        assert(0<=length&&length<=MaxLength);
        for(int i=0;i<ncell;++i){count[i]=0;head[i]=-1;}
        const auto* seq=route.data();
        for(int r=0;r<Robots;++r){
            int u=problem.start[r];
            for(int t=0;t<=length;++t){
                if(t)u=jump[r][seq[t-1]][u];
                trace[r][t]=u;
                link[r][t]=head[u];head[u]=r*Stride+t;
                ++count[u];
            }
        }
        missing=num_missing=0;
        for(int x=0;x<ncell;++x)if(!count[x])missed[num_missing++]=x;
        missing=num_missing;
    }
    inline void change(int v,int z) {
        if(mark[v]==epoch)delta[v]+=z;
        else {mark[v]=epoch;delta[v]=z;touched[used++]=v;}
    }
    // Ends old removed block at time r. Compare new time at+insert+j
    // against old time r+j. Once positions agree for a robot, all later
    // commands for that robot agree, so every later visit cancels exactly.
    int assess(const Edit& e,Meter& m) {
        assert(e.at>=0&&e.at+e.erase<=length&&e.insert>=0&&e.insert<=6);
        ++epoch;used=0;++m.candidates;
        const int r=e.at+e.erase;
        m.fullsuffix+=static_cast<long long>(length-r)*Robots;
        const auto* seq=route.data();
        for(int i=0;i<Robots;++i) {
            const auto* old=trace[i];
            for(int t=e.at+1;t<=r;++t)change(old[t],-1);
            int p=old[e.at];
            for(int t=0;t<e.insert;++t){p=jump[i][e.add[t]][p];change(p,1);}
            int t=r;
            for(;t<length&&p!=old[t];++t) {
                p=jump[i][seq[t]][p];
                if(p!=old[t+1]){change(old[t+1],-1);change(p,1);}
            }
            m.shortsteps+=t-r;
        }
        int ans=missing;
        for(int i=0;i<used;++i) {
            const int v=touched[i],c=count[v]+delta[v];
            assert(c>=0);
            ans+=int(c==0)-int(count[v]==0);
        }
        m.dirty+=used;
        return ans;
    }
    int complete_assess(const Edit& e) const {
        int visits[Cells]{};
        const auto* seq=route.data();
        for(int r=0;r<Robots;++r){
            int v=problem.start[r];
            ++visits[v];
            for(int t=0;t<e.at;++t){v=jump[r][seq[t]][v];++visits[v];}
            for(int t=0;t<e.insert;++t){v=jump[r][e.add[t]][v];++visits[v];}
            for(int t=e.at+e.erase;t<length;++t){v=jump[r][seq[t]][v];++visits[v];}
        }
        int zeros=0;
        for(int i=0;i<ncell;++i)zeros+=visits[i]==0;
        return zeros;
    }
    void commit(const Edit& e,int expected) {
        route.erase(route.begin()+e.at,route.begin()+e.at+e.erase);
        route.insert(route.begin()+e.at,e.add,e.add+e.insert);
        reset();
        assert(missing==expected);
    }
    Edit propose(Random& rnd,Meter& m) const {
        Edit e;
        if(missing>0&&rnd.below(100)<32) {
            const int v=missed[rnd.below(num_missing)];
            int first=rnd.below(4),samples=0;
            for(int a=0;a<4;++a) {
                const int d=(first+a)%4,w=problem.grid[v][d];
                if(w==v)continue;
                for(int id=head[w];id>=0;) {
                    int r=id/Stride,t=id%Stride;
                    const unsigned mask=action_mask[r][reverse_dir[d]];
                    id=link[r][t];
                    if(!mask)continue;
                    ++samples;
                    if(rnd.below(samples))continue;
                    const int offset=rnd.below(Keys);
                    int chosen=-1;
                    for(int j=0;j<Keys;++j){int k=(offset+j)%Keys;if(mask>>k&1u){chosen=k;break;}}
                    e.at=t;e.insert=1;e.erase=(t<length&&rnd.below(100)<64)?1:0;e.add[0]=chosen;
                }
            }
            if(samples){++m.repairs_offered;return e;}
        }
        const int kind=rnd.below(100);
        if(kind<37&&length>=1) {
            e.erase=1+(rnd.below(100)<30)+(rnd.below(100)<8);
            e.erase=std::min(e.erase,length);
            e.at=rnd.below(length-e.erase+1);
        } else if(kind<65&&length>=1) {
            e.erase=1+(length>=2&&rnd.below(100)<14);
            e.at=rnd.below(length-e.erase+1);
            e.insert=1;e.add[0]=rnd.below(Keys);
        } else if(kind<82&&length>=2) {
            e.at=rnd.below(length-1);e.erase=e.insert=2;
            e.add[0]=route[e.at+1];e.add[1]=route[e.at];
        } else if(kind<94||length<2) {
            e.at=rnd.below(length+1);e.insert=1;e.add[0]=rnd.below(Keys);
        } else {
            e.erase=e.insert=std::min(length,2+rnd.below(5));
            e.at=rnd.below(length-e.erase+1);
            const int d=1+rnd.below(e.erase-1);
            for(int i=0;i<e.erase;++i)e.add[i]=route[e.at+(i+d)%e.erase];
        }
        return e;
    }
};
inline double energy(int steps,int missing){return steps+2.35*missing+.16*missing*missing;}
inline bool no_op(const Trace& q,const Edit& e) {
    if(e.erase!=e.insert)return false;
    const auto* path=q.route.data()+e.at;
    for(int i=0;i<e.insert;++i)if(e.add[i]!=path[i])return false;
    return true;
}
template<bool Naive=false> bool anneal_one(Trace& q,Solution& best,Random& rnd,Meter& m,double temperature) {
    const auto e=q.propose(rnd,m);
    const int len=q.length-e.erase+e.insert;
    if(len<=0||len>MaxLength||len>int(best.route.size())+20||no_op(q,e))return false;
    const int after=Naive?q.complete_assess(e):q.assess(e,m);
    if(after>12)return false;
    const double up=energy(len,after)-energy(q.length,q.missing);
    if(up>0.&&rnd.real()>=std::exp(-up/temperature))return false;
    ++m.accepted;
    m.repaired+=(q.missing>after);
    m.max_missing=std::max(m.max_missing,after);
    q.commit(e,after);
    if(after==0&&len<int(best.route.size())) {
        best.route=q.route;
        ++m.complete_improved;
        return true;
    }
    return false;
}
inline Solution polish(const Problem& p,const Solution& s,Clock::time_point stop,uint64_t seed,Meter& m,bool only_delete=false) {
    const auto started=Clock::now();
    if(started>=stop)return s;
    Solution best=s;
    Trace q(p,s);
    for(int pass=0;pass<4;++pass){
        bool progress=false;
        for(int i=q.length-1;i>=0;--i){
            if(!(i&31)&&Clock::now()>=stop){if(q.length<int(best.route.size()))best.route=q.route;return best;}
            Edit e{i,1,0,{}};
            if(q.assess(e,m)!=0)continue;
            q.commit(e,0);progress=true;
            ++m.deletes;++m.accepted;
        }
        if(q.length<int(best.route.size()))best.route=q.route;
        if(!progress)break;
    }
    if(only_delete)return best;
    Random rnd{seed|1ULL};
    const double duration=std::chrono::duration<double>(stop-started).count();
    double temperature=1.7;
    for(int i=0;;++i) {
        if((i&63)==0) {
            const auto now=Clock::now();
            if(now>=stop)break;
            const double progress=std::clamp(std::chrono::duration<double>(now-started).count()/duration,0.,1.);
            temperature=1.60-1.36*progress;
        }
        anneal_one(q,best,rnd,m,temperature);
    }
    return best;
}
}

#ifndef AHC052_EDIT_ARM
#define AHC052_EDIT_ARM 2
#endif
#ifndef AHC052_EDIT_LIBRARY_ONLY
int main() {
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    const auto deadline=Clock::now()+std::chrono::milliseconds(1650);
    Problem model;
    if(!model.read()) return 1;
    Solution best=model.dfs();
    auto consider=[&](bool different) {
        for(int mode=0;mode<4 && Clock::now()<deadline;++mode) {
            auto next=model.optimize(mode,different,deadline);
            if(!next.route.empty() && next.route.size()<best.route.size()) best=std::move(next);
        }
    };
#ifndef AHC052_INDIVIDUAL_KEYS
    consider(false);
#endif
#ifndef AHC052_COMMON_KEYS_ONLY
    consider(true);
#endif
#if defined(AHC052_ADAPT_KEYS) || defined(AHC052_MORE_RANDOM_KEYS)
    for(int trial=0;trial<8 && Clock::now()<deadline;++trial) {
#ifdef AHC052_ADAPT_KEYS
        auto configuration=model.adapt(best,trial);
#else
        auto configuration=model.layouts(trial+4,true);
#endif
        auto next=model.optimize_layout(trial+4,configuration,deadline);
        if(!next.route.empty() && next.route.size()<best.route.size()) best=std::move(next);
    }
#endif

    const auto legacy=best.route.size();
    auto route_fingerprint=[](const Solution& s) {
        uint64_t h=0xcbf29ce484222325ULL;
        auto add=[&](int v){ h=(h^uint64_t(v+1))*0x100000001b3ULL; };
        for(const auto& row:s.keys)for(int u:row)add(u);
        for(int u:s.route)add(u);
        return h;
    };
    std::vector<Solution> pool{best};
    int warm_passes=0;
    auto retain=[&](Solution candidate) {
        if(candidate.route.empty())return;
        if(candidate.route.size()<best.route.size())best=candidate;
        for(const auto& s:pool)if(s.keys==candidate.keys)return;
        pool.push_back(std::move(candidate));
        std::stable_sort(pool.begin(),pool.end(),[](const Solution& x,const Solution& y){
            return x.route.size()<y.route.size();
        });
        if(pool.size()>3)pool.resize(3);
    };
    for(int mode=4;mode<24&&Clock::now()<deadline;++mode) {
        auto candidate=model.optimize(mode,true,deadline);
        if(candidate.route.empty())break;
        ++warm_passes;
        retain(std::move(candidate));
    }
    const auto warm=best.route.size();
    const auto signature=route_fingerprint(best);
    trace_edit::Meter met;
    int restarts=0;
    if(AHC052_EDIT_ARM==1) {
        // Same common incumbent; the control can use ALL remaining time
        // for new independent keyboard trials.
        for(int mode=24;mode<2048&&Clock::now()<deadline;++mode) {
            auto candidate=model.optimize(mode,true,deadline);
            if(candidate.route.empty())break;
            ++restarts;retain(std::move(candidate));
        }
    } else if(AHC052_EDIT_ARM==2) {
        // Anneal three strong controller-route pairs and once more from the
        // best completed edited word. Controllers never change inside a run.
        for(int round=0;round<4;++round) {
            const auto now=Clock::now();
            if(now>=deadline)break;
            const auto stop=now+(deadline-now)/(4-round);
            const Solution& base=(round>=3||round>=int(pool.size()))?best:pool[round];
            auto candidate=trace_edit::polish(model,base,stop,0x37602a3813ab588eULL+round*1000759ULL,met);
            if(candidate.route.size()<best.route.size())best=std::move(candidate);
        }
    } else if(AHC052_EDIT_ARM==3) {
        auto candidate=trace_edit::polish(model,best,deadline,7231,met,true);
        if(candidate.route.size()<best.route.size())best=std::move(candidate);
    }
#ifdef AHC052_EDIT_DIAG
    std::cerr<<"Trace "<<legacy<<" "<<warm<<" "<<signature<<" "<<warm_passes<<" "<<restarts
             <<" "<<met.candidates<<" "<<met.shortsteps<<" "<<met.fullsuffix<<" "<<met.dirty
             <<" "<<met.accepted<<" "<<met.deletes<<" "<<met.repaired<<" "<<met.repairs_offered
             <<" "<<met.complete_improved<<" "<<met.max_missing<<"\n";
#endif
    for(const auto& button:best.keys) {
        for(int i=0;i<Robots;++i) std::cout<<Symbol[button[i]]<<(i+1==Robots?'\n':' ');
    }
    for(int key:best.route) std::cout<<key<<'\n';
    std::cerr<<"Model = "<<3*model.n*model.n-best.route.size()<<'\n';
}

#endif
