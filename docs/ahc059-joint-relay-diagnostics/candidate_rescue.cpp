#define REPAIR_MODE 12
#define REPAIR_RESERVE 25
#pragma GCC optimize("O3")
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>

#ifdef ORDINARY_INLINE
#define SMALL inline
#else
#define SMALL inline __attribute__((always_inline))
#endif
// AHC059, N=20.  Each cell is also an initial card ID.  S and E are path sentinels.
using Clock=std::chrono::steady_clock;
constexpr int N=20, C=400, S=400, E=401, LEN=402, CAP=804, INF=1000000;
Clock::time_point epoch;
inline int micros(){return int(std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-epoch).count());}
struct Rng {
    uint32_t x;
    SMALL uint32_t get(){x^=x<<13; x^=x>>17; x^=x<<5; return x;}
    SMALL unsigned draw(unsigned m){return (uint64_t(get())*m)>>32;}
};
int mate[LEN], tag[LEN];
unsigned char D[LEN][LEN];
int nb[C][40],dual[C][20];
SMALL int d(int a,int b){return D[a][b];}
SMALL int extra(int u,int x,int v){return d(u,x)+d(x,v)-d(u,v);}
int objective(const int* a,int n=C){int v=0;for(int i=0;i<=n;++i)v+=d(a[i],a[i+1]);return v;}
SMALL void swap2(int& a,int& b){int t=a;a=b;b=t;}
void prep(){
    for(int i=0;i<LEN;++i) for(int j=0;j<LEN;++j)
        D[i][j]=i==E||j==E?0:std::abs((i%C)/N-(j%C)/N)+std::abs(i%N-j%N);
    for(int u=0;u<C;++u){
        // Counting sort: geometric neighbours and neighbours in the paired metric.
        int cnt[80]{},tmp[LEN];
        for(int v=0;v<C;++v) ++cnt[d(u,v)];
        for(int k=1;k<80;++k)cnt[k]+=cnt[k-1];
        for(int v=C-1;v>=0;--v)tmp[--cnt[d(u,v)]]=v;
        for(int j=0;j<40;++j)nb[u][j]=tmp[j+1];
        std::memset(cnt,0,sizeof cnt);
        for(int v=0;v<C;++v)++cnt[d(u,v)+d(mate[u],mate[v])];
        for(int k=1;k<80;++k)cnt[k]+=cnt[k-1];
        for(int v=C-1;v>=0;--v)tmp[--cnt[d(u,v)+d(mate[u],mate[v])]]=v;
        for(int j=0;j<20;++j)dual[u][j]=tmp[j+1];
    }
}
bool read_input(){
    int n;if(!(std::cin>>n)||n!=N)return false;
    int first[C/2]; std::memset(first,-1,sizeof first);
    for(int i=0;i<C;i++){
        int t;std::cin>>t;tag[i]=t;
        if(first[t]<0)first[t]=i;else mate[i]=first[t],mate[first[t]]=i;
    }
    prep(); return true;
}
struct Path{
    int a[LEN];
    void init(){
        a[0]=S;a[C+1]=E;
        int used[C]{};
        for(int p=1;p<=C;p+=2){
            int best=INF,u=-1;
            for(int i=0;i<C;++i)if(!used[i]){
                int key=d(a[p-1],i)*4+d(i,mate[i]);
                if(key<best)best=key,u=i;
            }
            used[u]=used[mate[u]]=1;
            a[p]=u;a[p+1]=mate[u];
        }
    }
    uint64_t hash()const{uint64_t h=1;for(int i=1;i<=C;++i)h=(h^a[i])*1099511628211ULL;return h;}
};
struct Insertion{
    int delta=INF,l=0,r=0;
    SMALL void consider(int v,int i,int j){
        if(v<delta||(v==delta&&(i<l||(l==i&&j<r))))delta=v,l=i,r=j;
    }
};
// Same class-constrained optimum as the library routine, with both orientations
// fused, dense costs and reusable history. The lower indices win ties.
struct History{int cost,index;};
Insertion optimal(const int* w,const int* cls,int& u,int& v){
    History left[C/2+1]{},right[C/2+1]{};
    Insertion x,y;
    for(int g=1;g<C;++g){
        int a=w[g-1],b=w[g],edge=d(a,b),s=d(a,u)+d(u,b)-edge,t=d(a,v)+d(v,b)-edge;
        x.consider(d(a,u)+d(u,v)+d(v,b)-edge,g,g);
        y.consider(d(a,v)+d(v,u)+d(u,b)-edge,g,g);
        auto& l=left[cls[g]];auto& r=right[cls[g]];
        if(l.index){x.consider(l.cost+t,l.index,g);y.consider(r.cost+s,r.index,g);}
        if(!l.index||s<l.cost)l={s,g};
        if(!r.index||t<r.cost)r={t,g};
    }
    if(y.delta<x.delta){swap2(u,v);return y;}
    return x;
}
// Reproduce the 20k + 20k archived algorithm exactly at fixed effort.
// The extra control repeats the old second phase from the incumbent best.
long long warm_steps=0;
void warm(Path& best,bool blocks,uint32_t seed,int limit){
    Path cur=best;
    int score=objective(best.a),record=score;
    Rng rnd{seed}; double temp=1;
    for(int it=0;it<20000;++it){
        if(!(it&63)){
            if(micros()>=limit)return;
            temp=(blocks?2.:4.)*std::pow(.07,it/20000.);
        }
        ++warm_steps;
        int u=rnd.get()%C,v=mate[u];auto a=cur.a;
        int w[LEN],cls[LEN],stack[LEN];
        if(blocks&&it%4==0){
            int l=1;while(a[l]!=u&&a[l]!=v)++l;
            int r=l+1;while(a[r]!=u&&a[r]!=v)++r;
            if(r>l+1){
                int len=r-l+1,m=LEN-len;
                std::memcpy(w,a,l*sizeof(int));
                std::memcpy(w+l,a+r+1,(m-l)*sizeof(int));
                int cut=d(a[l-1],a[r+1])-d(a[l-1],a[l])-d(a[r],a[r+1]);
                auto cost=[&](int g,int rev){return d(w[g-1],a[rev?r:l])+d(a[rev?l:r],w[g])-d(w[g-1],w[g]);};
                int pos=1+rnd.get()%(m-1),rev=rnd.get()%2,add=cost(pos,rev);
                if(rnd.get()%5)for(int g=1;g<m;++g)for(int z=0;z<2;++z){
                    int dd=cost(g,z);if(dd<add)add=dd,pos=g,rev=z;
                }
                int delta=cut+add;
                if(delta>0&&(rnd.get()+.5)/4294967296.>=std::exp(-delta/temp))continue;
                std::memmove(w+pos+len,w+pos,(m-pos)*sizeof(int));
                for(int i=0;i<len;++i)w[pos+i]=a[rev?r-i:l+i];
                std::memcpy(a,w,sizeof w);
                score+=delta;if(score<record)record=score,best=cur;
                continue;
            }
        }
        int sz=1,sp=0,reduced=0;w[0]=S;stack[0]=0;
        for(int k=1;k<LEN;++k)if(a[k]!=u&&a[k]!=v){
            int z=a[k];reduced+=d(w[sz-1],z);cls[sz]=stack[sp];w[sz++]=z;
            if(z!=E){
                if(stack[sp]==tag[z]+1)--sp;
                else stack[++sp]=tag[z]+1;
            }
        }
        Insertion t;
        if(rnd.get()%5)t=optimal(w,cls,u,v);
        else{
            int l=1+rnd.get()%(C-1),r=l,seen=0;
            for(int g=1;g<C;++g)if(cls[g]==cls[l]&&rnd.get()%unsigned(++seen)==0)r=g;
            if(r<l)swap2(l,r);
            t={l==r? d(w[l-1],u)+d(u,v)+d(v,w[l])-d(w[l-1],w[l])
                : extra(w[l-1],u,w[l])+extra(w[r-1],v,w[r]),l,r};
        }
        int next=reduced+t.delta;
        if(next>score&&(rnd.get()+.5)/4294967296.>=std::exp((score-next)/temp))continue;
        std::memcpy(a,w,t.l*sizeof(int));a[t.l]=u;
        std::memcpy(a+t.l+1,w+t.l,(t.r-t.l)*sizeof(int));a[t.r+1]=v;
        std::memcpy(a+t.r+2,w+t.r,(C-t.r)*sizeof(int));
        score=next;if(score<record)record=score,best=cur;
    }
    assert(objective(best.a)==record);
}

