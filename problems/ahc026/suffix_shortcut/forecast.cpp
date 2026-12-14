#define AHC026_UNIT
#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;

// Policy reproduced from the repository's pre-contest deterministic rollout:
// https://github.com/tokotoko7777/ahc-workspace/blob/main/examples/search/ahc026_deterministic_rollout.cpp
// Original pre-contest public source (created with generative AI):
// https://github.com/tokotoko7777/ahc-precontest-kit/blob/main/examples/search/ahc026_deterministic_rollout.cpp
// Rules: https://atcoder.jp/contests/ahc026/tasks/ahc026_a

// 0: archived rollout; 1: diversified restarts; 2: restarts + shortcuts; 3: shortcuts on frozen archive.
#ifndef AHC026_SHORTCUT_MODE
#define AHC026_SHORTCUT_MODE 2
#endif
static_assert(0<=AHC026_SHORTCUT_MODE&&AHC026_SHORTCUT_MODE<=3);

namespace boxes {
using Clock=chrono::steady_clock;
constexpr int N=200,M=10,CAP=5000;
using Initial=vector<vector<int>>;
using Op=pair<int,int>;

struct Board {
    uint8_t box[M][N]{}, prefix_min[M][N]{}, size[M]{}, side[N+1]{}, at[N+1]{};
    int next=1;
    int minimum(int s)const{return size[s]?prefix_min[s][size[s]-1]:N+1;}
    void append(int s,int v){
        const int i=size[s]++;
        box[s][i]=v;
        prefix_min[s][i]=i?min(v,int(prefix_min[s][i-1])):v;
        side[v]=s;at[v]=i;
    }
};
Board from_initial(const Initial& a){
    Board b{};
    for(int s=0;s<M;++s)for(int v:a[s])b.append(s,v);
    return b;
}
struct Plan {
    vector<Op> ops;
    int energy=0;
    bool complete=false;
};
struct Counters {
    long long evaluations=0,full_rollouts=0,late_rollouts=0,plan_scans=0,macro=0;
    long long whole=0,partial=0,bounce=0,savings=0,op_cap=0,deadline=0;
};

int choose_bulk(const Board& b,int a){
    int pick=-1,min_max=-1;
    for(int s=0;s<M;++s)if(s!=a&&b.minimum(s)>min_max)
        min_max=b.minimum(s),pick=s;
    return pick;
}
int choose_single(const Board& b,int a,int v){
    int pick=-1,min_min=N+2;
    for(int s=0;s<M;++s)if(s!=a){
        const int w=b.minimum(s);
        if(w>=v&&w<min_min)min_min=w,pick=s;
    }
    return pick<0?choose_bulk(b,a):pick;
}

// Prefix minima and direct position lookup reproduce the source's tie order.
template<bool Trace> int move(Board& b,int from,int start,int to,vector<Op>* ops){
    const int end=b.size[from];
    if constexpr(Trace)ops->emplace_back(b.box[from][start],to+1);
    for(int h=start;h<end;++h)b.append(to,b.box[from][h]);
    b.size[from]=start;
    return end-start+1;
}
template<bool Trace> int step(Board& b,int range,vector<Op>* ops){
    const int v=b.next++,a=b.side[v],where=b.at[v];
    int cost=0;
    while(where+1<b.size[a]){
        int h=b.size[a]-1;
        while(h>where&&b.box[a][h]>v+range)--h;
        if(h==where){
            cost+=move<Trace>(b,a,where+1,choose_bulk(b,a),ops);
            break;
        }
        if(h+1<b.size[a])cost+=move<Trace>(b,a,h+1,choose_bulk(b,a),ops);
        const int top=b.box[a][h];
        cost+=move<Trace>(b,a,h,choose_single(b,a,top),ops);
    }
    if constexpr(Trace)ops->emplace_back(v,0);
    b.size[a]=where;
    b.side[v]=255;
    return cost;
}
int fixed_cost(Board b,int range){
    int cost=0;
    while(b.next<=N)cost+=step<false>(b,range,nullptr);
    return cost;
}
Plan bulk_portable(Board b){
    Plan p;
    p.ops.reserve(400);
    while(b.next<=N)p.energy+=step<true>(b,0,&p.ops);
    p.complete=true;
    return p;
}

struct FastRng {
    uint64_t x;
    uint64_t next(){
        x^=x<<13;x^=x>>7;x^=x<<17;
        return x;
    }
};
Plan adaptive(Board b,Clock::time_point stop,Counters& diag,int restart,
              vector<int>* chosen_ranges=nullptr){
    Plan p;
    p.ops.reserve(500);
    FastRng rng{0x026baa78abcdef12ULL^(uint64_t(restart)*0x9e3779b97f4a7c15ULL)};
    while(b.next<=N){
        if(Clock::now()>=stop){++diag.deadline;return p;}
        int best=INT_MAX, first=0;
        int energy[N];
        const int actions=N-b.next+1;
        for(int a=0;a<actions;++a){
            if((a&31)==0&&Clock::now()>=stop){++diag.deadline;return p;}
            const int v=fixed_cost(b,a);
            energy[a]=v;
            ++diag.evaluations;
            if(v<best)best=v,first=a;
        }
        if(restart){
            // Both arms use this incumbent-only diversity: random tie order,
            // with one unit of slack for every third restart.
            const int slack=(restart%3==0);
            int equivalent=0;
            for(int a=0;a<actions;++a)if(energy[a]<=best+slack){
                ++equivalent;
                if(rng.next()%equivalent==0)first=a;
            }
        }
        if(chosen_ranges)chosen_ranges->push_back(first);
        p.energy+=step<true>(b,first,&p.ops);
        if(p.ops.size()>CAP){++diag.op_cap;return p;}
    }
    p.complete=true;
    return p;
}

// Deliberately independent vector replay, not the array rollout's transition.
struct Replay {
    Initial stacks;
    int stack_of[N+1], next=1,energy=0,boxes_moved=0,moves=0;
    explicit Replay(const Initial& a):stacks(a){
        fill_n(stack_of,N+1,-1);
        for(int i=0;i<int(a.size());++i)for(int v:a[i])stack_of[v]=i;
    }
    bool play(Op op){
        const auto [v,dst]=op;
        if(v<1||v>N||stack_of[v]<0||dst<0||dst>int(stacks.size()))return false;
        const int a=stack_of[v];
        if(!dst){
            if(v!=next||stacks[a].empty()||stacks[a].back()!=v)return false;
            stacks[a].pop_back();
            stack_of[v]=-1;++next;
        }else{
            const int b=dst-1;
            if(b==a)return false; // never used by these plans
            auto& from=stacks[a];auto& to=stacks[b];
            auto at=find(from.begin(),from.end(),v);
            if(at==from.end())return false;
            const int k=from.end()-at;
            ++moves;boxes_moved+=k;energy+=k+1;
            for(auto p=at;p!=from.end();++p)stack_of[*p]=b;
            to.insert(to.end(),at,from.end());
            from.erase(at,from.end());
        }
        return true;
    }
};

struct Witness {
    int i=-1,j=-1,k=0,gain=0;
    bool whole=false,bounce=false;
};
enum {NONE=-1};

Witness find_shortcut(const Initial& input,const Plan& p){
    Replay r(input);
    struct Cargo {int from=-1,to=-1;vector<int> v;};
    vector<Cargo> history(p.ops.size());
    int last_move[N+1],last_touch[M];
    fill_n(last_move,N+1,NONE);
    fill_n(last_touch,M,NONE);
    Witness best;
    for(int j=0;j<int(p.ops.size());++j){
        const auto [v,dst]=p.ops[j];
        assert(1<=v&&v<=N&&r.stack_of[v]>=0);
        const int a=r.stack_of[v];
        if(dst==0)last_touch[a]=j;
        else{
            const int b=dst-1;
            const auto& s=r.stacks[a];
            const auto start=find(s.begin(),s.end(),v);
            assert(start!=s.end());
            const int k=s.end()-start,i=last_move[v];
            if(i>=0){
                const auto& old=history[i];
                const bool whole=k==int(old.v.size());
                const bool bounce=b==old.from;
                const bool quiet=bounce?whole&&last_touch[b]==i:last_touch[b]<i;
                if(quiet&&a==old.to&&k<=int(old.v.size())&&
                   equal(start,s.end(),old.v.end()-k)&&
                   all_of(start,s.end(),[&](int x){return last_move[x]==i;})){
                    const int gain=bounce?2*(k+1):k+int(whole);
                    if(gain>best.gain)best={i,j,k,gain,whole,bounce};
                }
            }
            history[j]={a,b,vector<int>(start,s.end())};
            for(auto it=start;it!=s.end();++it)last_move[*it]=j;
            last_touch[a]=last_touch[b]=j;
        }
        const bool ok=r.play({v,dst});
        assert(ok);
    }
    assert(r.energy==p.energy);
    return best;
}

Plan replace(const Plan& p,Witness a){
    assert(a.i>=0&&a.i<a.j);
    Plan q;
    q.complete=p.complete;
    q.energy=p.energy-a.gain;
    q.ops.reserve(p.ops.size());
    for(int t=0;t<int(p.ops.size());++t){
        if(t==a.j)continue;
        if(t==a.i){
            if(!a.bounce)q.ops.push_back(p.ops[a.j]);
            if(a.whole)continue;
        }
        q.ops.push_back(p.ops[t]);
    }
    return q;
}

bool guard(const Initial& input,const Plan& p,int n=N){
    if(!p.complete||p.ops.size()>CAP)return false;
    Replay r(input);
    for(auto a:p.ops)if(!r.play(a))return false;
    return r.energy==p.energy&&r.next==n+1;
}

Plan compress(const Initial& input,Plan p,Clock::time_point stop,Counters& diag){
    for(int it=0;it<64&&Clock::now()<stop;++it){
        ++diag.plan_scans;
        const auto a=find_shortcut(input,p);
        if(a.i<0)break;
        auto next=replace(p,a);
        // Filter by the intended exact saving, command cap and final replay.
        if(!guard(input,next))break;
        diag.savings+=a.gain;
        ++diag.macro;diag.whole+=a.whole;diag.partial+=!a.whole;diag.bounce+=a.bounce;
        p=std::move(next);
    }
    return p;
}
} // namespace boxes

