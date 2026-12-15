#pragma GCC optimize("O3")
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>
#if !defined(AHC033_ORIGINAL_PREFIX) && !defined(AHC033_SERIAL_ONLY) && !defined(AHC033_ROW_FRONT)
#define AHC033_ROW_FRONT
#endif

constexpr int N=5, C=N*N;
using Input=std::array<std::array<int,N>,N>;
struct Crane {int at=-1, held=-1;};
struct Yard {
    const Input& input;
    std::array<Crane,N> cranes;
    std::array<std::string,N> actions;
    std::array<int,C> at,cell;
    std::array<int,N> read{},next{};
    std::array<bool,C> sent{};
    int turns=0,inversions=0,remaining=C,wrong=0;
    explicit Yard(const Input& a):input(a) {
        at.fill(-1);cell.fill(-1);
        for(int i=0;i<N;++i) cranes[i].at=i*N,next[i]=i*N;
    }
    void feed() {
        for(int r=0;r<N;++r) if(read[r]<N && cell[r*N]<0) {
            bool blocked=false;
            for(const auto& c:cranes) blocked|=c.at==r*N&&c.held>=0;
            if(!blocked) {
                int id=input[r][read[r]++];
                cell[r*N]=id;at[id]=r*N;
            }
        }
    }
    void tick(const std::array<char,N>& commands) {
        feed();
        ++turns;
        for(int i=0;i<N;++i) {
            auto& z=cranes[i];
            char a=commands[i];
            actions[i]+=a;
            if(a=='U') z.at-=N;
            if(a=='D') z.at+=N;
            if(a=='L') --z.at;
            if(a=='R') ++z.at;
            if(a=='B') z.at=-1;
            if(a=='P') {
                z.held=cell[z.at];
                at[z.held]=-1;
                cell[z.at]=-1;
            }
            if(a=='Q') {
                cell[z.at]=z.held;
                at[z.held]=z.at;
                z.held=-1;
            }
        }
        for(int r=0;r<N;++r) {
            int end=r*N+N-1,b=cell[end];
            if(b<0) continue;
            at[b]=-1;cell[end]=-1;--remaining;
            if(b/N!=r) ++wrong;
            else for(int j=b+1;j<(r+1)*N;++j) inversions+=sent[j];
            sent[b]=true;
            while(next[r]<(r+1)*N && sent[next[r]]) ++next[r];
        }
    }
    static int dist(int a,int b) {
        return std::abs(a/N-b/N)+std::abs(a%N-b%N);
    }
    void run_prefix(const std::array<std::string,N>& starts) {
        int horizon=1;
        for(const auto& row:starts) horizon=std::max(horizon,int(row.size()));
        for(int t=0;t<horizon;++t) {
            std::array<char,N> commands;
            for(int i=0;i<N;++i) commands[i]=t<int(starts[i].size())?starts[i][t]:'.';
            tick(commands);
        }
    }
    void prefix(int mask,int second) {
        std::array<std::string,N> starts;
        for(int r=0;r<N;++r) {
            if(second>>r&1) starts[r]="PRRQLLPRQL";
            else if(mask>>r&1) starts[r]="PRQL";
            if(r) starts[r]+='B';
        }
        run_prefix(starts);
    }
    void one(char c) {tick({c,'.','.','.','.'});}
    void move(int to) {
        while(cranes[0].at/N<to/N) one('D');
        while(cranes[0].at/N>to/N) one('U');
        while(cranes[0].at%N<to%N) one('R');
        while(cranes[0].at%N>to%N) one('L');
    }
    void relocate(int from,int to) {
        move(from);one('P');move(to);one('Q');
    }
    void finish() {
        while(remaining) {
            feed();
            const int from=cranes[0].at;
            int best=-1,priority=std::numeric_limits<int>::max();
            for(int r=0;r<N;++r) {
                const int id=next[r],exit=r*N+N-1;
                if(id==exit+1 || at[id]<0) continue;
                const int cost=dist(from,at[id])+dist(at[id],exit);
                if(cost<priority) priority=cost,best=id;
            }
            if(best>=0) {
                relocate(at[best],best/N*N+N-1);
                continue;
            }
            int src=-1,dst=-1;
            priority=std::numeric_limits<int>::max();
            for(int r=0;r<N;++r) if(cell[r*N]>=0) {
                int urgent=N;
                for(int k=read[r];k<N;++k) {
                    int id=input[r][k];
                    if(id==next[id/N]) urgent=std::min(urgent,k-read[r]);
                }
                if(urgent==N) continue;
                const int id=cell[r*N],exit=id/N*N+N-1;
                for(int q=0;q<C;++q) if(q%N>0 && q%N<N-1 && cell[q]<0) {
                    const int value=14*urgent+3*dist(from,r*N)+4*dist(r*N,q)+3*dist(q,exit);
                    if(value<priority) priority=value,src=r*N,dst=q;
                }
            }
            if(src>=0) {
                relocate(src,dst);
            } else {
                // If every staging slot is occupied, legally open a slot
                // by shipping the smallest visible box to its correct exit.
                for(int b=0;b<C;++b) if(at[b]>=0) {
                    relocate(at[b],b/N*N+N-1);
                    break;
                }
            }
        }
    }
    int score() const {return turns+100*inversions+10000*wrong+1000000*remaining;}
};