struct Walk{
    Path cur,best;
    Path snapshot[64];
    int nshots=0;
    int idx[LEN],score,record;
    long long it=0,accepts[6]{};
    Rng rnd{617231};
    float noise[32768];
    double temp=1;
    void start(const Path& p){
        best=cur=p;score=record=objective(p.a);
        for(int i=0;i<LEN;++i)idx[p.a[i]]=i;
        for(int i=0;i<32768;++i)noise[i]=-std::log((i+.5)/32768.);
    }
    SMALL bool keep(int delta){return delta<=0||delta<temp*noise[rnd.get()&32767];}
    SMALL int near(int u){return (rnd.get()&3)?nb[u][rnd.draw(22)]:dual[u][rnd.draw(12)];}
    inline void rev(int l,int r){
        int* a=cur.a;
        for(;l<r;++l,--r){swap2(a[l],a[r]);idx[a[l]]=l;idx[a[r]]=r;}
    }
    SMALL void finish(int delta,int move){
        ++accepts[move];score+=delta;if(score<record)record=score,best=cur;
#ifdef DIFFERENTIAL
        int stack[C],sp=0;
        for(int i=1;i<=C;++i){
            int x=cur.a[i];assert(idx[x]==i);
            if(sp&&stack[sp-1]==mate[x])--sp;else stack[sp++]=x;
        }
        assert(sp==0&&objective(cur.a)==score);
#endif
    }
    // Sample one endpoint by geometry, then enumerate precisely its gap class.
    // From a gap after i, jump over the next card and its mate (cyclic at E).
    void pivot(int u,bool allow_flip){
        int v=mate[u],l=idx[u],r=idx[v],*a=cur.a;
        if(l>r)swap2(l,r);
        int nbid=near(u);
        if(nbid==v)return;
        int g=idx[nbid]-(rnd.get()&1);
        if(g==r)--g;
        if(g==l)--g;
        auto next=[&](int i)
#ifndef ORDINARY_INLINE
        __attribute__((always_inline))
#endif
        {++i;if(i==l)++i;if(i==r)++i;return i;};
        int gn=next(g);
        int cut=l+1==r?d(a[l-1],a[r+1])-d(a[l-1],a[l])-d(a[l],a[r])-d(a[r],a[r+1])
            :-extra(a[l-1],a[l],a[l+1])-extra(a[r-1],a[r],a[r+1]);
        int x=a[g],y=a[gn],cost=d(x,u)+d(u,v)+d(v,y)-d(x,y),h=g;
        bool flip=false;
        int alt=d(x,v)+d(v,u)+d(u,y)-d(x,y);
        if(alt<cost)cost=alt,flip=true;
        int eg=d(x,y),first=extra(x,u,y);
        for(int z=gn==C+1?0:idx[mate[y]]; z!=g;){
            int zn=next(z),b=a[z],c=a[zn];
            int cand=first+extra(b,v,c);
            if(cand<cost)cost=cand,h=z,flip=false;
            if(allow_flip){
                // Insert u and v around a reversed balanced interval.
                cand=(g<z?d(x,u)+d(u,b)+d(y,v)+d(v,c):d(b,v)+d(v,x)+d(c,u)+d(u,y))-eg-d(b,c);
                if(cand<cost)cost=cand,h=z,flip=true;
            }
            z=zn==C+1?0:idx[mate[c]];
        }
        int delta=cut+cost;
        if(!keep(delta))return;
        if(g==h&&flip){swap2(u,v);flip=false;}
        if(g>h)swap2(g,h),swap2(u,v);
        g-=(l<=g)+(r<=g);h-=(l<=h)+(r<=h);
        if(!flip&&l==g+1&&r==h+2&&a[l]==u)return;
        int lo=l<g+1?l:g+1,hi=r>h+2?r:h+2;
        // Remove both endpoints and reinsert; only touch the affected range.
        int w[LEN],p=lo;
        for(int i=lo;i<=hi;++i)if(i!=l&&i!=r)w[p++]=a[i];
        for(int i=lo;i<=g;++i)idx[a[i]=w[i]]=i;
        idx[a[g+1]=u]=g+1;
        for(int i=g+1;i<=h;++i)idx[a[i+1]=w[flip?h+g+1-i:i]]=i+1;
        idx[a[h+2]=v]=h+2;
        for(int i=h+3;i<=hi;++i)idx[a[i]=w[i-2]]=i;
        finish(delta,flip?1:0);
    }
    void relocate(int u){
        int* a=cur.a;
        int v=mate[u],l=idx[u],r=idx[v];
        if(l>r)swap2(l,r);
        int g=idx[near(u)]-(rnd.get()&1);
        if(g>=l&&g<r)return;
        if(rnd.get()&1)swap2(u,v);
        int delta=d(a[l-1],a[r+1])-d(a[l-1],a[l])-d(a[r],a[r+1]);
        if(g==l-1||g==r){
            if(a[l]==u)return;
            delta+=d(a[l-1],u)+d(v,a[r+1])-d(a[l-1],a[r+1]);
            if(!keep(delta))return;
            rev(l,r);
        }else{
            delta+=d(a[g],u)+d(v,a[g+1])-d(a[g],a[g+1]);
            if(!keep(delta))return;
            int w[LEN],len=r-l+1,lo,hi;
            for(int i=0;i<len;++i)w[i]=a[a[l]==u?l+i:r-i];
            if(g<l){
                std::memmove(a+g+1+len,a+g+1,(l-g-1)*sizeof(int));
                std::memcpy(a+g+1,w,len*sizeof(int));lo=g+1;hi=r;
            }else{
                std::memmove(a+l,a+r+1,(g-r)*sizeof(int));
                std::memcpy(a+g-len+1,w,len*sizeof(int));lo=l;hi=g;
            }
            for(int i=lo;i<=hi;++i)idx[a[i]]=i;
        }
        finish(delta,2);
    }
    // If l..r encloses c..e, BOTH side strips can be reversed simultaneously.
    // All paired endpoints across those strips are reversed on both sides.
    void spine(int u){
        int *a=cur.a,l=idx[u],r=idx[mate[u]];if(l>r)swap2(l,r);
        if(r<=l+2)return;
        int q=l+1+rnd.draw(r-l-1),c=q,e=idx[mate[a[q]]];
        if(c>e)swap2(c,e);
        int t=(rnd.get()&1),s=(rnd.get()&1);
        int i=l+t,j=c-1+s,k=e+1-s,m=r-t;
        if(i>j||k>m||(i==j&&k==m))return;
        int delta=d(a[i-1],a[j])+d(a[i],a[j+1])-d(a[i-1],a[i])-d(a[j],a[j+1])
                 +d(a[k-1],a[m])+d(a[k],a[m+1])-d(a[k-1],a[k])-d(a[m],a[m+1]);
        if(!keep(delta))return;
        if(k==j+1)delta+=d(a[i],a[m])+d(a[j],a[k])-d(a[i],a[k])-d(a[j],a[m]);
        rev(i,j);rev(k,m);finish(delta,3);
    }
    // Replace two labels in situ. This changes four spatial endpoints without
    // ever changing the order of openings and closings.
    void exchange(int u){
        int v=dual[u][rnd.draw(12)];
        if(v==mate[u])return;
        int *a=cur.a,p[4]={idx[u],idx[v],idx[mate[u]],idx[mate[v]]};
        auto partial=[&](){
            int sum=0;
            for(int i=0;i<4;++i){
                int k=p[i];
                sum+=d(a[k-1],a[k]);
                if(k+1!=p[0]&&k+1!=p[1]&&k+1!=p[2]&&k+1!=p[3])
                    sum+=d(a[k],a[k+1]);
            }
            return sum;
        };
        int before=partial();
        swap2(a[p[0]],a[p[1]]);swap2(a[p[2]],a[p[3]]);
        int delta=partial()-before;
        if(!keep(delta)){
            swap2(a[p[0]],a[p[1]]);swap2(a[p[2]],a[p[3]]);
            return;
        }
        for(int i=0;i<4;++i)idx[a[p[i]]]=p[i];
        finish(delta,4);
    }
    // A closed interval is a noncrossing matching on a circle, so any cyclic
    // cut, in either orientation, remains a reducible word. Moving the cut
    // changes only one internal edge and the two edges to the outside.
    SMALL int twist_delta(int l,int r,int g,bool rev)const {
        const int *a=cur.a,s=(g==r)?l:g+1;
        return d(a[l],a[r])-d(a[g],a[s])
             +d(a[l-1],a[rev?g:s])+d(a[rev?s:g],a[r+1])
             -d(a[l-1],a[l])-d(a[r],a[r+1]);
    }
    void twist(int u,int stage){
        int *a=cur.a,l=idx[u],r=idx[mate[u]];
        if(l>r)swap2(l,r);
        if(stage>=13&&((rnd.get()&3)==0)){
            int jump=1+rnd.draw(3);
            while(jump--&&r<C){
                int q=idx[mate[a[r+1]]];
                if(q<r+1)break;
                r=q;
            }
        }
        if(r-l<3)return;
        int bg=r,bd=0;bool br=false;
        auto offer=[&](int g){
            if(g<l||g>r)return;
            int x=twist_delta(l,r,g,false),y=twist_delta(l,r,g,true);
            if(x<bd){bd=x;bg=g;br=false;}
            if(y<bd){bd=y;bg=g;br=true;}
        };
        if(r-l<=8){
            for(int g=l;g<=r;++g)offer(g);
        }else{
            // A sample with annealed positive moves remains possible.
            bg=l+rnd.draw(r-l);
            br=(rnd.get()&1);
            bd=twist_delta(l,r,bg,br);
            offer(l+rnd.draw(r-l));
            if(a[l-1]!=S)offer(idx[near(a[l-1])]-1);
            if(a[r+1]!=E)offer(idx[near(a[r+1])]);
            offer(r);
        }
        if(!bd&&bg==r&&!br)return;
        if(!keep(bd))return;
        if(bg!=r)std::rotate(a+l,a+bg+1,a+r+1);
        if(br)std::reverse(a+l,a+r+1);
        for(int i=l;i<=r;++i)idx[a[i]]=i;
        finish(bd,5);
    }

