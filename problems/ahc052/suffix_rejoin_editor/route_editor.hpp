#pragma once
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