#ifdef AHC033_ROW_FRONT
// The concurrent plan is restricted to independent row corridors. The
// mini-state describes positions immediately after a complete transfer.
struct RowOption {
    std::array<int,N> cargo;
    int col=0, read=1, next;
    std::string plan;
};
static char direction(int from,int to) {return from<to?'R':'L';}
static std::vector<RowOption> front_options(const Input& input,int row) {
    RowOption initial;
    initial.cargo.fill(-1);
    initial.cargo[0]=input[row][0];
    initial.next=row*N;
    std::vector<RowOption> all;
    auto visit=[&](auto&& self,const RowOption& state,int depth)->void {
        all.push_back(state);
        if(depth==4) return;
        for(int from=0;from<N-1;++from) {
            const int id=state.cargo[from];
            if(id<0) continue;
            for(int to=1;to<N;++to) {
                if(to==from || state.cargo[to]>=0) continue;
                if(to==N-1 ? (id!=state.next) : (from>0)) continue;
                if(row) {
                    bool clear=true;
                    const int step=to>from?1:-1;
                    for(int x=from+step;x!=to;x+=step) clear&=state.cargo[x]<0;
                    if(!clear) continue;
                }
                RowOption result=state;
                result.plan.append(std::abs(from-state.col),direction(state.col,from));
                result.plan+='P';
                result.plan.append(std::abs(to-from),direction(from,to));
                result.plan+='Q';
                result.col=to;
                if(to==N-1) ++result.next;
                else result.cargo[to]=id;
                result.cargo[from]=-1;
                if(from==0 && result.read<N)
                    result.cargo[0]=input[row][result.read++];
                self(self,result,depth+1);
            }
        }
    };
    visit(visit,initial,0);
    auto merit=[&](const RowOption& a) {
        const int transferred=a.read-1;
        const int shipped=a.next-row*N;
        int accessible=0;
        for(int c=0;c<N-1;++c) if(a.cargo[c]>=0) {
            const int id=a.cargo[c];
            accessible+=id%N<=1 ? (c>0?2:4) : 0;
        }
        return 20*shipped+6*transferred+accessible-2*int(a.plan.size()/3);
    };
    std::stable_sort(all.begin(),all.end(),[&](const RowOption& a,const RowOption& b) {
        if(merit(a)!=merit(b)) return merit(a)>merit(b);
        return a.plan.size()<b.plan.size();
    });
    std::vector<RowOption> options{initial};
    for(auto& a:all) {
        bool repeated=false;
        for(auto& b:options) repeated|=(a.cargo==b.cargo && a.next==b.next &&
                                        a.read==b.read && (!row || a.col==b.col));
        if(!repeated) options.push_back(a);
        if(options.size()==7) break;
    }
    return options;
}
#endif


#include <cassert>
#include <chrono>
#include <cstdint>
#include <tuple>
#include <utility>