    SMALL void step(int stage){
        ++it;
        int u=rnd.draw(C),k=rnd.get()&15;
        if(stage>=12&&k==(stage>=13?5:6))twist(u,stage);
        else if(stage>=8&&k<2)exchange(u);
        else if(stage>=3&&k<4)spine(u);
        else if(k>=11)relocate(u);
        else pivot(u,stage>=3);
    }
    void search(int stage,int deadline,int fixed){
        int t0=micros();
        int dur=deadline-t0,last=0;
        for(int b=0;;b+=2048){
            int elapsed=micros()-t0;
            if(elapsed>=dur||(fixed&&b>=fixed))break;
            double r=fixed?double(b)/fixed:double(elapsed)/dur;
            if(stage>=10&&nshots<64&&r>=.46+.54*nshots/64.){
                snapshot[nshots++]=cur;
            }
            if(stage>=9){
                // Spend more of the run on nonzero detours, then restart twice.
                int epoch_id=r<.55?0:(r<.82?1:2);
                double x=epoch_id==0?r/.55:(epoch_id==1?(r-.55)/.27:(r-.82)/.18);
                if((epoch_id==1&&last==0)||(epoch_id==2&&last==1)){
                    score=record;cur=best;for(int j=1;j<=C;++j)idx[cur.a[j]]=j;
                }
                last=epoch_id;
                temp=(epoch_id==0?2.1:1.03)*std::pow(epoch_id==0?.20:.36,x);
            }else temp=2.35*std::pow(.08,r);
            int stop=(fixed&&fixed<b+2048)?fixed:b+2048;
            for(int i=b;i<stop;++i)step(stage);
        }
    }
};
// Relay: move one original pickup at k to a previous gap g and drop at h,
// restoring the same stack at h. k now picks up the card at its new station.
// A station may be an original cell vacated before h; reserve it permanently in the conservative mode; reuse only after the last visit otherwise.
struct Relay{
    struct Event{int x,id;bool put;int card=-1;};
    struct Choice{int saving=0,g=-1,h=-1,e=-1;};
    Event a[CAP]{};
    int n=C,sp[CAP]{},cls[CAP]{},at[C]{},station[C]{},used[C]{},split[C/2]{},last[C]{};
    int reuses=0,neutral=0;
    int count=0,distant=0,saved=0,distant_saved=0,checked=0;long long examined=0;
    void reset(const Path& path){
        n=C;a[0]={S,-1,false};a[n+1]={E,-1,false};
        for(int i=1;i<=n;++i){int x=path.a[i];a[i]={x,tag[x],false,x};}
        index();
    }
    void index(){
        int dep=0;sp[0]=0;cls[0]=0;
        for(int i=1;i<=n;++i){
            last[a[i].x]=i;
            int id=a[i].id+1;
            if(sp[dep]==id)--dep;else sp[++dep]=id;
            cls[i]=sp[dep];
            if(!a[i].put&&a[i].id<C/2)at[a[i].card]=i;
        }
        assert(!dep);
    }
    int cost() const{
        int k=0;for(int i=0;i<n;++i)k+=d(a[i].x,a[i+1].x);
        return k;
    }
    int limit(int p)const{return at[p]<at[mate[p]]?at[p]:at[mate[p]];}
    Choice choose(int p,int mode,bool free_slide=false){
        Choice best;if(free_slide)best.saving=-1;
        int k=at[p],b=mode>=6?k-1:std::min(k-1,limit(p)),x=a[k-1].x,y=a[k+1].x;
        int room=extra(x,p,y);
        if(!room)return best;
        int gmin[CAP],hmin[CAP],z=0;
        std::memset(gmin,0x3f,sizeof gmin);
        for(int h=0;h<b;++h){
            if(h&&(mode>=11?last[a[h].x]==h:!used[a[h].x]))station[z++]=a[h].x;
            int c=cls[h],u=a[h].x,v=a[h+1].x;
            if(c==tag[p]+1)continue;
            int prior=(mode&1)?gmin[c]:INF;
            int same=extra(u,p,v);
            // For a single gap, visiting p then e is at least as costly as p.
            if(same<room-best.saving||prior<room-best.saving){
                examined+=z;
                for(int j=0;j<z;++j){
                    int e=station[j];
                    int benefit=room-extra(x,e,y);
                    if(benefit<=best.saving)continue;
                    int c1=d(u,p)+d(p,e)+d(e,v)-d(u,v);
                    int c2=prior+extra(u,e,v);
                    int gain=benefit-(c1<c2?c1:c2);
                    if(gain>best.saving)best={gain,c1<=c2?h:hmin[c],h,e};
                }
            }
            if(same<gmin[c])gmin[c]=same,hmin[c]=h;
        }
        ++checked;
        return best;
    }
    void add(int p,Choice t,bool timed=false){
        int k=at[p],x=t.e,h=t.h,g=t.g;
        assert((timed||t.saving>=0)&&g<=h&&h<k-1&&cls[h]!=tag[p]+1&&(timed||last[x]<=h)&&cls[h]==cls[g]);
        if(used[x]||used[p])++reuses;
        if(!t.saving)++neutral;
        a[k].x=x;used[p]=used[x]=split[tag[p]]=1;
        int id=C/2+tag[p];
        std::memmove(a+h+3,a+h+1,(n-h+1)*sizeof(Event));
        std::memmove(a+g+2,a+g+1,(h-g)*sizeof(Event));
        a[g+1]={p,id,false,p};a[h+2]={x,id,true,p};n+=2;
        saved+=t.saving;++count;
        if(g!=h)++distant,distant_saved+=t.saving;
        index();
    }
    void polish(int mode,int deadline,uint32_t trial=0){
        Rng rng{trial};int order[C];
        for(int j=0;j<C;++j)order[j]=j;
        if(trial)for(int j=C;j>=2;--j)swap2(order[j-1],order[rng.draw(j)]);
        for(int pass=0;pass<10;++pass){
            int before=count;
            for(int i=0;i<C;++i){
                int p=order[i];
                if((i&15)==0&&micros()>=deadline)return;
                if((mode<11&&used[p])||split[tag[p]])continue;
                bool slide=trial&&pass==0&&(rng.get()&1);
                auto t=choose(p,mode,slide);
                if(t.saving>0||(slide&&t.e>=0))add(p,t);
            }
            if(count==before)break;
        }
    }
    void emit()const{
        int r=0,c=0;
        for(int i=1;i<=n;++i){
            int y=a[i].x/N,x=a[i].x%N;
            while(r<y)++r,std::cout<<"D\n";
            while(r>y)--r,std::cout<<"U\n";
            while(c<x)++c,std::cout<<"R\n";
            while(c>x)--c,std::cout<<"L\n";
            std::cout<<(a[i].put?"X\n":"Z\n");
        }
    }
};