#ifndef AHC026_UNIT
int main(){
    using namespace boxes;
    const auto start=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    int n,m;if(!(cin>>n>>m))return 0;
    assert(n==N&&m==M);
    Initial input(M,vector<int>(N/M));
    for(auto& pile:input)for(int& v:pile)cin>>v;
    const auto init=from_initial(input);
    const auto stop=start+chrono::milliseconds(1700);
    Counters count;
    auto incumbent=bulk_portable(init);
    auto first=adaptive(init,stop,count,0);
    int recovered_prefix=0;
    if(guard(input,first)){
        ++count.full_rollouts;
        if(first.energy<=incumbent.energy)incumbent=std::move(first);
    }else recovered_prefix=1;
    const int base=incumbent.energy;
    int best_raw=base,best_parent=base,fixed=base;
    const uint64_t common_hash=[&](){
        uint64_t x=14695981039346656037ULL;
        for(auto [v,d]:incumbent.ops){x^=v*16u+d;x*=1099511628211ULL;}
        return x;
    }();
    if constexpr(AHC026_SHORTCUT_MODE==2||AHC026_SHORTCUT_MODE==3){
        incumbent=compress(input,std::move(incumbent),stop,count);
        fixed=incumbent.energy;
    }
    if constexpr(AHC026_SHORTCUT_MODE==1||AHC026_SHORTCUT_MODE==2){
        for(int restart=1;Clock::now()<stop;++restart){
            auto alt=adaptive(init,stop,count,restart);
            if(!alt.complete){++count.late_rollouts;break;}
            ++count.full_rollouts;
            if(!guard(input,alt))continue;
            const int raw=alt.energy;
            best_raw=min(best_raw,raw);
            if constexpr(AHC026_SHORTCUT_MODE==2)alt=compress(input,std::move(alt),stop,count);
            if(alt.energy<incumbent.energy){
                incumbent=std::move(alt);
                best_parent=raw;
            }
        }
    }
    assert(guard(input,incumbent));
    for(auto [v,d]:incumbent.ops)cout<<v<<' '<<d<<'\n';
#ifdef AHC026_SHORTCUT_STATS
    cerr<<"SHORTCUT "<<base<<' '<<fixed<<' '<<best_raw<<' '<<best_parent<<' '
        <<common_hash<<' '<<count.evaluations<<' '<<count.full_rollouts<<' '<<count.late_rollouts
        <<' '<<count.plan_scans<<' '<<count.macro<<' '<<count.whole<<' '<<count.partial
        <<' '<<count.bounce<<' '<<count.savings<<' '<<count.op_cap<<' '<<count.deadline
        <<' '<<recovered_prefix<<'\n';
#endif
}
#endif
// The only modified destination is the one actually used at the later move
// in the protected archive. Not a search over arbitrary destination pairs.
#ifndef AHC026_FORECAST_MODE
#define AHC026_FORECAST_MODE 2
#endif
static_assert(0<=AHC026_FORECAST_MODE&&AHC026_FORECAST_MODE<=2);

