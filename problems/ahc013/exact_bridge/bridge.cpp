#pragma GCC optimize("O3")
// AHC013: the public adjacent-search algorithm is the A/B control.
// Reference: https://github.com/tokotoko7777/ahc-workspace/commit/7526fecad74457ce05f786e5127c4e45c0357203
// Problem: https://atcoder.jp/contests/ahc013/tasks/ahc013_a
#include <algorithm>
#include <bit>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <random>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
using namespace std;
using U=uint64_t;
using Clock=chrono::steady_clock;
using TP=Clock::time_point;
constexpr int Q=48*48, M=500, REMAP=10;
#ifndef AHC013_MODE
#define AHC013_MODE 2  // 1: equal-time adjacent control, 2: preserve and bridge
#endif
#ifndef AHC013_MS
#define AHC013_MS 2550
#endif
#ifndef AHC013_WARM_MS
#define AHC013_WARM_MS 900
#endif
struct Step{
    int from,to;
    bool operator==(const Step&) const =default;
};
struct Plan{int score=0; vector<Step> links;};
struct Solution{vector<Step> moves; Plan plan; int available(int budget)const {
    return budget-int(moves.size())-int(plan.links.size());
}};
int n,k,ncell,machine_count,budget, row[Q],col[Q], adj[Q][4], tint[M]; // dirs U,D,L,R
static inline U bit(int a){return U(1)<<a;}
static inline U above(int a){return ~U(0)<<a;}
static inline U between(int a,int b){return a>=b ? U(0) : above(a+1)&~above(b);}
static inline int lo(U bits){return countr_zero(bits);}
static inline int hi(U bits){return 63-countl_zero(bits);}
static inline int mix(uint32_t h){ h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return int(h^(h>>16)); }
void geom(int nn,int kk){
    n=nn;k=kk;ncell=n*n;machine_count=0;
    for(int a=0;a<ncell;++a){
        int r=a/n,c=a%n;
        row[a]=r;col[a]=c;
        adj[a][0]=r? a-n:-1; adj[a][1]=r+1<n?a+n:-1;
        adj[a][2]=c?a-1:-1; adj[a][3]=c+1<n?a+1:-1;
    }
}

// These two small hot paths keep pragma-only builds from calling libstdc++
// templates for every cable test. Fixed-work tests compare the full output.
struct FastMT {
    uint32_t state[624];
    int next=624;
    explicit FastMT(uint32_t seed){
        state[0]=seed;
        for(uint32_t i=1;i<624;++i)state[i]=1812433253u*(state[i-1]^(state[i-1]>>30))+i;
    }
    static uint32_t recurse(uint32_t a,uint32_t b,uint32_t c){
        uint32_t x=(a&0x80000000u)|(b&0x7fffffffu);
        return c^(x>>1)^((0u-(x&1u))&0x9908b0dfu);
    }
    uint32_t operator()(){
        if(next==624){
            for(int i=0;i<227;++i)state[i]=recurse(state[i],state[i+1],state[i+397]);
            for(int i=227;i<623;++i)state[i]=recurse(state[i],state[i+1],state[i-227]);
            state[623]=recurse(state[623],state[0],state[396]);
            next=0;
        }
        uint32_t y=state[next++];
        y^=y>>11;y^=(y<<7)&0x9d2c5680u;y^=(y<<15)&0xefc60000u;return y^(y>>18);
    }
    double uniform(){return (*this)()*(1./4294967296.);}
};
void sort_code(uint32_t* code,int count){
    while(count>16){
        uint32_t a=code[0],b=code[count/2],c=code[count-1];
        uint32_t pivot=a<b ? (b<c?b:(a<c?c:a)) : (a<c?a:(b<c?c:b));
        int l=0,r=count-1;
        for(;;){
            while(code[l]<pivot)++l;
            while(code[r]>pivot)--r;
            if(l>r)break;
            uint32_t t=code[l];code[l]=code[r];code[r]=t;++l;--r;
        }
        if(r+1 < count-l){
            if(r>0)sort_code(code,r+1);
            code+=l;count-=l;
        }else{
            if(count-l>1)sort_code(code+l,count-l);
            count=r+1;
        }
    }
    for(int i=1;i<count;++i){
        uint32_t value=code[i];int j=i;
        while(j>0&&value<code[j-1]){code[j]=code[j-1];--j;}
        code[j]=value;
    }
}