namespace station {
struct Item{int val=INF,cell=-1;};
struct Top {
    Item one,two;
    SMALL static bool lower(Item p,Item q){return p.val<q.val||(p.val==q.val&&p.cell<q.cell);}
    SMALL void add(Item p){
        if(p.cell<0)return;
        if(p.cell==one.cell){if(lower(p,one))one=p;return;}
        if(p.cell==two.cell){if(lower(p,two))two=p; if(lower(two,one))swap(two,one);return;}
        if(lower(p,one))two=one,one=p;
        else if(lower(p,two))two=p;
    }
    SMALL void take(const Top& q,int w){
        add({q.one.val+w,q.one.cell});add({q.two.val+w,q.two.cell});
    }
    SMALL static void swap(Item& a,Item& b){auto c=a;a=b;b=c;}
};
struct Hit{int value=INF,x=-1,y=-1;};
Hit select(const int* A,const int* B,int k,bool neq,bool brute=false){
    Hit best;
    auto offer=[&](int cost,int x,int y){
        if(cost<best.value||(cost==best.value&&(x<best.x||(x==best.x&&y<best.y))))
            best={cost,x,y};
    };
    if(brute){
        for(int x=0;x<C;++x)if(A[x]<INF)
            for(int y=0;y<C;++y)if(B[y]<INF&&(!neq||x!=y))
                offer(A[x]+B[y]+k*d(x,y),x,y);
        return best;
    }
    if(!k){
        Top t;
        for(int y=0;y<C;++y)if(B[y]<INF)t.add({B[y],y});
        for(int x=0;x<C;++x)if(A[x]<INF){
            Item q=neq&&t.one.cell==x?t.two:t.one;
            if(q.cell>=0)offer(A[x]+q.val,x,q.cell);
        }
        return best;
    }
    Top f[C];
    for(int x=0;x<C;++x)if(B[x]<INF)f[x].one={B[x],x};
    // Separable L1 distance transform, retaining the two distinct origins.
    for(int i=0;i<N;i++){
        const int r=i*N;
        for(int j=1;j<N;++j)f[r+j].take(f[r+j-1],k);
        for(int j=N-2;j>=0;--j)f[r+j].take(f[r+j+1],k);
    }
    for(int i=1;i<N;i++)for(int j=0;j<N;++j)f[i*N+j].take(f[(i-1)*N+j],k);
    for(int i=N-2;i>=0;--i)for(int j=0;j<N;++j)f[i*N+j].take(f[(i+1)*N+j],k);
    for(int x=0;x<C;++x)if(A[x]<INF){
        Item q=neq&&f[x].one.cell==x?f[x].two:f[x].one;
        if(q.cell>=0)offer(A[x]+q.val,x,q.cell);
    }
    return best;
}
struct Measure{
    int spent=0,gain=0,single=0,pair=0,test=0;
    int opt=0,repair_test=0,repair_legal=0,repair_gain=0,repair_accept=0,repair_two=0;
    long long fast_us=0,slow_us=0;
};
struct Stations {
    Relay& r;
    int release[C]{},down[C]{},up[C]{},who[CAP]{},es[C]{},m=0;
    explicit Stations(Relay& s):r(s){
        for(int i=1;i<=r.n;++i){
            const auto& e=r.a[i];
            if(e.card<0)continue;
            if(!release[e.card]&&!e.put)release[e.card]=i;
            if(e.put)down[e.card]=i,who[i]=e.card+1,es[m++]=e.card;
        }
        for(int i=1;i<=r.n;++i){
            const auto& e=r.a[i];
            if(e.card>=0&&!e.put&&down[e.card]&&e.id<C/2)up[e.card]=i,who[i]=e.card+1;
        }
        for(int i=0;i<m;++i)assert(down[es[i]]<up[es[i]]&&release[es[i]]<down[es[i]]);
    }
    bool overlaps(int p,int q)const{return down[p]<up[q]&&down[q]<up[p];}
    SMALL int cell(int p)const{return r.a[down[p]].x;}
    void assign(int p,int x){r.a[down[p]].x=r.a[up[p]].x=x;}
    int unaries(int p,int q,int* h){
        int x=down[p],y=up[p],edges[4]={x-1,x,y-1,y},nbr[4],cnt=0,k=0;
        bool unavailable[C]{};
        for(int i=0;i<m;++i){
            int z=es[i];
            if(z!=p&&z!=q&&overlaps(z,p))unavailable[cell(z)]=true;
        }
        for(int i=0;i<4;++i){
            int edge=edges[i];
            if(i&&edges[i-1]==edge)continue;
            int other=(who[edge]==p+1)?edge+1:edge;
            if(who[other]==p+1)continue;
            if(q>=0&&who[other]==q+1)++k;
            else nbr[cnt++]=r.a[other].x;
        }
        for(int i=0;i<C;++i){
            int u=INF;
            if(!unavailable[i]&&release[i]<x){
                u=0;for(int j=0;j<cnt;++j)u+=d(nbr[j],i);
            }
            h[i]=u;
        }
        return k;
    }
    int solo(int p){
        int h[C];unaries(p,-1,h);
        int x=cell(p),cur=x;
        for(int z=0;z<C;++z)if(h[z]<h[x])x=z;
        assign(p,x);return h[cur]-h[x];
    }
    int coupling(int p,int q)const{
        int cnt=0,x=down[p],y=up[p];
        int e[4]={x-1,x,y-1,y};
        for(int i=0;i<4;++i)if(!i||e[i]!=e[i-1]){
            int z=who[e[i]]!=p+1?e[i]:e[i]+1;
            if(who[z]==q+1)++cnt;
        }
        return cnt;
    }
    int duo(int p,int q,Measure& o,bool slow=false){
        int A[C],B[C],k=unaries(p,q,A);
        assert(k==coupling(p,q));
        unaries(q,p,B);
        const int x=cell(p),y=cell(q),before=A[x]+B[y]+k*d(x,y);
        const bool neq=overlaps(p,q);
        ++o.test;
        const auto h=select(A,B,k,neq,slow);
#ifdef REPAIR_ORACLE
        auto t=Clock::now();
        auto ref=select(A,B,k,neq,!slow);
        o.slow_us+=std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-t).count();
        assert(h.x==ref.x&&h.y==ref.y&&h.value==ref.value);
#endif
        assert(h.value<=before);
        if(h.value==before)return 0;
        assign(p,h.x);assign(q,h.y);return before-h.value;
    }
    int optimize(int until,Rng& rng,Measure& o,bool both,int fixed=0,bool slow=false){
        int before=r.cost(),gain=0;
        for(int t=0;t<3;++t){
            int n=0;
            for(int i=0;i<m;++i){
                int y=solo(es[(i+t)%m]);
                gain+=y;n+=y>0;o.single+=y>0;
            }
            if(!n)break;
        }
        if(both){
            int eval=0;
            for(int t=0;t<3;++t){
                int adjust=0;
                for(int i=0;i<m;++i){
                    int p=es[(i+t)%m];
                    for(int j=i+1;j<m;++j){
                        if(fixed&&eval>=fixed)goto done;
                        if(!fixed&&(eval&7)==0&&micros()>=until)goto done;
                        int q=es[(j+t)%m],k=coupling(p,q);
                        if(!k&&(!overlaps(p,q)||(rng.get()&3)))continue;
                        int a=duo(p,q,o,slow);
                        ++eval;
                        gain+=a;adjust+=a>0;o.pair+=a>0;
                    }
                }
                if(!adjust)break;
            }
        }
        done:
        assert(before-r.cost()==gain);
        o.gain+=gain;
        return gain;
    }
};
}