namespace boxes {
struct Proposal {
    int i,j,chunk,target,penalty;
    bool whole;
};
struct ForecastWork {
    int witnessed=0,alternate=0,late=0,blocked=0;
    vector<Proposal> chosen;
};
ForecastWork recommendations(const Initial& input,const Plan& p){
    Replay r(input);
    struct Cargo {int from=-1,to=-1,next=0;array<int,M> minimum; vector<int> v;};
    vector<Cargo> memo(p.ops.size());
    int last_move[N+1],last_touch[M];
    fill_n(last_move,N+1,-1);fill_n(last_touch,M,-1);
    ForecastWork found;
    vector<Proposal> options;
    for(int j=0;j<int(p.ops.size());++j){
        const auto [v,dst]=p.ops[j];
        const int a=r.stack_of[v];
        if(!dst)last_touch[a]=j;
        else{
            const int b=dst-1;
            const auto& pile=r.stacks[a];
            const auto at=find(pile.begin(),pile.end(),v);
            const int i=last_move[v],len=pile.end()-at;
            if(i>=0){
                const auto& q=memo[i];
                if(a==q.to&&len<=int(q.v.size())&&equal(at,pile.end(),q.v.end()-len)&&
                   all_of(at,pile.end(),[&](int z){return last_move[z]==i;})){
                    ++found.witnessed;
                    if(q.from!=b){
                        ++found.alternate;
                        if(q.next>=85){
                            ++found.late;
                            if(last_touch[b]>=i){
                                ++found.blocked;
                                const int minimum=*min_element(at,pile.end());
                                options.push_back({i,j,len,q.next,max(0,minimum-q.minimum[b]),len==int(q.v.size())});
                            }
                        }
                    }
                }
            }
            auto& moved=memo[j];
            moved.from=a;moved.to=b;moved.next=r.next;
            for(int q=0;q<M;++q){
                const auto& pile=r.stacks[q];
                moved.minimum[q]=pile.empty()?N+1:*min_element(pile.begin(),pile.end());
            }
            moved.v.assign(at,pile.end());
            for(auto it=at;it!=pile.end();++it)last_move[*it]=j;
            last_touch[a]=last_touch[b]=j;
        }
        bool ok=r.play({v,dst});
        assert(ok);
    }
    sort(options.begin(),options.end(),[](const Proposal& a,const Proposal& b){
        return tuple{a.penalty,-a.chunk,-a.target,a.i,a.j}<tuple{b.penalty,-b.chunk,-b.target,b.i,b.j};
    });
    array<char,CAP> seen{};
    for(const auto& cand:options)if(!seen[cand.i]){
        seen[cand.i]=true;
        found.chosen.push_back(cand);
        if(found.chosen.size()==6)break;
    }
    return found;
}

struct Prefix {
    Board b;
    int energy=0;
};
vector<Prefix> prepare(const Initial& input,const Plan& p,const vector<Proposal>& chosen){
    vector<Prefix> prefixes(chosen.size());
    Replay r(input);
    for(int i=0;i<int(p.ops.size());++i){
        for(int k=0;k<int(chosen.size());++k)if(chosen[k].i==i){
            auto b=from_initial(r.stacks);
            b.next=r.next;
            prefixes[k]={std::move(b),r.energy};
        }
        bool ok=r.play(p.ops[i]);
        assert(ok);
    }
    return prefixes;
}

Plan follow(const Initial& input,const Plan& old,const Prefix& p,Proposal cand,
            bool redirect,Clock::time_point stop,Counters& stat){
    Board b=p.b;
    Plan q;
    q.energy=p.energy;
    q.ops.assign(old.ops.begin(),old.ops.begin()+cand.i);
    const auto [v,original]=old.ops[cand.i];
    const auto [pivot,future]=old.ops[cand.j];
    const auto from=b.side[v];
    assert(from==b.side[pivot]&&from!=original-1&&from!=future-1&&original!=future);
    if(redirect){
        assert(b.size[from]-b.at[pivot]==cand.chunk);
        q.energy+=move<true>(b,from,b.at[pivot],future-1,&q.ops);
        if(!cand.whole)q.energy+=move<true>(b,from,b.at[v],original-1,&q.ops);
    }else q.energy+=move<true>(b,from,b.at[v],original-1,&q.ops);
    auto tail=adaptive(b,stop,stat,0);
    if(!tail.complete)return {};
    if(q.ops.size()+tail.ops.size()>CAP){++stat.op_cap;return {};}
    q.ops.insert(q.ops.end(),tail.ops.begin(),tail.ops.end());
    q.energy+=tail.energy;q.complete=true;
    assert(guard(input,q));
    return q;
}
} // namespace boxes