namespace temporal {
using namespace std;
using Clock=chrono::steady_clock;
using Time=Clock::time_point;
using Plan=array<string,N>;
using Moves=array<char,N>;
constexpr int H=26;
constexpr array<char,5> CODE{'.','U','D','L','R'};
constexpr int PASS=-1;

struct Grid {
    array<array<int,N>,C> nbor{};
    array<array<char,C>,C> step{};
    Grid(){
        for(int i=0;i<C;++i){
            nbor[i]={i,i>=N?i-N:PASS,i<N*(N-1)?i+N:PASS,i%N?i-1:PASS,i%N<N-1?i+1:PASS};
            for(int j=0;j<5;++j)if(nbor[i][j]>=0)step[i][nbor[i][j]]=CODE[j];
        }
    }
};
const Grid grid;
Moves idle(){return {'.','.','.','.','.'};}

struct Sim {
    array<int8_t,C> cargo{};
    array<int8_t,N> pos{},held{},read{},next{};
    int sent=0;

    explicit Sim(const Input& a) {
        cargo.fill(PASS);held.fill(PASS);
        for(int i=0;i<N;++i){
            cargo[i*N]=a[i][0];pos[i]=i*N;read[i]=1;next[i]=i*N;
        }
    }

    // This state is always immediately before the crane actions. Loading
    // before turn t+1 equals the official implementation's loading after t.
    void load(const Input& a) {
        for(int r=0;r<N;++r)if(read[r]<N&&cargo[r*N]<0){
            bool blocker=false;
            for(int i=0;i<N;++i)blocker|=pos[i]==r*N&&held[i]>=0;
            if(!blocker)cargo[r*N]=a[r][read[r]++];
        }
    }

    bool step(const Input& a,const Moves& m,const array<int,N>* expected=nullptr){
        auto after=pos;
        for(int id=0;id<N;++id){
            const char c=m[id];
            if(c=='.')continue;
            const int at=pos[id];
            if(at<0)return false;
            if(c=='P'){
                if(held[id]>=0||cargo[at]<0||(expected&&(*expected)[id]!=cargo[at]))return false;
                held[id]=cargo[at];cargo[at]=PASS;
            }else if(c=='Q'){
                if(held[id]<0||cargo[at]>=0||(expected&&(*expected)[id]!=held[id]))return false;
                cargo[at]=held[id];held[id]=PASS;
            }else if(c=='B'){
                if(held[id]>=0)return false;
                after[id]=PASS;
            }else{
                int to=-1;
                for(int d=1;d<N;++d)if(CODE[d]==c)to=grid.nbor[at][d];
                if(to<0||(id&&held[id]>=0&&cargo[to]>=0))return false;
                after[id]=to;
            }
        }
        for(int i=0;i<N;++i)if(after[i]>=0)for(int j=0;j<i;++j)if(after[j]>=0)
            if(after[i]==after[j]||(after[i]==pos[j]&&after[j]==pos[i]))return false;
        pos=after;
        for(int r=0;r<N;++r){
            const int e=(r+1)*N-1,b=cargo[e];
            if(b<0)continue;
            if(b!=next[r]||b/N!=r)return false;
            ++next[r];++sent;cargo[e]=PASS;
        }
        load(a);
        return true;
    }
};

pair<int,Plan> old(const Input& a) {
    Yard initial(a);
    initial.prefix(0,0);initial.finish();
    int best=initial.score();
    auto answer=initial.actions;
    auto test=[&](int first,int second) {
        Yard attempt(a);
        attempt.prefix(first,second);attempt.finish();
        if(attempt.score()<best)best=attempt.score(),answer=attempt.actions;
    };
    for(int mask=1;mask<1<<N;++mask){test(mask,0);test((1<<N)-1,mask);}
    array<vector<RowOption>,N> options;
    for(int r=0;r<N;++r)options[r]=front_options(a,r);
    unsigned rng=237892733;
    for(int trial=0;trial<40;++trial) {
        array<string,N> start;
        for(int r=0;r<N;++r) {
            rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
            int i=trial<6?min(trial+1,int(options[r].size())-1):rng%options[r].size();
            start[r]=options[r][i].plan;
            if(r)start[r]+='B';
        }
        Yard attempt(a);
        attempt.run_prefix(start);attempt.finish();
        if(attempt.score()<best)best=attempt.score(),answer=attempt.actions;
    }
    return {best,answer};
}

struct Task {
    int item=-1,src=-1,dst=-1;
    int ps=-1,qs=-1; // previous touch before pickup / before release; 2i=P,2i+1=Q
    int critical=1;
};

vector<Task> extract(const Input& a,const Plan& plan) {
    vector<Task> tasks;
    array<int,N> carrying{};
    array<int,C> last{};
    last.fill(-1);carrying.fill(-1);
    Sim s(a);
    for(int t=0;t<int(plan[0].size());++t){
        Moves m=idle();
        for(int i=0;i<N;++i)if(t<int(plan[i].size()))m[i]=plan[i][t];
        for(int i=0;i<N;++i)if(m[i]=='P'){
            const int q=s.pos[i],id=tasks.size();
            if(q<0||s.cargo[q]<0||carrying[i]>=0)return {};
            tasks.push_back({s.cargo[q],q,-1,last[q],-1,1});
            carrying[i]=id;last[q]=2*id;
        }else if(m[i]=='Q'){
            const int q=s.pos[i],id=carrying[i];
            if(q<0||id<0)return {};
            tasks[id].dst=q;tasks[id].qs=last[q];last[q]=2*id+1;
            carrying[i]=-1;
        }
        if(!s.step(a,m))return {};
    }
    if(s.sent!=C)return {};
    for(int i=int(tasks.size())-1;i>=0;--i) {
        const auto z=tasks[i];
        if(z.dst<0||z.src==z.dst)return {};
        for(int dep:{z.ps,z.qs})if(dep>=0&&dep/2<i)
            tasks[dep/2].critical=max(tasks[dep/2].critical,z.critical+1);
    }
    return tasks;
}

struct Reservation {
    string m;
    int cursor=0,item=PASS;
    int size()const{return int(m.size())-cursor;}
    char at(int t)const{return t<size()?m[cursor+t]:'.';}
};

using Active=array<Reservation,N>;

struct Timeline {
    vector<Sim> frame;
    array<array<int8_t,C>,H+1> owners{};