namespace repair {
bool legal(const Relay& r){
    int board[C],pile[C],sp=0,live=C;
    for(int i=0;i<C;++i)board[i]=i;
    for(int i=1;i<=r.n;++i){
        const auto &a=r.a[i];
        const int x=a.x,p=a.card;
        if(x<0||x>=C||p<0||p>=C)return false;
        if(a.put){
            if(board[x]>=0||!sp||pile[sp-1]!=p)return false;
            board[x]=pile[--sp];
        }else {
            if(board[x]!=p)return false;
            board[x]=-1;
            if(sp&&tag[pile[sp-1]]==tag[p]){--sp;live-=2;}
            else pile[sp++]=p;
        }
    }
    return !live&&!sp&&r.n+r.cost()<=16000;
}
void rebuild(Relay& r,int pathcost){
    std::fill_n(r.at,C,-1);
    std::fill_n(r.used,C,0);
    std::fill_n(r.last,C,0);
    std::fill_n(r.split,C/2,0);
    r.count=r.distant=r.distant_saved=r.neutral=r.reuses=0;
    for(int i=1;i<=r.n;++i){
        const auto& a=r.a[i];
        if(a.put){r.used[a.x]=r.used[a.card]=1;r.split[tag[a.card]]=1;++r.count;}
    }
    r.saved=pathcost-r.cost();
    r.index();
}
bool detach(const Relay& from,Relay& out,int pathcost,int p,int q=-1){
    out=from;
    int j=1;
    for(int i=1;i<=from.n;++i){
        auto a=from.a[i];
        if(a.card==p||a.card==q){
            if(a.id>=C/2)continue; // the early pickup and the drop of that physical card
            a.x=a.card;
        }
        out.a[j++]=a;
    }
    out.n=j-1;out.a[j]={E,-1,false,-1};
    if(!legal(out))return false;
    rebuild(out,pathcost);
    return true;
}
int evaluate(Relay& best,int pathcost,int until,Rng& rng,station::Measure& m,int mode,int fixed=0){
    const int start=best.cost(), t0=micros();
    if(mode>0){
        station::Stations s(best);
        s.optimize(until,rng,m,mode>=2,fixed);
        rebuild(best,pathcost);
        assert(legal(best));
    }
    if(mode<3) {m.spent=micros()-t0;return start-best.cost();}

    int retry=0,stable=0;
    Relay second,pivot=best;
    while((fixed?retry<fixed:micros()<until)){
        ++retry;
        int vars[C],M=0;
        for(int i=1;i<=pivot.n;++i)if(pivot.a[i].put)vars[M++]=pivot.a[i].card;
        if(!M)break;
        int p=vars[rng.draw(M)],q=-1;
        if(M>1&&retry%4){
            if(retry%3==1) {
                // Permit correcting the previous pickup that freed the station it now occupies.
                int cell=-1;
                for(int i=1;i<=pivot.n;++i)if(pivot.a[i].put&&pivot.a[i].card==p)cell=pivot.a[i].x;
                if(cell>=0&&pivot.split[tag[cell]]&&tag[p]!=tag[cell]){
                    for(int i=1;i<=pivot.n;++i)if(pivot.a[i].put&&tag[pivot.a[i].card]==tag[cell])q=pivot.a[i].card;
                }
            }
            if(q<0){
                q=vars[rng.draw(M)];
                if(q==p)q=-1;
            }
        }
        ++m.repair_test;
        if(!detach(pivot,second,pathcost,p,q)){++stable;continue;}
        ++m.repair_legal;
        int pool[10]={p,q,mate[p],q<0?-1:mate[q],-1,-1,-1,-1,-1,-1};
        // Original card location stays part of the identity, even if an earlier attempted move changed its station.
        for(int i=4;i<10;++i)pool[i]=nb[i&1||q<0?p:q][rng.draw(18)];
        if(retry%2==1)swap2(pool[0],pool[1]);
        int saved0=second.cost();
        for(int i=0;i<10&&(fixed||micros()<until);++i){
            int u=pool[i];
            if(u<0||second.split[tag[u]])continue;
            auto t=second.choose(u,11,i<2&&retry%5==0);
            if(t.e>=0)second.add(u,t);
        }
        if(second.cost()>saved0||!legal(second))continue;
        if(second.cost()>=best.cost()&&second.cost()<=best.cost()+4&&retry%5==0){
            station::Stations st(second);
            for(int k=0;k<st.m;++k){
                int before=second.cost(),s=st.solo(st.es[k]);
                assert(s==before-second.cost());
            }
            rebuild(second,pathcost);
        }
        if(second.cost()<best.cost()){
            assert(legal(second));
            m.repair_gain+=best.cost()-second.cost();++m.repair_accept;
            m.repair_two+=q>=0;
            best=second;pivot=best;stable=0;
        }else{
            ++stable;
            if((retry%7==0&&second.cost()<=best.cost()+1)||second.cost()==best.cost())pivot=second;
            if(stable>=50){pivot=best;stable=0;}
        }
    }
    assert(best.saved==pathcost-best.cost()&&legal(best));
    m.spent=micros()-t0;
    return start-best.cost();
}
}

namespace timed {
struct Opt {int cell=-1; Relay::Choice ch;};
SMALL bool prefer(const Opt& x,const Opt& y){
    if(x.ch.saving!=y.ch.saving)return x.ch.saving>y.ch.saving;
    if(x.ch.h!=y.ch.h)return x.ch.h<y.ch.h;
    if(x.ch.g!=y.ch.g)return x.ch.g<y.ch.g;
    return x.cell<y.cell;
}
// The output includes equal-gain, alternative stations, and can keep a mildly
// non-improving first leg when a second physical card pays back the detour.
int choose(const Relay& r,int p,Opt* out,int max_keep,int tolerance){
    assert(!r.split[tag[p]]);
    const int k=r.at[p],x=r.a[k-1].x,y=r.a[k+1].x;
    const int alt=extra(x,p,y);
    if(alt+tolerance<=0||k<3)return 0;
    int release[C]{},ready[C]{},drop[C]{};
    for(int i=1;i<k;++i){
        const auto a=r.a[i];
        if(a.put)drop[a.card]=i;
        else{
            if(!release[a.card])release[a.card]=i;
            if(drop[a.card]&&a.id<C/2)ready[a.x]=i,drop[a.card]=0;
        }
    }
    // An occupation starting before the final pickup cannot be crossed.
    // If it ends after k, this station is ruled out for the whole interval.
    for(int i=0;i<C;++i)if(drop[i])ready[r.a[drop[i]].x]=k;
    int when[CAP],next[C];std::fill_n(when,CAP,-1);
    for(int e=0;e<C;++e)if(release[e]){
        int h=std::max(release[e],ready[e]);
        if(h<k-1){next[e]=when[h];when[h]=e;}
    }
    int gs[CAP],mini[CAP];std::fill_n(mini,CAP,INF);
    Opt stations[C];
    for(int e=0;e<C;++e)stations[e]={e,{-tolerance-1,-1,-1,-1}};
    int a_ready[C],z=0;
    for(int h=0;h<k-1;++h){
        for(int e=when[h];e>=0;e=next[e])a_ready[z++]=e;
        const int c=r.cls[h],a=r.a[h].x,b=r.a[h+1].x;
        const int pre=mini[c],here=extra(a,p,b);
        if(c==tag[p]+1)continue;
        if(std::min(pre,here)<=alt+tolerance)for(int j=0;j<z;++j){
            const int e=a_ready[j],residual=alt-extra(x,e,y);
            if(residual-std::min(pre,here)<stations[e].ch.saving)continue;
            const int same=d(a,p)+d(p,e)+d(e,b)-d(a,b);
            const int different=pre+extra(a,e,b);
            const int best=std::min(same,different);
            const int gain=residual-best;
            if(gain>stations[e].ch.saving)
                stations[e].ch={gain,same<=different?h:gs[c],h,e};
        }
        if(here<mini[c])mini[c]=here,gs[c]=h;
    }
    int count=0;
    for(int e=0;e<C;++e){
        const Opt o=stations[e];if(o.ch.e<0)continue;
        if(count==max_keep&&!prefer(o,out[count-1]))continue;
        int j=std::min(count,max_keep-1);
        while(j>0&&prefer(o,out[j-1])){out[j]=out[j-1];--j;}
        out[j]=o;if(count<max_keep)++count;
    }
    return count;
}
}