struct UF {
    int p[M],size[M];
    void init(){for(int i=0;i<machine_count;++i){p[i]=i;size[i]=1;}}
    int root(int v){
        while(p[v]!=v){p[v]=p[p[v]];v=p[v];}
        return v;
    }
    int join(int a,int b){
        a=root(a); b=root(b);
        if(a==b) return 0;
        if(size[a]<size[b]) swap(a,b);
        int gain=size[a]*size[b];
        size[a]+=size[b];p[b]=a;return gain;
    }
};
// A separate row/column mask for cable interiors, not endpoints.
struct Cables {
    U horizontal[48]{},vertical[48]{};
    bool at(int p)const{return (horizontal[row[p]]&bit(col[p]))!=0;}
    bool hit(int p,int q)const{
        if(p>q)swap(p,q);
        if(row[p]==row[q]) return horizontal[row[p]]&between(col[p],col[q]);
        return vertical[col[p]]&between(row[p],row[q]);
    }
    void add(int p,int q){
        if(p>q)swap(p,q);
        if(row[p]==row[q]){
            horizontal[row[p]]|=between(col[p],col[q]);
            for(int x=col[p]+1;x<col[q];++x)vertical[x]|=bit(row[p]);
        } else{
            vertical[col[p]]|=between(row[p],row[q]);
            for(int y=row[p]+1;y<row[q];++y)horizontal[y]|=bit(col[p]);
        }
    }
};
struct Edge{int u,v,p,q,length;};
struct Board {
    int16_t cell[Q],pos[M];
    U horizontal[48]{},vertical[48]{};
    Board(){fill(cell,cell+Q,-1);fill(pos,pos+M,-1);}
    void set(int id,int p){
        int prev=pos[id];
        if(prev>=0){
            cell[prev]=-1;horizontal[row[prev]]^=bit(col[prev]);vertical[col[prev]]^=bit(row[prev]);
        }
        pos[id]=p;cell[p]=id;
        horizontal[row[p]]|=bit(col[p]);vertical[col[p]]|=bit(row[p]);
    }
    int visible(int p,int d,const Cables& wires,int skip=-1)const{
        int r=row[p],c=col[p];
        if(d<2) {
            U mask=vertical[c]|wires.vertical[c];
            if(skip>=0&&col[skip]==c) mask&=~bit(row[skip]);
            mask &= d==0 ? ~above(r):above(r+1);
            return mask ? (d==0?hi(mask):lo(mask))*n+c :-1;
        }
        U mask=horizontal[r]|wires.horizontal[r];
        if(skip>=0&&row[skip]==r) mask&=~bit(col[skip]);
        mask &= d==2 ? ~above(c):above(c+1);
        return mask ? r*n+(d==2?hi(mask):lo(mask)) :-1;
    }
    Plan plan(int cap,int policies,int first=0)const{
        Edge edge[2*M]; int E=0;
        UF potential; potential.init();
        for(int v=0;v<machine_count;++v){
            int p=pos[v],r=row[p],c=col[p];
            U dw=vertical[c]&above(r+1), ri=horizontal[r]&above(c+1);
            if(dw){
                int rr=lo(dw),q=rr*n+c, u=cell[q];
                if(tint[v]==tint[u]){edge[E++]={v,u,p,q,rr-r};potential.join(v,u);}
            }
            if(ri){
                int cc=lo(ri),q=r*n+cc,u=cell[q];
                if(tint[v]==tint[u]){edge[E++]={v,u,p,q,cc-c};potential.join(v,u);}
            }
        }
        int size[M];
        for(int i=0;i<machine_count;++i) size[i]=potential.size[potential.root(i)];
        uint32_t order[2*M];
        Step saved[M], local[M];
        int best_count=0,best_score=0;
        for(int pass=first;pass<first+policies;++pass){
            int w=pass%4, sw=w==0?0:w==1?2:w==2?5:11, lengthw=w==3?2:12;
            for(int i=0;i<E;++i){
                const auto& e=edge[i];
                int rank=(sw*size[e.u]-lengthw*e.length)*128;
                rank+=uint32_t(mix(e.p*7549u+e.q*11213u+pass*52361u))%(pass<4?128:2048);
                order[i]=(uint32_t(200000-rank)<<REMAP)|uint32_t(i);
            }
            sort_code(order,E);
            Cables occ;
            UF used;used.init();
            int count=0,score=0;
            for(int j=0;j<E;++j){
                if(count>=cap)break;
                const auto& e=edge[order[j]&((1U<<REMAP)-1)];
                int a=used.root(e.u),b=used.root(e.v);
                if(a==b||occ.hit(e.p,e.q))continue;
                occ.add(e.p,e.q);
                score+=used.join(a,b);
                local[count++]={e.p,e.q};
            }
            if(score>best_score){
                best_score=score;best_count=count;
                memcpy(saved,local,count*sizeof(Step));
            }
        }
        return {best_score,vector<Step>(saved,saved+best_count)};
    }
};
Board make_board(const vector<string>& data,int kk) {
    geom(int(data.size()),kk);
    Board b;
    for(int r=0;r<n;++r)for(int c=0;c<n;++c)if(data[r][c]!='0'){
        int id=machine_count++;
        tint[id]=data[r][c]-'0';b.set(id,r*n+c);
    }
    budget=machine_count;
    return b;
}
struct Stats{
    int restart=0,trial=0,accepted=0;
    int repair=0,direct=0,clear1=0,clear2=0,junction1=0,junction2=0,junction3=0;
    int junction_multi=0,real_improvements=0,nontrivial_improvements=0;
    int winning_seed_kind=-1, winning_before=0, winning_after=0;
    int winning_extra_moves=0, winning_extra_links=0, winning_credit=0;
    int winning_direct=0,winning_clear1=0,winning_clear2=0;
    int winning_junction1=0,winning_junction2=0,winning_junction3=0;
    uint64_t aligned=0,wire_cut=0,locked=0,no_side=0,unaffordable=0;
    uint64_t junction_cells=0,junction_two=0,junction_no_source=0,junction_one_only=0;
};
struct Shelf {
    vector<Solution> bin=vector<Solution>(34);
    void offer(const vector<Step>& path,const Plan& plan){
        int remain=budget-int(path.size())-int(plan.links.size());
        auto &old=bin[min(33,max(0,remain/14))];
        if(plan.score>old.plan.score || (plan.score==old.plan.score && remain>old.available(budget))) {
            old.moves=path;old.plan=plan;
        }
    }
};
void adjacent(const Board& original,Solution& best,TP until,int limit,FastMT& rng,Shelf* shelf,Stats& stats) {
    Board board;
    for(int local=0;local<limit&&Clock::now()<until;++local){
        int restart=stats.restart++;
        board=original;
        vector<Step> path;
        if(restart%2==1){
            path=best.moves;
            int cut=min(int(path.size()),budget/4+int(rng()%(budget/3)));
            path.resize(cut);
            for(auto m:path)board.set(board.cell[m.from],m.to);
        }
        Plan current=board.plan(budget-int(path.size()),4);
        if(shelf)shelf->offer(path,current);
        for(int iter=0;iter<420&&int(path.size())<budget&&Clock::now()<until;++iter){
            int chosen=-1,dest=-1,origin=-1;
            Plan evaluated;
            double best_priority=-1e300;
            for(int attempt=0;attempt<5;++attempt){
                int id=rng()%machine_count,src=board.pos[id],d=rng()%4;
                int dst=adj[src][d];
                if(dst<0||board.cell[dst]>=0)continue;
                board.set(id,dst);
                auto trial=board.plan(budget-int(path.size())-1,4);
                ++stats.trial;
                board.set(id,src);
                double value=trial.score+rng.uniform()*.1;
                if(value>best_priority){
                    best_priority=value;chosen=id;dest=dst;origin=src;evaluated=move(trial);
                }
            }
            if(chosen<0)continue;
            double temperature=2.+(1.-iter/420.0)*7.;
            if(evaluated.score<current.score && rng.uniform()>=
                    exp((evaluated.score-current.score-1)/temperature))continue;
            ++stats.accepted;
            board.set(chosen,dest);
            if(!path.empty()&&path.back().to==origin&&path.back().from==dest){
                path.pop_back();current=board.plan(budget-int(path.size()),4);
            } else {
                path.push_back({origin,dest});current=move(evaluated);
            }
            if(shelf&&iter%4==0)shelf->offer(path,current);
            if(current.score>best.plan.score||(iter%31==0&&current.score*10>=best.plan.score*8)){
                auto refined=board.plan(budget-int(path.size()),32);
                if(shelf)shelf->offer(path,refined);
                if(refined.score>best.plan.score){best.plan=move(refined);best.moves=path;}
            }
        }
    }
}