    bool simulate(const Input& a,Sim s,const Active& x,bool all) {
        frame.clear();
        for(int t=0;t<=H;++t){
            auto& q=owners[t];q.fill(PASS);
            for(int k=0;k<N;++k)if(s.pos[k]>=0)q[s.pos[k]]=k;
            frame.push_back(s);
            if(t==H)break;
            Moves m=idle();
            array<int,N> item{};
            for(int j=0;j<N;++j)m[j]=x[j].at(t),item[j]=x[j].item;
            if(!s.step(a,m,&item))return false;
            if(!all){
                bool more=false;
                for(const auto& y:x)more|=y.size()>t+1;
                if(!more)return true;
            }
        }
        return true;
    }

    bool edge(int id,int t,int u,int v)const{
        const int getting=owners[t+1][v];
        if(getting>=0&&getting!=id)return false;
        const int crossing=owners[t+1][u];
        return crossing<0||crossing==id||frame[t].pos[crossing]!=v;
    }
};

using Reach=array<array<int8_t,C>,H+1>;
constexpr int8_t NONE=-1, START=-2;
void clear(Reach& p){for(auto& q:p)q.fill(NONE);}

Reach approach(const Timeline& trace,int start,int crane,int twist) {
    Reach p;clear(p);
    p[0][start]=START;
    for(int t=0;t<H;++t)for(int u=0;u<C;++u)if(p[t][u]!=NONE){
        for(int k=0;k<5;++k){
            const int d=k==4?0:1+(k+twist)%4;
            const int v=grid.nbor[u][d];
            if(v>=0&&p[t+1][v]==NONE&&trace.edge(crane,t,u,v))p[t+1][v]=u;
        }
    }
    return p;
}

struct Route {
    string m;
    int p=-1,q=-1;
};

Route route(const Timeline& trace,const Reach& arrive,const Task& a,
            int crane,int start_pick,int start_drop,int twist){
    Reach lift;clear(lift);
    for(int t=0;t<H;++t){
        if(lift[t][a.dst]!=NONE&&t>=start_drop&&trace.frame[t].cargo[a.dst]<0&&
           (a.dst%N!=N-1||trace.frame[t].next[a.dst/N]==a.item)&&trace.edge(crane,t,a.dst,a.dst)){
            int u=a.dst,i=t;
            string back="Q";
            while(lift[i][u]!=START){
                const int prev=lift[i--][u];assert(prev>=0);
                back+=grid.step[prev][u];u=prev;
            }
            back+='P';
            const int picked=--i;
            while(i>0){
                const int prev=arrive[i--][u];assert(prev>=0);
                back+=grid.step[prev][u];u=prev;
            }
            reverse(back.begin(),back.end());
            return {std::move(back),picked,t};
        }
        for(int u=0;u<C;++u)if(lift[t][u]!=NONE){
            for(int k=0;k<5;++k){
                const int d=k==4?0:1+(k+twist)%4;
                const int v=grid.nbor[u][d];
                if(v<0||lift[t+1][v]!=NONE)continue;
                // Conservative during pathfinding: other routes are fixed,
                // and an old forecast may still include our picked container.
                if(d&&crane&&trace.frame[t].cargo[v]>=0)continue;
                if(trace.edge(crane,t,u,v))lift[t+1][v]=u;
            }
        }
        if(t>=start_pick&&arrive[t][a.src]!=NONE&&trace.frame[t].cargo[a.src]==a.item&&
           lift[t+1][a.src]==NONE&&trace.edge(crane,t,a.src,a.src))lift[t+1][a.src]=START;
    }
    return {};
}

struct Spec {
    int critical=4,noise=14,tries=7,bias=4;
    bool split=false;
};

struct Board {
    vector<int> when;
    Active reserv{};
    explicit Board(int n):when(n*2,-1){}
};

struct Counts {
    int plans=0,valid=0,assign=0,checks=0,rejected=0,stalls=0;
    int switches=0;
};

struct End {
    int length=100000000;
    Plan m{};
    int small=0,bombs=0,maxparallel=0,parallelturns=0,early=0;
};

struct Prospect {
    int priority,task,crane,startP,startQ,jitter;
    bool operator<(const Prospect& x)const{
        return tie(priority,task,crane)<tie(x.priority,x.task,x.crane);
    }
};

class Planner {
    const Input& input;
    const vector<Task>& tasks;
    const Spec mode;
    const Time stop;
    uint32_t rng;