namespace timed {
int branch(Relay& best,const Relay& base,int p,int q,int pathcost,int until,
           Rng& rng,station::Measure& ms,bool fixed){
    Opt options[6];
    int n=choose(base,p,options,6,2);
    int check=0;
    for(int i=-1;i<n;++i){
        if(!fixed&&micros()>=until)break;
        Relay state=base;
        if(i>=0)state.add(p,options[i].ch,true);
        int added=0;
        if(q>=0&&!state.split[tag[q]]){
            Opt c;
            if(choose(state,q,&c,1,0)&&c.ch.saving>=0){state.add(q,c.ch,true);++added;}
        }
        int x=nb[p][rng.draw(18)];
        if(x!=p&&x!=q&&!state.split[tag[x]]){
            Opt c;
            if(choose(state,x,&c,1,0)&&c.ch.saving>0){state.add(x,c.ch,true);++added;}
        }
        ++ms.opt;
        if(!repair::legal(state))continue;
        int z=state.cost();
        if(z<best.cost()){
            ++ms.repair_accept;ms.repair_two+=q>=0&&added>0;
            ms.repair_gain+=best.cost()-z;
            best=state;check=1;
        }
    }
    if(check)repair::rebuild(best,pathcost);
    return check;
}
int optimize(Relay& best,int path,int due,Rng& rng,station::Measure& ms,int limit=0){
    int it=0,sum=0;
    while(limit?it<limit:micros()<due){
        ++it;
        int vars[C],cnt=0;
        for(int i=1;i<=best.n;++i)if(best.a[i].put)vars[cnt++]=best.a[i].card;
        if(!cnt)break;
        int p=vars[rng.draw(cnt)],q=-1;
        if(cnt>1&&it%3!=0){
            q=vars[rng.draw(cnt)];
            if(q==p)q=-1;
        }
        Relay detached;
        ++ms.repair_test;
        if(!repair::detach(best,detached,path,p,q))continue;
        ++ms.repair_legal;
        sum+=branch(best,detached,p,q,path,due,rng,ms,limit!=0);
    }
    return sum;
}
}

namespace greedy {
struct Meta {int tries=0,applied=0,count=0,gain=0,score=INF;};
struct Candidate {int p=-1;Relay::Choice c;int tie=0;};
int build(Relay& out,const Path& p,int until,int depart,Rng& rng,Meta& m) {
    out=Relay{};out.reset(p);
    const int original=out.cost();
    for(int t=0;t<200;++t){
        if(micros()>=until)break;
        Candidate best[2];int room[C],queue[C],z=0;
        for(int u=0;u<C;++u)if(!out.split[tag[u]]){
            int i=out.at[u];
            int c=extra(out.a[i-1].x,u,out.a[i+1].x);
            if(c>0){queue[z++]=u;room[u]=c;}
        }
        std::sort(queue,queue+z,[&](int u,int v){return room[u]!=room[v]?room[u]>room[v]:u<v;});
        const bool second=(t==depart||t==depart+2)&&depart>=0;
        for(int i=0;i<z;++i){
            int u=queue[i];
            if(best[second?1:0].c.saving>room[u])break;
            if((i&15)==0&&micros()>=until)break;
            auto a=out.choose(u,11);++m.tries;
            int tie=(depart<0)?u:rng.draw(C);
            if(a.saving<=0)continue;
            auto better=[](Candidate x,Candidate y){
                return x.c.saving>y.c.saving||(x.c.saving==y.c.saving&&x.tie<y.tie);
            };
            Candidate q{u,a,tie};
            if(better(q,best[0])){best[1]=best[0];best[0]=q;}
            else if(better(q,best[1]))best[1]=q;
        }
        if(best[0].p<0)break;
        const auto a=second&&best[1].p>=0?best[1]:best[0];
        out.add(a.p,a.c);++m.count;
    }
    assert(out.cost()==original-out.saved&&repair::legal(out));
    return out.cost();
}
void maximize(Relay& best,const Path& p,int until,Rng& rng,Meta& m){
    const int before=best.cost();
    Relay proposal;
    for(int i=-1;i<6&&micros()<until;++i){
        int z=build(proposal,p,until,i,rng,m);
        m.score=std::min(m.score,z);
        if(z<best.cost()){best=proposal;++m.applied;}
    }
    m.gain=before-best.cost();
}
}

namespace carry {
struct Choice {int saving=0,g=-1,h=-1,A=-1,B=-1;};
struct Stats {int tested=0,accepted=0,wins=0,change=0,transforms=0;};
void release(const Relay& r,int k,int* when){
    int down[C]{},first[C]{},ready[C]{};
    for(int i=1;i<k;++i){
        const auto e=r.a[i];
        if(e.put)down[e.card]=i;
        else{
            if(!first[e.card])first[e.card]=i;
            if(down[e.card]&&e.id<C/2)ready[e.x]=i,down[e.card]=0;
        }
    }
    for(int i=0;i<C;++i)if(down[i])ready[r.a[down[i]].x]=k;
    for(int i=0;i<C;++i)when[i]=first[i]?std::max(ready[i],first[i]):INF;
}
Choice choose(const Relay& r,int p,int q,int until,Stats& info){
    const int k=r.at[p],l=r.at[q],limit=std::min(k,l)-1;
    Choice best;
    if(limit<=0)return best;
    int edges[4]={k-1,k,l-1,l};
    std::sort(edges,edges+4);
    int base=0,n1=0,n2=0,couple=1,nbp[3],nbq[3];
    for(int j=0;j<4;++j){
        int i=edges[j];
        if(j&&i==edges[j-1])continue;
        base+=d(r.a[i].x,r.a[i+1].x);
        int x=i,y=i+1;
        if(x==l||y==k)swap2(x,y);
        if(x==k&&y==l)++couple;
        else if(x==k||y==k)nbp[n1++]=r.a[x==k?y:x].x;
        else nbq[n2++]=r.a[x==l?y:x].x;
    }
    int free1[C],free2[C],u1[C],u2[C],Q[C];
    release(r,k,free1);release(r,l,free2);
    int m1=INF,m2=INF;
    for(int e=0;e<C;++e){
        int a=0,b=0;
        for(int i=0;i<n1;++i)a+=d(e,nbp[i]);
        for(int i=0;i<n2;++i)b+=d(e,nbq[i]);
        u1[e]=a;u2[e]=b;Q[e]=b+d(q,e);
        if(free1[e]<limit)m1=std::min(m1,a);
        if(free2[e]<limit)m2=std::min(m2,b);
    }
    if(m1+m2>=base)return best;
    int earlier[CAP],source[CAP],A[C],B[C],Z[C];
    std::fill_n(earlier,CAP,INF);
    const int beam=d(p,q);
    for(int h=0;h<limit;++h){
        if((h&15)==0&&micros()>=until)break;
        const int c=r.cls[h];
        if(c==tag[p]+1)continue;
        const int a=r.a[h].x,b=r.a[h+1].x,de=d(a,b);
        const int start=d(a,p)+beam-de, load=start+d(q,b);
        const int prev=earlier[c];
        if(std::min(load,prev)+m1+m2<base-best.saving){
            int x=INF,y=INF,z=INF;
            for(int e=0;e<C;++e){
                A[e]=free1[e]<=h?u1[e]+d(e,b):INF;
                if(free2[e]<=h){B[e]=u2[e]+d(a,e);Z[e]=Q[e];}
                else B[e]=Z[e]=INF;
                x=std::min(x,A[e]);y=std::min(y,B[e]);z=std::min(z,Z[e]);
            }
            auto test=[&](const int* f,int price,int lower,int g){
                if(lower+price+x>=base-best.saving)return;
                auto a=station::select(A,f,couple,true);
                ++info.transforms;
                int value=base-price-a.value;
                if(value>best.saving)best={value,g,h,a.x,a.y};
            };
            test(Z,start,z,h);
            if(prev<INF)test(B,prev,y,source[c]);
        }
        if(load<earlier[c])earlier[c]=load,source[c]=h;
    }
    return best;
}
bool use(const Relay& r,Relay& w,int p,int q,Choice c,int norm){
    w=r;
    int j=1;
    auto insert=[&](int i){
        if(i==c.g){
            w.a[j++]={p,C/2+tag[p],false,p};
            w.a[j++]={q,C/2+tag[q],false,q};
        }
        if(i==c.h){
            w.a[j++]={c.B,C/2+tag[q],true,q};
            w.a[j++]={c.A,C/2+tag[p],true,p};
        }
    };
    insert(0);
    for(int i=1;i<=r.n;++i){
        w.a[j]=r.a[i];
        if(i==r.at[p])w.a[j].x=c.A;
        if(i==r.at[q])w.a[j].x=c.B;
        ++j;insert(i);
    }
    w.a[j]={E,-1,false,-1};w.n=j-1;
    assert(w.n==r.n+4&&c.saving==r.cost()-w.cost());
    if(!repair::legal(w))return false;
    repair::rebuild(w,norm);
    return true;
}
int optimize(Relay& best,int path,int due,Rng& rng,Stats& stat){
    int old=best.cost();
    for(int epoch=0;epoch<10&&micros()<due;++epoch){
        struct Q{int merit,p,q;};
        Q cand[C*8];int n=0,room[C];
        for(int p=0;p<C;++p){
            if(best.split[tag[p]]){room[p]=0;continue;}
            int k=best.at[p];
            room[p]=extra(best.a[k-1].x,p,best.a[k+1].x);
        }
        for(int p=0;p<C;++p)if(room[p]>0){
            for(int j=0;j<8;++j){
                int q=nb[p][j];
                if(room[q]&&tag[p]!=tag[q]){
                    int merit=(room[p]+room[q])*6+d(p,q)*-2+int(rng.draw(7));
                    cand[n++]={merit,p,q};
                }
            }
        }
        std::sort(cand,cand+n,[](Q a,Q b){return a.merit>b.merit;});
        int top=0,save=0;
        Relay replacement;
        for(int i=0;i<n&&i<64&&micros()<due;++i){
            auto [weight,p,q]=cand[i];
            auto z=choose(best,p,q,due,stat);
            ++stat.tested;
            if(z.saving>save&&use(best,replacement,p,q,z,path)){
                save=z.saving;
                // Always prefer a complete legal improvement, but seek competing carries.
                top=i;
                break;
            }
        }
        if(!save)break;
        best=replacement;
        ++stat.accepted;stat.change+=save;
    }
    return old-best.cost();
}
}