struct Trial {
    int64_t key=-1;
    int kind=-1,gain=0,cost=0,walks=0,links=0;
    Step clear[2]{},wire[4]{};
    int walk[4]{};  // from source to junction inclusive, no more than 3 unit moves
};
struct Repair {
    Board board;
    Cables cables;
    UF uf;
    unsigned char degree[M]{};
    int component[M]; // cached root for this exact forest, rebuilt after each accepted macro
    Solution sol;
    int remaining;
    Repair(const Board& original,const Solution& seed):board(original),sol(seed),remaining(seed.available(budget)){
        uf.init();
        for(auto e:sol.moves)board.set(board.cell[e.from],e.to);
        sol.plan.score=0;
        for(auto e:sol.plan.links){
            int a=board.cell[e.from],b=board.cell[e.to];
            ++degree[a];++degree[b];
            sol.plan.score+=uf.join(a,b);
            cables.add(e.from,e.to);
        }
    }
    void offer(Trial& best,Trial cand,int policy,uint32_t salt,uint32_t tag)const{
        if(cand.cost>remaining||cand.gain<=0)return;
        // Three ranking rules are fixed beforehand and all rank by exact marginal gains.
        int denominator=(policy==0?cand.cost : policy==1?cand.cost+1 : 1);
        int64_t merit=int64_t(cand.gain)*2048/denominator;
        cand.key=(merit<<12)+(uint32_t(mix(tag^salt))&4095u);
        if(cand.key>best.key)best=cand;
    }
    int free_side(int p,int axis,uint32_t salt)const {
        int d=axis?0:2; // axis=0 scans down a column, 1 scans across a row
        int a=adj[p][d], b=adj[p][d+1];
        if(uint32_t(mix(salt^uint32_t(p)*0x9e3779b9u))&1)swap(a,b);
        if(a>=0&&board.cell[a]<0&&!cables.at(a))return a;
        if(b>=0&&board.cell[b]<0&&!cables.at(b))return b;
        return -1;
    }
    void aligned(Trial& best,int policy,uint32_t salt,Stats& stats)const {
        // Only adjacent PCs in a row/column, or pairs separated by at most two movable PCs.
        for(int axis=0;axis<2;++axis)for(int line=0;line<n;++line){
            U occupied=axis?board.horizontal[line]:board.vertical[line];
            int ring[4], count=0;
            while(occupied){
                int x=lo(occupied);occupied&=occupied-1;
                int current=axis ? line*n+x : x*n+line;
                ring[count&3]=current;
                int to=board.cell[current], rto=component[to];
                for(int skipped=0;skipped<=2&&skipped<count;++skipped){
                    int from=ring[(count-skipped-1)&3];
                    int id=board.cell[from],rfrom=component[id];
                    if(tint[id]!=tint[to]||rfrom==rto)continue;
                    ++stats.aligned;
                    if(cables.hit(from,current)){++stats.wire_cut;continue;}
                    Trial trial;
                    trial.kind=skipped;
                    trial.cost=skipped+1;trial.walks=skipped;
                    trial.links=1;trial.wire[0]={from,current};
                    trial.gain=uf.size[rfrom]*uf.size[rto];
                    bool ok=true;
                    for(int j=0;j<skipped;++j){
                        int p=ring[(count-1-j)&3];
                        if(degree[board.cell[p]]){++stats.locked;ok=false;break;}
                        int q=free_side(p,axis,salt);
                        if(q<0){++stats.no_side;ok=false;break;}
                        trial.clear[j]={p,q};
                    }
                    if(!ok)continue;
                    if(trial.cost>remaining){++stats.unaffordable;continue;}
                    offer(best,trial,policy,salt,uint32_t(from)*10993u+uint32_t(current)*8191u);
                }
                ++count;
            }
        }
    }
    void junction(Trial& best,int policy,uint32_t salt,Stats& stats)const{
        if(remaining<2)return;
        int touch[Q][4]; // cable walls have no PC; occupied cells cannot be junctions
        vector<int> active;
        active.reserve(ncell);
        for(int p=0;p<ncell;++p)if(board.cell[p]<0&&!cables.at(p)){
            int seen=0;
            for(int d=0;d<4;++d){
                int q=board.visible(p,d,cables);
                touch[p][d]= (q>=0&&board.cell[q]>=0) ? q : -1;
                seen+=touch[p][d]>=0;
            }
            if(seen)active.push_back(p);
        }
        int dist[Q],prev[Q],source[Q],queue[Q];
        for(int c=1;c<=k;++c){
            fill(dist,dist+ncell,-1);
            int head=0,tail=0;
            // Rotate source order to explore equal-distance ties without changing reachability.
            int offset=uint32_t(mix(salt+c))%machine_count;
            for(int i=0;i<machine_count;++i){
                int id=offset+i;if(id>=machine_count)id-=machine_count;
                if(tint[id]!=c||degree[id])continue;
                int p=board.pos[id];dist[p]=0;source[p]=p;prev[p]=-1;queue[tail++]=p;
            }
            int max_depth=min(3,remaining-1);
            while(head<tail){
                int p=queue[head++],len=dist[p]+1;
                if(len>max_depth)continue;
                for(int d=0;d<4;++d){
                    int q=adj[p][d];
                    if(q<0||dist[q]>=0||board.cell[q]>=0)continue;
                    // Cables are put down only after all moves. The PC may transit their cells.
                    dist[q]=len;prev[q]=p;source[q]=source[p];queue[tail++]=q;
                }
            }
            for(int p:active){
                // Without a visible endpoint of this color other than the moving PC,
                // removing that PC could reveal only one endpoint. Count these misses separately.
                int color_seen=0;
                for(int d=0;d<4;++d) {
                    int q=touch[p][d];
                    if(q>=0&&tint[board.cell[q]]==c)++color_seen;
                }
                if(!color_seen)continue;
                ++stats.junction_cells;
                if(dist[p]<1){++stats.junction_no_source;continue;}
                int src=source[p];
                int roots[4], perm[4], targets[4], sizes[4], num=0;
                for(int d=0;d<4;++d){
                    int endpoint=touch[p][d];
                    if(endpoint==src)endpoint=board.visible(p,d,cables,src);
                    if(endpoint<0||board.cell[endpoint]<0||tint[board.cell[endpoint]]!=c)continue;
                    int root=component[board.cell[endpoint]];
                    bool duplicated=false;
                    for(int j=0;j<num;++j)if(roots[j]==root)duplicated=true;
                    if(duplicated)continue;
                    roots[num]=root;targets[num]=endpoint;
                    sizes[num]=uf.size[root];perm[num]=num;++num;
                }
                if(num>=2)++stats.junction_two;
                else if(num==1)++stats.junction_one_only;
                for(int i=1;i<num;++i){
                    int temp=perm[i],j=i;
                    while(j>0&&sizes[temp]>sizes[perm[j-1]]){perm[j]=perm[j-1];--j;}
                    perm[j]=temp;
                }
                Trial trial;
                trial.kind=3;trial.walks=dist[p];trial.walk[trial.walks]=p;
                for(int x=trial.walks;x>0;--x)trial.walk[x-1]=prev[trial.walk[x]];
                int joined=1;
                for(int i=0;i<num;++i){
                    int w=sizes[perm[i]];
                    trial.gain+=joined*w;joined+=w;
                    trial.wire[i]={p,targets[perm[i]]};
                    trial.links=i+1;trial.cost=trial.walks+trial.links;
                    if(trial.cost>remaining){++stats.unaffordable;break;}
                    offer(best,trial,policy,salt,uint32_t(p)*16729u+uint32_t(src)*2797u+i*1231u);
                }
            }
        }
    }
    Trial choose(int policy,uint32_t salt,Stats& stats){
        for(int i=0;i<machine_count;++i)component[i]=uf.root(i);
        Trial best;
        aligned(best,policy,salt,stats);
        junction(best,policy,salt,stats);
        return best;
    }
    void apply(const Trial& t){
        auto move_pc=[&](Step e){
            assert(e.from>=0&&e.to>=0&&abs(row[e.from]-row[e.to])+abs(col[e.from]-col[e.to])==1);
            assert(board.cell[e.from]>=0&&board.cell[e.to]<0);
            board.set(board.cell[e.from],e.to);sol.moves.push_back(e);
        };
        if(t.kind<3){for(int i=0;i<t.walks;++i)move_pc(t.clear[i]);}
        else {for(int i=0;i<t.walks;++i)move_pc({t.walk[i],t.walk[i+1]});}
        int gain=0;
        for(int i=0;i<t.links;++i){
            Step e=t.wire[i];int a=board.cell[e.from],b=board.cell[e.to];
            assert(a>=0&&b>=0&&a!=b&&tint[a]==tint[b]&&!cables.hit(e.from,e.to));
            assert(row[e.from]==row[e.to] || col[e.from]==col[e.to]);
            int p=e.from,q=e.to;if(p>q)swap(p,q);
            int delta=row[p]==row[q]?1:n;
            for(int x=p+delta;x<q;x+=delta)assert(board.cell[x]<0);
            gain+=uf.join(a,b);
            ++degree[a];++degree[b];cables.add(e.from,e.to);sol.plan.links.push_back(e);
        }
        assert(gain==t.gain && t.cost==t.walks+t.links);
        remaining-=t.cost;
        assert(remaining>=0&&remaining==sol.available(budget));
        sol.plan.score+=gain;
    }
};
void improve(const Board& original,Solution& best,TP end,Shelf& shelf,Stats& stats,int passes=10000) {
    struct SeedRef{int score,index;};
    vector<SeedRef> archive;
    for(int i=0;i<int(shelf.bin.size());++i){
        auto &s=shelf.bin[i];
        if(s.plan.score>0&&s.available(budget)>0)archive.push_back({s.plan.score,i});
    }
    sort(archive.begin(),archive.end(),[](auto a,auto b){return a.score>b.score;});
    FastMT patch_rng(163045836);
    int kept=int(archive.size());
    for(int round=0;round<passes&&Clock::now()<end;++round){
        int style=round%3,seed_kind;
        Solution seed;
        if(round<kept){
            seed=shelf.bin[archive[round].index];seed_kind=0;
        }else if(round<kept+24){
            int pass=round-kept;
            seed.plan=original.plan(budget,1,pass);
            seed_kind=1;
        }else {
            seed_kind=2;
            Board b=original;
            seed.moves=best.moves;
            int top=min(int(seed.moves.size()),max(0,budget-36));
            int samples=round%4==0?
                    int(patch_rng()%(top+1)) : top-int(patch_rng()%(1+top/2));
            seed.moves.resize(samples);
            for(const auto& e:seed.moves)b.set(b.cell[e.from],e.to);
            int cap=budget-samples;
            if(round%4==3)cap=max(0,cap-12-int(patch_rng()%31));
            seed.plan=b.plan(cap,1,patch_rng()%32);
        }
        if(seed.available(budget)<=0)continue;
        ++stats.repair;
        int counts[6]{};
        Repair repair(original,seed);
        while(repair.remaining>0&&Clock::now()<end){
            Trial t=repair.choose(style,patch_rng(),stats);
            if(t.kind<0)break;
            repair.apply(t);
            if(t.kind==0){++stats.direct;++counts[0];}
            else if(t.kind==1){++stats.clear1;++counts[1];}
            else if(t.kind==2){++stats.clear2;++counts[2];}
            else{
                if(t.walks==1){++stats.junction1;++counts[3];}
                else if(t.walks==2){++stats.junction2;++counts[4];}
                else {++stats.junction3;++counts[5];}
                if(t.links>=2)++stats.junction_multi;
            }
        }
        if(repair.sol.plan.score>best.plan.score){
            ++stats.real_improvements;
            if(counts[1]+counts[2]+counts[3]+counts[4]+counts[5])++stats.nontrivial_improvements;
            stats.winning_seed_kind=seed_kind;
            stats.winning_before=seed.plan.score;
            stats.winning_after=repair.sol.plan.score;
            stats.winning_extra_moves=int(repair.sol.moves.size())-int(seed.moves.size());
            stats.winning_extra_links=int(repair.sol.plan.links.size())-int(seed.plan.links.size());
            stats.winning_credit=seed.available(budget);
            stats.winning_direct=counts[0];stats.winning_clear1=counts[1];stats.winning_clear2=counts[2];
            stats.winning_junction1=counts[3];stats.winning_junction2=counts[4];stats.winning_junction3=counts[5];
            best=move(repair.sol);
        }
    }
}
#ifndef AHC013_SELFTEST
int main(){
    const auto begin=Clock::now();
    ios::sync_with_stdio(false);cin.tie(nullptr);
    int nn,kk;
    if(!(cin>>nn>>kk))return 1;
    vector<string> data(nn);
    for(auto& s:data)cin>>s;
    const Board original=make_board(data,kk);
    Solution best{ {},original.plan(budget,32) };
    Stats stats;
    Shelf shelf;
    FastMT rng(73213673);
    const auto end=begin+chrono::milliseconds(AHC013_MS);
#if defined(AHC013_FIXED)
    adjacent(original,best,begin+chrono::seconds(60),3,rng,nullptr,stats);
#elif defined(AHC013_FIXED_BRIDGE)
    shelf.offer(best.moves,best.plan);
    adjacent(original,best,begin+chrono::seconds(60),3,rng,&shelf,stats);
    improve(original,best,begin+chrono::seconds(60),shelf,stats,36);
#elif AHC013_MODE == 1
    adjacent(original,best,end,100000,rng,nullptr,stats);
#else
    shelf.offer(best.moves,best.plan);
    adjacent(original,best,min(end,begin+chrono::milliseconds(AHC013_WARM_MS)),100000,rng,&shelf,stats);
    improve(original,best,end,shelf,stats);
#endif
    auto emit=[](const vector<Step>& steps){
        cout<<steps.size()<<'\n';
        for(const auto& e:steps)cout<<row[e.from]<<' '<<col[e.from]<<' '<<row[e.to]<<' '<<col[e.to]<<'\n';
    };
    emit(best.moves);emit(best.plan.links);
#ifdef AHC013_DIAG
    #define OUT(field) cerr<<" " #field "="<<stats.field
    cerr<<"diag score="<<best.plan.score;
    OUT(restart);OUT(trial);OUT(accepted);OUT(repair);OUT(direct);OUT(clear1);OUT(clear2);
    OUT(junction1);OUT(junction2);OUT(junction3);OUT(junction_multi);OUT(real_improvements);
    OUT(nontrivial_improvements);OUT(winning_seed_kind);OUT(winning_before);OUT(winning_after);
    OUT(winning_extra_moves);OUT(winning_extra_links);OUT(winning_credit);OUT(winning_direct);
    OUT(winning_clear1);OUT(winning_clear2);OUT(winning_junction1);OUT(winning_junction2);OUT(winning_junction3);
    OUT(aligned);OUT(wire_cut);OUT(locked);OUT(no_side);OUT(unaffordable);OUT(junction_cells);
    OUT(junction_two);OUT(junction_no_source);OUT(junction_one_only);
    cerr<<'\n';
#endif
}
#endif