    int rand(int n){
        rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
        return rng%max(1,n);
    }

    bool available(const Task& z,const Board& b,int now,int& p,int& q)const{
        p=q=0;
        if(mode.split){
            if(z.ps>=0){if(b.when[z.ps]<0)return false;p=max(0,b.when[z.ps]+1-now);}
            if(z.qs>=0){if(b.when[z.qs]<0)return false;q=max(0,b.when[z.qs]+1-now);}
        }else{
            for(int dep:{z.ps,z.qs})if(dep>=0){
                const int release=b.when[dep|1];
                if(release<0)return false;
                p=max(p,release+1-now);
            }
        }
        return true;
    }

    bool reserve(Board& b,const Sim& s,int now,End& e,Counts& counts) {
        vector<Prospect> data;
        for(int i=0;i<int(tasks.size());++i)if(b.when[2*i]<0){
            const auto& z=tasks[i];
            int p,q;
            if(!available(z,b,now,p,q))continue;
            for(int j=0;j<N;++j)if(s.pos[j]>=0&&!b.reserv[j].size()){
                const int d1=Yard::dist(s.pos[j],z.src),d2=Yard::dist(z.src,z.dst);
                const int dur=max(max(d1,p)+d2+1,q)+1;
                if(dur>H)continue;
                const int jitter=rand(mode.noise+1);
                const int pri=dur*15-mode.critical*z.critical+(j==0?mode.bias:0)+jitter;
                data.push_back({pri,i,j,p,q,jitter});
            }
        }
        if(data.empty())return false;
        sort(data.begin(),data.end());
        Timeline trace;trace.frame.reserve(H+1);
        if(!trace.simulate(input,s,b.reserv,true))return false;
        Timeline verification;
        array<Reach,N> approaches;
        array<int,N> rotations{};
        array<bool,N> computed{};
        int chosen=-1,value=numeric_limits<int>::max(),ok=0;
        Route selected;
        int scanned=0;
        for(int i=0;i<int(data.size());++i){
            const auto x=data[i];
            if(chosen>=0&&x.priority>value)break;
            if(chosen>=0&&ok>=mode.tries)break;
            if(chosen>=0&&scanned>=24)break;
            if((scanned++&7)==7&&Clock::now()>=stop)return false;
            const int c=x.crane;
            if(!computed[c]){
                computed[c]=true;
                rotations[c]=rand(4);
                approaches[c]=approach(trace,s.pos[c],c,rotations[c]);
            }
            const auto& z=tasks[x.task];
            auto a=route(trace,approaches[c],z,c,x.startP,x.startQ,rotations[c]);
            ++counts.checks;
            if(a.p<0)continue;
            b.reserv[c]={a.m,0,z.item};
            bool valid=verification.simulate(input,s,b.reserv,false);
            b.reserv[c]={};
            if(!valid){++counts.rejected;continue;}
            ++ok;
            const int actual=int(a.m.size())*15-mode.critical*z.critical+(c==0?mode.bias:0)+x.jitter;
            if(actual<value){
                selected=std::move(a);chosen=i;value=actual;
            }
        }
        if(chosen<0)return false;
        auto x=data[chosen];
        const auto& z=tasks[x.task];
        b.reserv[x.crane]={std::move(selected.m),0,z.item};
        b.when[2*x.task]=now+selected.p;
        b.when[2*x.task+1]=now+selected.q;
        for(int dep:{z.ps,z.qs})if(dep>=0&&now+selected.p<=b.when[dep|1]){++e.early;break;}
        ++counts.assign;e.small+=x.crane!=0;
        return true;
    }

public:
    Planner(const Input& a,const vector<Task>& z,Spec spec,uint32_t seed,Time end)
        :input(a),tasks(z),mode(spec),stop(end),rng(seed?seed:1){}