namespace rotate_tape {
struct Stats {int offers=0,invalid=0,positive=0,accepts=0,gain=0,relay_span=0;};
struct Pick{int p=0,delta=INF;bool rev=false;};
void make_mate(const Relay& r,int* pair){
    int first[C];std::fill_n(first,C,-1);
    for(int i=1;i<=r.n;++i){
        int z=r.a[i].id;
        assert(z>=0&&z<C);
        if(first[z]<0)first[z]=i;
        else pair[i]=first[z],pair[first[z]]=i;
    }
}
int optimize(Relay& best,Path& path,int until,Rng& rng,Stats& m,int mode,int fixed=0){
    int relative=0,tries=0;
    int pair[CAP];
    make_mate(best,pair);
    while(fixed?tries<fixed:micros()<until){
        ++tries;
        const auto* a=best.a;
        int l=1+rng.draw(best.n),r=pair[l];
        if(l>r)swap2(l,r);
        if((rng.get()&3)==0){
            int hop=1+rng.draw(3);
            while(hop--&&r<best.n&&pair[r+1]>r+1)r=pair[r+1];
        }
        if(mode>=3&&tries%101==0)l=1,r=best.n;
        if(r-l<3)continue;
        auto score=[&](int g,bool rev){
            int s=g==r?l:g+1;
            return d(a[l].x,a[r].x)-d(a[g].x,a[s].x)
              +d(a[l-1].x,a[rev?g:s].x)+d(a[rev?s:g].x,a[r+1].x)
              -d(a[l-1].x,a[l].x)-d(a[r].x,a[r+1].x);
        };
        Pick opt[3];
        auto check=[&](int g){
            for(int rev=0;rev<2;++rev){
                int delta=score(g,rev);
                if(delta>=0)continue;
                for(auto& q:opt)if(delta<q.delta){
                    Pick fresh{g,delta,bool(rev)};
                    std::swap(q,fresh);
                    for(auto* i=&q+1;i!=opt+3;++i)std::swap(*i,fresh);
                    return;
                }
            }
        };
        if(r-l<=24||mode>=2)for(int g=l;g<=r;++g)check(g);
        else{check(r);for(int j=0;j<8;++j)check(l+rng.draw(r-l));}
        for(auto o:opt)if(o.delta<0){
            ++m.offers;
            Relay x=best;
            if(o.p!=r)std::rotate(x.a+l,x.a+o.p+1,x.a+r+1);
            if(o.rev)std::reverse(x.a+l,x.a+r+1);
            if(!repair::legal(x)){++m.invalid;continue;}
            int base=best.cost();
            assert(x.cost()==base+o.delta);
            int z=1,rs=0;
            for(int i=1;i<=x.n;++i){
                const auto& e=x.a[i];
                if(e.id<C/2)path.a[z++]=e.card;
                else if(i>=l&&i<=r)++rs;
            }
            assert(z==C+1); // abstract rotatable segment preserves a noncrossing matching
            repair::rebuild(x,objective(path.a));
            best=x;
            make_mate(best,pair);
            ++m.accepts;m.gain-=o.delta;m.relay_span+=rs!=0;
            relative-=o.delta;
            break;
        }
    }
    assert(repair::legal(best));
    return relative;
}
}

namespace repair_twist {
struct Metrics {int tested=0,repeated=0,shape=0,slot=0,stack=0,other=0,repairs=0,accepted=0,gain=0;};
int collision(const Relay& s,const bool* can,Metrics& stat){
    int board[C],deck[C],n=0,live=C;
    for(int i=0;i<C;++i)board[i]=i;
    auto tag_relay=[&](int card){return can[card]?card:(can[mate[card]]?mate[card]:-2);};
    for(int i=1;i<=s.n;++i){
        auto a=s.a[i];
        int x=a.x,p=a.card;
        if(a.put){
            if(board[x]>=0){++stat.slot;return can[board[x]]?board[x]:tag_relay(p);}
            if(!n||deck[n-1]!=p){++stat.stack;return tag_relay(p);}
            board[x]=deck[--n];
        }else{
            if(board[x]!=p){
                ++stat.slot;
                if(board[x]>=0&&can[board[x]])return board[x];
                return tag_relay(p);
            }
            board[x]=-1;
            if(n&&tag[deck[n-1]]==tag[p])--n,live-=2;
            else deck[n++]=p;
        }
    }
    if(!n&&!live)return -1;
    ++stat.other;
    return n?tag_relay(deck[n-1]):-2;
}
bool stabilize(const Relay& damaged,Relay& result,int norm,Metrics& meter,int* removed,int& n){
    int early[C]{},drop[C]{},ended[C]{};
    bool can[C]{},bad[C]{};
    for(int i=1;i<=damaged.n;++i){
        auto a=damaged.a[i];
        if(a.put)drop[a.card]=i,can[a.card]=true;
        else if(a.id>=C/2)early[a.card]=i;
        else ended[a.card]=i;
    }
    auto drop_pair=[&](int p){
        if(n==4||p<0||bad[p])return false;
        removed[n++]=p;bad[p]=true;can[p]=false;return true;
    };
    for(int p=0;p<C;++p)if(can[p]&&!(early[p]<drop[p]&&drop[p]<ended[p])){
        ++meter.shape;
        if(!drop_pair(p))return false;
    }
    for(int trial=0;trial<5;++trial){
        result=damaged;int j=1;
        for(int i=1;i<=damaged.n;++i){
            auto a=damaged.a[i];
            if(bad[a.card]){
                if(a.id>=C/2)continue;
                a.x=a.card;
            }
            result.a[j++]=a;
        }
        result.a[j]={E,-1,false,-1};result.n=j-1;
        int p=collision(result,can,meter);
        if(p==-1){repair::rebuild(result,norm);return true;}
        if(!drop_pair(p))return false;
    }
    return false;
}
int optimize(Relay& best,Path& path,int due,Rng& rng,Metrics& meter,int fixed=0){
    int matching[CAP],loops=0;
    rotate_tape::make_mate(best,matching);
    uint64_t memo[8192]{};
    int old=best.cost();
    while(fixed?loops<fixed:micros()<due){
        ++loops;
        const auto* a=best.a;
        int l=1+rng.draw(best.n),r=matching[l];
        if(l>r)swap2(l,r);
        if(r-l<3)continue;
        if((rng.get()&3)==0){
            int hop=1+rng.draw(3);
            while(hop--&&r<best.n&&matching[r+1]>r+1)r=matching[r+1];
        }
        int pick=r,delta=INF;bool back=false;
        for(int g=l;g<=r;++g){
            const int s=g==r?l:g+1;
            for(bool rev:{false,true}){
                if(g==r&&!rev)continue;
                int dlt=d(a[l].x,a[r].x)-d(a[g].x,a[s].x)
                    +d(a[l-1].x,a[rev?g:s].x)+d(a[rev?s:g].x,a[r+1].x)
                    -d(a[l-1].x,a[l].x)-d(a[r].x,a[r+1].x);
                if(dlt<delta){pick=g;delta=dlt;back=rev;}
            }
        }
        if(delta>0)continue;
        uint64_t key=((uint64_t(l)*CAP+r)*CAP+pick)*2+back;
        uint64_t z=key*0x9e3779b97f4a7c15ULL;
        int hash=z>>51;
        if(memo[hash]==key){++meter.repeated;continue;}
        memo[hash]=key;++meter.tested;
        Relay raw=best;
        if(pick!=r)std::rotate(raw.a+l,raw.a+pick+1,raw.a+r+1);
        if(back)std::reverse(raw.a+l,raw.a+r+1);
        assert(raw.cost()==best.cost()+delta);
        Path p=path;int q=1;
        for(int i=1;i<=raw.n;++i)if(raw.a[i].id<C/2)p.a[q++]=raw.a[i].card;
        assert(q==C+1);
        Relay fix;int removed[4],n=0,base=objective(p.a);
        if(!stabilize(raw,fix,base,meter,removed,n))continue;
        ++meter.repairs;
        for(int version=0;version<2;++version){
            Relay test=fix;
            for(int i=0;i<n;++i) {
                const int u=removed[version?n-i-1:i];
                timed::Opt got;
                if(timed::choose(test,u,&got,1,0)&&got.ch.saving>0)
                    test.add(u,got.ch,true);
            }
            if(test.cost()>=best.cost()||!repair::legal(test))continue;
            meter.gain+=best.cost()-test.cost();
            ++meter.accepted;best=test;path=p;
            rotate_tape::make_mate(best,matching);
            std::fill_n(memo,8192,0);
        }
    }
    assert(repair::legal(best));
    return old-best.cost();
}
}