int main(){
    using namespace boxes;
    const auto start=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    int n,m;if(!(cin>>n>>m))return 0;
    assert(n==N&&m==M);
    Initial input(M,vector<int>(N/M));
    for(auto& pile:input)for(int& v:pile)cin>>v;
    const auto init=from_initial(input);
    const auto stop=start+chrono::milliseconds(1700);
    const auto probes_stop=min(stop,start+chrono::milliseconds(1050));
    Counters count;
    auto archive=bulk_portable(init);
    auto first=adaptive(init,stop,count,0);
    int fallback=0;
    if(guard(input,first)){
        ++count.full_rollouts;
        if(first.energy<=archive.energy)archive=std::move(first);
    }else fallback=1;
    const int base=archive.energy;
    auto best=archive;
    const uint64_t signature=[&](){
        uint64_t x=14695981039346656037ULL;
        for(auto [v,d]:archive.ops){x^=v*16u+d;x*=1099511628211ULL;}
        return x;
    }();
    ForecastWork work;
    int tested=0,positive=0,improve_best=0,macro_win=0,raw_best=base;
    if constexpr(AHC026_FORECAST_MODE!=1){
        work=recommendations(input,archive);
        const auto prefixes=prepare(input,archive,work.chosen);
        for(int i=0;i<int(work.chosen.size())&&Clock::now()<probes_stop;++i){
            auto alt=follow(input,archive,prefixes[i],work.chosen[i],AHC026_FORECAST_MODE==2,probes_stop,count);
            if(!alt.complete)break;
            ++tested;
            positive+=alt.energy<base;
            if(alt.energy<best.energy){
                ++improve_best;
                best=std::move(alt);
                macro_win=1;
            }
        }
    }
    const int fixed=best.energy;
#ifdef AHC026_FORECAST_STATS
    uint64_t proposal_sig=14695981039346656037ULL;
    for(const auto& q:work.chosen){
        proposal_sig^=(uint64_t(q.i)<<32)|(uint64_t(q.j)<<12)|unsigned(q.chunk);
        proposal_sig*=1099511628211ULL;
    }
    string fixed_output;
    if constexpr(AHC026_FORECAST_MODE!=1){
        ostringstream oss;
        for(auto [v,d]:best.ops)oss<<v<<' '<<d<<'\n';
        fixed_output=oss.str();
    }
#endif
    for(int k=1;Clock::now()<stop;++k){
        auto p=adaptive(init,stop,count,k);
        if(!p.complete){++count.late_rollouts;break;}
        ++count.full_rollouts;
        if(!guard(input,p))continue;
        raw_best=min(raw_best,p.energy);
        if(p.energy<best.energy){best=std::move(p);macro_win=0;}
    }
    assert(guard(input,best));
    for(auto [v,d]:best.ops)cout<<v<<' '<<d<<'\n';
#ifdef AHC026_FORECAST_STATS
    cerr<<"FORECAST "<<base<<' '<<signature<<' '<<fixed<<' '<<raw_best<<' '<<work.witnessed<<' '
        <<work.alternate<<' '<<work.late<<' '<<work.blocked<<' '<<work.chosen.size()<<' '<<tested
        <<' '<<positive<<' '<<improve_best<<' '<<macro_win<<' '<<count.evaluations<<' '
        <<count.full_rollouts<<' '<<count.late_rollouts<<' '<<count.op_cap<<' '<<count.deadline<<' '<<fallback<<' '<<proposal_sig<<'\n';
    cerr<<fixed_output;
#endif
}