    End run(int record,Counts& counts) {
        Board b(tasks.size());
        End e;
        Sim s(input);
        ++counts.plans;
        for(int t=0;t<record&&Clock::now()<stop;++t){
            for(int i=0;i<N&&reserve(b,s,t,e,counts);++i){}
            Moves m=idle();
            array<int,N> item{};
            int working=0;
            for(int i=0;i<N;++i){
                m[i]=b.reserv[i].at(0);item[i]=b.reserv[i].item;
                working+=b.reserv[i].size()>0;
            }
            e.maxparallel=max(e.maxparallel,working);
            e.parallelturns+=working>1;
            if(!working){
                ++counts.stalls;
                // An idle crane can be a stationary obstacle. Keep the
                // bridge crane as a legal backstop; remove at most four.
                int chosen=-1,best=-100000;
                for(int i=1;i<N;++i)if(s.pos[i]>=0){
                    int bid=rand(10);
                    for(int j=0;j<int(tasks.size());++j)if(b.when[2*j]<0){
                        int p,q;
                        if(available(tasks[j],b,t,p,q))
                            bid+=8*(tasks[j].src==s.pos[i])+8*(tasks[j].dst==s.pos[i]);
                    }
                    if(bid>best)chosen=i,best=bid;
                }
                if(chosen<0)return {};
                m[chosen]='B';++e.bombs;
            }
            if(!s.step(input,m,&item))return {};
            for(int i=0;i<N;++i){
                e.m[i]+=m[i];
                if(b.reserv[i].size())++b.reserv[i].cursor;
            }
            if(s.sent==C){
                e.length=t+1;++counts.valid;
                return e;
            }
        }
        return {};
    }
};

End search(const Input& a,const Plan& base,int score,bool split,Time stop,Counts& m,
           int trials=100000,bool mix=false) {
    auto tasks=extract(a,base);
    End best;best.length=score;best.m=base;
    if(tasks.empty())return best;
    uint32_t seed=332171551;
    for(int k=0;k<trials&&Clock::now()<stop;++k){
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        const Spec p{2+int(seed%9),k?int(6+seed%31):0,7,int((seed>>9)%19),mix?(k%2==0):split};
        auto x=Planner(a,tasks,p,seed,stop).run(best.length,m);
        if(x.length<best.length){best=std::move(x);++m.switches;}
    }
    return best;
}
// More time on the previous structure: vary row-only prefixes and cheap
// serial job rankings, but remove all small cranes before final handling.
End serial(const Input& a,const Plan& prior,int score,Time stop,Counts& counts){
    End best;best.length=score;best.m=prior;
    array<vector<RowOption>,N> options;
    for(int i=0;i<N;++i)options[i]=front_options(a,i);
    uint32_t state=332171551;
    auto roll=[&](int n){
        state^=state<<13;state^=state>>17;state^=state<<5;
        return int(state%n);
    };
    for(;Clock::now()<stop;){
        ++counts.plans;
        Plan prefix;
        for(int i=0;i<N;++i){
            prefix[i]=options[i][roll(options[i].size())].plan;
            if(i)prefix[i]+='B';
        }
        Yard y(a);y.run_prefix(prefix);
        const int noise=1+roll(24),rowweight=6+roll(21),nearweight=2+roll(5),outweight=2+roll(5);
        while(y.remaining&&y.turns<best.length){
            y.feed();
            int mark=numeric_limits<int>::max(),from=-1,to=-1;
            const int at=y.cranes[0].at;
            for(int r=0;r<N;++r){
                const int id=y.next[r],exit=(r+1)*N-1;
                if(id>exit||y.at[id]<0)continue;
                const int rank=7*(Yard::dist(at,y.at[id])+Yard::dist(y.at[id],exit))+roll(noise);
                if(rank<mark)mark=rank,from=y.at[id],to=exit;
            }
            if(from<0){
                for(int r=0;r<N;++r)if(y.cell[r*N]>=0){
                    int urgent=N;
                    for(int k=y.read[r];k<N;++k){
                        const int id=a[r][k];if(id==y.next[id/N])urgent=min(urgent,k-y.read[r]);
                    }
                    if(urgent==N)continue;
                    const int id=y.cell[r*N],exit=(id/N+1)*N-1;
                    for(int q=0;q<C;++q)if(q%N>0&&q%N<N-1&&y.cell[q]<0){
                        const int rank=rowweight*urgent+nearweight*Yard::dist(at,r*N)+
                           4*Yard::dist(r*N,q)+outweight*Yard::dist(q,exit)+roll(noise);
                        if(rank<mark)mark=rank,from=r*N,to=q;
                    }
                }
            }
            if(from<0)break;
            y.relocate(from,to);
        }
        if(!y.remaining){
            ++counts.valid;
            if(y.score()<best.length){
                best.length=y.score();best.m=std::move(y.actions);++counts.switches;
            }
        }
    }
    return best;
}
} // namespace temporal