#ifndef DIFFERENTIAL
int main(int argc,char** argv){
    epoch=Clock::now();std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
#ifndef REPAIR_BUDGET
#define REPAIR_BUDGET 1720
#endif
#ifndef REPAIR_MODE
#define REPAIR_MODE 3
#endif
#ifndef REPAIR_RESERVE
#define REPAIR_RESERVE 55
#endif
    int stage=11,deadline=REPAIR_BUDGET*1000,fixed=0;
    int mode=REPAIR_MODE,reserve=REPAIR_RESERVE;
    uint32_t seed=617231;
#ifdef STUDY
    if(argc>1)stage=std::atoi(argv[1]);
    if(argc>2)deadline=std::atoi(argv[2])*1000;
    if(argc>3)fixed=std::atoi(argv[3]);
    if(argc>4)seed=std::strtoul(argv[4],nullptr,10);
    if(argc>5)mode=std::atoi(argv[5]);
    if(argc>6)reserve=std::atoi(argv[6]);
#endif
    int end=deadline;
    if(mode)deadline-=reserve*1000;
    if(!read_input())return 0;
    Path p;p.init();
    warm(p,false,19891765,deadline);warm(p,true,66518751,deadline);
    int prefix=objective(p.a),prefix_us=micros();auto prefix_hash=p.hash();
    Walk walk;walk.rnd.x=seed;walk.start(p);
    if(stage==1){
        Rng rng{seed};
        while(micros()<deadline)warm(p,true,rng.get(),deadline);
    }else if(stage>=2){
        walk.search(stage,deadline-(stage>=10?65000:12000),fixed);p=walk.best;
    }
    Relay relay;relay.reset(p);int path=relay.cost(),t0=micros();
    if(stage>=4)relay.polish(stage>=8?7:stage,deadline);
    int base_path=path,base_cost=relay.cost(),samples=0;
    if(stage>=10){
        // Rerank several distinct near-best words by actual movement after X.
        auto try_word=[&](const Path& candidate,int mode,uint32_t random_order){
            Relay t;t.reset(candidate);
            int old=t.cost();
            t.polish(mode,deadline,random_order);
            ++samples;
            if(t.cost()<relay.cost()){p=candidate;path=old;relay=t;}
        };
        for(int j=walk.nshots-1;j>=0&&micros()<deadline;--j){
            if(objective(walk.snapshot[j].a)>base_path+26)continue;
            try_word(walk.snapshot[j],7,0);
        }
        if(stage>=11){
            Rng order{seed};
            for(int k=0;k<24&&micros()<deadline;++k)
                try_word(p,11,k==0?0:order.get());
        }
    }
    assert(path==objective(p.a)&&path-relay.saved==relay.cost());
    station::Measure metrics;
    greedy::Meta global;
    carry::Stats convoy;
    rotate_tape::Stats rotated;
    repair_twist::Metrics rescue;
    int prior_repair=relay.cost();
    if(mode){
        Rng after{seed^2153617011u};
        int start=micros();
        if(mode>=12){
            repair_twist::optimize(relay,p,end,after,rescue);
            path=objective(p.a);
        }else if(mode>=9){
            rotate_tape::optimize(relay,p,end,after,rotated,mode-8);
            path=objective(p.a);
        }else if(mode>=7){
            if(mode==8)greedy::maximize(relay,p,start+(end-start)/2,after,global);
            carry::optimize(relay,path,end,after,convoy);
        }else if(mode>=5){
            const int cut=mode==6?end:std::min(end,start+(end-start)/2);
            greedy::maximize(relay,p,cut,after,global);
            if(mode==5&&micros()<end)repair::evaluate(relay,path,end,after,metrics,3);
        }else if(mode==4){
            repair::evaluate(relay,path,end,after,metrics,2);
            timed::optimize(relay,path,end,after,metrics);
        }else repair::evaluate(relay,path,end,after,metrics,mode);
        metrics.spent=micros()-start;
    }
    int stop=micros();relay.emit();std::cout.flush();
    std::cerr<<"Moves = "<<relay.cost()<<'\n';
#ifdef STUDY
    std::cerr<<"prefix="<<prefix<<" prefix_hash="<<prefix_hash<<" prefix_us="<<prefix_us
      <<" warm="<<warm_steps<<" path="<<path<<" path_hash="<<p.hash()
      <<" steps="<<walk.it<<" pivots="<<walk.accepts[0]<<" flips="<<walk.accepts[1]
      <<" blocks="<<walk.accepts[2]<<" spines="<<walk.accepts[3]
      <<" exchanges="<<walk.accepts[4]<<" transfers="<<relay.count<<" nested="<<relay.distant<<" nested_saved="<<relay.distant_saved
      <<" samples="<<samples<<" base_path="<<base_path<<" base_cost="<<base_cost
      <<" twists="<<walk.accepts[5]<<" before_repair="<<prior_repair<<" station_gain="<<metrics.gain
      <<" station_pairs="<<metrics.test<<" joint_accepts="<<metrics.pair<<" solo_accepts="<<metrics.single
      <<" repair_proposal="<<metrics.repair_test<<" repair_legal="<<metrics.repair_legal<<" repair_accept="<<metrics.repair_accept
      <<" rescue_trials="<<rescue.tested<<" rescue_accept="<<rescue.accepted<<" rescue_gain="<<rescue.gain
      <<" rescue_shape="<<rescue.shape<<" rescue_slot="<<rescue.slot<<" rescue_stack="<<rescue.stack<<" rescued="<<rescue.repairs
      <<" tape_gain="<<rotated.gain<<" tape_tries="<<rotated.offers<<" tape_invalid="<<rotated.invalid
      <<" tape_accept="<<rotated.accepts<<" tape_relay="<<rotated.relay_span<<" carry_tests="<<convoy.tested<<" carry_accepted="<<convoy.accepted<<" carry_gain="<<convoy.change<<" transforms="<<convoy.transforms
      <<" max_gain="<<global.gain<<" global_tries="<<global.tries<<" global_count="<<global.count<<" global_uses="<<global.applied<<" global_best="<<global.score
      <<" beam_evals="<<metrics.opt<<" repair_two="<<metrics.repair_two<<" repair_gain="<<metrics.repair_gain<<" repair_us="<<metrics.spent
      <<" reused="<<relay.reuses<<" neutral="<<relay.neutral<<" relay_us="<<stop-t0<<" eval="<<relay.examined<<'\n';
#endif
    return 0;
}
#endif