#ifndef AHC033_TEMPORAL_TEST
#ifndef AHC033_TEMPORAL_MODE
#define AHC033_TEMPORAL_MODE 2
#endif
#ifndef AHC033_FINAL_MS
#define AHC033_FINAL_MS 1250
#endif
int main(){
    const auto start=temporal::Clock::now();
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    int n; if(!(std::cin>>n)||n!=N)return 1;
    Input a;
    for(auto& r:a)for(int& x:r)std::cin>>x;
    auto [score,base]=temporal::old(a);
    temporal::Counts stats;
    temporal::End x;
    x.m=base;x.length=score;
    const auto end=start+std::chrono::milliseconds(AHC033_FINAL_MS);
    if constexpr(AHC033_TEMPORAL_MODE==6){
        x=temporal::serial(a,base,score,end,stats);
    }else if constexpr(AHC033_TEMPORAL_MODE!=0){
        constexpr int budget=AHC033_TEMPORAL_MODE==3||AHC033_TEMPORAL_MODE==4?1:100000;
        x=temporal::search(a,base,score,AHC033_TEMPORAL_MODE%2==0,end,stats,budget,AHC033_TEMPORAL_MODE==5);
    }
#ifdef AHC033_TEMPORAL_STATS
    std::cerr<<"TEMP "<<score<<' '<<x.length<<' '<<x.small<<' '<<x.bombs<<' '<<x.maxparallel
             <<' '<<x.parallelturns<<' '<<x.early<<' '<<stats.plans<<' '<<stats.valid
             <<' '<<stats.assign<<' '<<stats.checks<<' '<<stats.rejected<<' '<<stats.stalls
             <<' '<<stats.switches<<'\n';
#endif
    for(auto& r:x.m){
        while(r.size()>1&&r.back()=='.')r.pop_back();
        std::cout<<r<<'\n';
    }
}
#endif
