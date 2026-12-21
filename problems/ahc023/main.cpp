#pragma GCC optimize("O3")
#define FI inline __attribute__((always_inline))
#include <memory>
#include <ctime>
#define DETOUR 30
#define WIDTH 4
#define QUICK 14
#define BRIDGE 100
#define CHARGE 1
#define EXPLORE 70
#define STYLE 2
#define TRADE 0
#define GROW 0
#define SAMPLES 0
#define FAST 1
#define GATE 0
#define HEAT 65
#define CELL 90
#define SEASON 7
#define WARM 85
#include <bits/stdc++.h>
// AHC023. Connected phases, cross-field inventory and path substitutions.
// Original calendar solver and verification logic from tokotoko7777/ahc-workspace.
// Source: https://github.com/tokotoko7777/ahc-workspace
// Exact weighted monotone matching. Plant window lower bounds P are
// represented by slots[P]; a job at S can use one compatible P<=S.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#if defined(__SSE2__) && !defined(AHC23_FORCE_SCALAR_STOCK)
#include <emmintrin.h>
#endif
namespace monotone_stock {
template<int Q> struct Scan {
    std::int16_t prefix[Q]{};
    int full=0;
    bool small=true;
    // stock[1..d-1] are nonnegative. Weighted total <= INT_MAX.
    void load(int d,const int* stock) {
        assert(1<=d&&d<Q);
        int seen=0;
        full=0;
        for(int p=1;p<d;++p){
            const int n=stock[p]; assert(n>=0);
            seen+=n;
            full+=n*(d-p+1);
            prefix[p]=static_cast<std::int16_t>(std::min(32767,seen));
        }
        small=seen<=32767;
    }
    // capacity_bound is any verified upper bound on sum(slots[1..d-1]).
    // For calendar rows it is the total number of plantable fields.
    int value(int d,const int* stock,const std::uint16_t* slots,int capacity_bound)const {
        assert(1<=d&&d<Q&&capacity_bound>=0);
#if defined(__SSE2__) && !defined(AHC23_FORCE_SCALAR_STOCK)
        if(small&&capacity_bound<=32767&&d>8){
            const __m128i ones=_mm_set1_epi16(1);
            __m128i parts=_mm_setzero_si128();
            int carry=0,largest=0,i=1;
            for(;i+7<d;i+=8){
                __m128i b=_mm_loadu_si128(reinterpret_cast<const __m128i*>(slots+i));
                b=_mm_add_epi16(b,_mm_slli_si128(b,2));
                b=_mm_add_epi16(b,_mm_slli_si128(b,4));
                b=_mm_add_epi16(b,_mm_slli_si128(b,8));
                b=_mm_add_epi16(b,_mm_set1_epi16(static_cast<std::int16_t>(carry)));
                carry=_mm_extract_epi16(b,7);
                const __m128i a=_mm_loadu_si128(reinterpret_cast<const __m128i*>(prefix+i));
                __m128i u=_mm_max_epi16(_mm_set1_epi16(static_cast<std::int16_t>(largest)),_mm_sub_epi16(a,b));
                u=_mm_max_epi16(u,_mm_slli_si128(u,2));
                u=_mm_max_epi16(u,_mm_slli_si128(u,4));
                u=_mm_max_epi16(u,_mm_slli_si128(u,8));
                largest=_mm_extract_epi16(u,7);
                parts=_mm_add_epi32(parts,_mm_madd_epi16(u,ones));
            }
            parts=_mm_add_epi32(parts,_mm_srli_si128(parts,8));
            parts=_mm_add_epi32(parts,_mm_srli_si128(parts,4));
            int lost=_mm_cvtsi128_si32(parts);
            for(;i<d;++i){
                carry+=slots[i]; largest=(largest>prefix[i]-carry?largest:prefix[i]-carry); lost+=largest;
            }
            return full-lost-largest;
        }
#endif
        int avail=0,ans=0;
        for(int p=1;p<d;++p){
            avail+=slots[p];
            int used=std::min(avail,stock[p]);
            avail-=used; ans+=used*(d-p+1);
        }
        return ans;
    }
};
} // namespace monotone_stock


#ifdef FIXED_WORK
static int rent=0,fade=100,detour=0,width=2,quick=0,bridge=0,charge=1,explore=0,style=0,trade=0,grow=0,samples=32,fast=1,gate=0,heat=80,cell=30,season=7,warm=10000,work=120000,debugMode=0;
#else
static constexpr int rent=260,fade=100,detour=DETOUR,width=WIDTH,quick=QUICK,bridge=BRIDGE,charge=CHARGE,explore=EXPLORE,style=STYLE,trade=TRADE,grow=GROW,samples=SAMPLES,fast=FAST,gate=GATE,heat=HEAT,cell=CELL,season=SEASON,debugMode=0;
#endif

namespace season23 {
using namespace std;
using Clock=chrono::steady_clock;
using Mask=unsigned __int128;
constexpr int V=400,T=100,Q=T+2,MODE=5;
FI static Mask bit(int p){return Mask(1)<<p;}
FI static int low(Mask z){
    assert(z);const uint64_t a=z;
    return a?__builtin_ctzll(a):64+__builtin_ctzll(uint64_t(z>>64));
}
FI static int high(Mask z){
    assert(z);const uint64_t a=z>>64;
    return a?127-__builtin_clzll(a):63-__builtin_clzll(uint64_t(z));
}
struct Xor {
    uint64_t x=0x6be8f917f4ac19bfULL;
    FI uint64_t draw(){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
    FI int take(int n){assert(n>0);return draw()%unsigned(n);}
    FI double unit(){return (draw()>>11)*0x1p-53;}
};
struct Crop{int s,d;};
struct Task{int id,v,p;};
struct Grid{
    int t,h,w,n,r;
    array<vector<int>,V> adj;
    vector<Crop> crops;
    bool read(){
        int row;if(!(cin>>t>>h>>w>>row))return false;
        n=h*w;r=row*w;
        if(min(h,w)<1||n>V||t>T||t<1||row<0||row>=h)return false;
        auto add=[&](int u,int v){adj[u].push_back(v);adj[v].push_back(u);};
        for(int y=0;y<h-1;++y){
            string s;cin>>s;if(int(s.size())!=w)return false;
            for(int x=0;x<w;++x)if(s[x]=='0')add(y*w+x,(y+1)*w+x);
        }
        for(int y=0;y<h;++y)if(w>=2){
            string s;cin>>s;if(int(s.size())!=w-1)return false;
            for(int x=0;x<w-1;++x)if(s[x]=='0')add(y*w+x,y*w+x+1);
        }
        int k;cin>>k;crops.resize(k);
        for(auto& c:crops){cin>>c.s>>c.d;if(c.s<1||c.s>=c.d||c.d>t)return false;}
        return true;
    }
};
struct Tree{
    int parent[V]{};
    vector<int> order;
};
static Tree makeTree(const Grid& g,int mode){
    array<int,V> ds;ds.fill(1<<20);
    Tree tr;fill_n(tr.parent,V,-1);
    if(mode==0){
        tr.order={g.r};ds[g.r]=0;
        for(int i=0;i<int(tr.order.size());++i){
            int u=tr.order[i];
            for(int v:g.adj[u])if(ds[v]==1<<20)ds[v]=ds[u]+1,tr.order.push_back(v);
        }
        for(int i=1;i<int(tr.order.size());){
            int j=i+1,d=ds[tr.order[i]];
            while(j<int(tr.order.size())&&ds[tr.order[j]]==d)++j;
            int left=j-i;
            while(left){
                int best=-1,gain=0;
                for(int k=i;k<j;++k){
                    int v=tr.order[k];if(tr.parent[v]>=0)continue;
                    for(int u:g.adj[v])if(ds[u]+1==d){
                        int cnt=0;
                        for(int x:g.adj[u])cnt+=ds[x]==d&&tr.parent[x]<0;
                        if(cnt>gain)best=u,gain=cnt;
                    }
                }
                assert(best>=0);
                for(int v:g.adj[best])if(ds[v]==d&&tr.parent[v]<0)tr.parent[v]=best,--left;
            }
            i=j;
        }
    }else{
        using P=pair<int,int>;
        priority_queue<P,vector<P>,greater<P>> q;
        q.emplace(ds[g.r]=0,g.r);
        while(!q.empty()){
            auto [d,u]=q.top();q.pop();
            if(d!=ds[u])continue;
            tr.order.push_back(u);
            for(int v:g.adj[u]){
                uint64_t key=min(u,v)*0xdec1483e423f376bULL+max(u,v)*0x358677da6310f327ULL+mode*0xfa15637129f463bdULL;
                key=(key^(key>>29))*0x9e3779b97f4a7c15ULL;
                int weight=(mode<=2?11:7)+int(key>>60)%11;
                int nd=d+weight;
                if(nd<ds[v]){ds[v]=nd;tr.parent[v]=u;q.emplace(nd,v);}
            }
        }
    }
    assert(int(tr.order.size())==g.n);
    return tr;
}
struct Request{Mask own[V]{};uint8_t route[Q]{};};
struct Edit{int v,d,old;};
struct State{
    const Grid& g;
    Tree tree[MODE];
    Mask access[V]{};
    uint16_t cover[Q][V]{};
    uint8_t terms[Q][V]{};
    int stock[Q][Q]{},value[Q]{};
    uint16_t slot[Q][Q]{};
    monotone_stock::Scan<Q> prefix[Q];
    int touched[Q]{},nt=0;
    bool dirty[Q]{};
    Request curr;
    int score=0;
    long long cellChanges=0,evalDates=0,dpTried=0,dpKept=0,dpNet=0;
    explicit State(const Grid& gg):g(gg) {
        for(int mode=0;mode<MODE;++mode)tree[mode]=makeTree(g,mode);
        for(auto [s,d]:g.crops)++stock[d][s];
        for(int d=1;d<=g.t;++d)prefix[d].load(d,stock[d]);
        for(int i=0;i<g.n;++i){
            access[i]=bit(1)|bit(g.t+1);
            if(i!=g.r)addSlot(1,g.t+1,1);
        }
        refresh();
    }
    FI void addSlot(int p,int q,int delta){
        if(p>=q-1)return; // Need P <= S < D=q-1.
        int d=q-1;
        const int x=int(slot[d][p])+delta;
        assert(0<=x&&x<=g.n-1);
        slot[d][p]=x;
        if(!dirty[d])dirty[d]=true,touched[nt++]=d;
    }
    FI void mark(int v,int d,bool on){
        if(v==g.r)return;
        Mask old=access[v],b=bit(d);
        assert(bool(old&b)!=on);
        int l=high(old&(b-1)),r=low(old&~(b|(b-1)));
        if(on){
            addSlot(l,r,-1);addSlot(l,d,1);addSlot(d,r,1);
            access[v]|=b;
        }else{
            addSlot(l,d,-1);addSlot(d,r,-1);addSlot(l,r,1);
            access[v]^=b;
        }
        ++cellChanges;
    }
    int endingValue(int d)const{
        return prefix[d].value(d,stock[d],slot[d],g.n-1);
    }
    int refresh(){
        const int before=score;
        evalDates+=nt;
        for(int i=0;i<nt;++i){
            int d=touched[i];dirty[d]=false;
            int v=endingValue(d);score+=v-value[d];value[d]=v;
        }
        nt=0;return score-before;
    }
    FI void setTerm(int v,int d,bool on,vector<Edit>* edit){
        assert(d>=2&&d<=g.t&&v!=g.r);
        const bool old=terms[d][v];if(old==on)return;
        if(edit)edit->push_back({v,d,old});
        terms[d][v]=on;
        curr.own[v]^=bit(d);
        const auto& tr=tree[curr.route[d]];
        if(on){
            for(int u=v;u>=0;u=tr.parent[u])if(cover[d][u]++==0)mark(u,d,true);
        }else{
            for(int u=v;u>=0;u=tr.parent[u]){assert(cover[d][u]>0);if(--cover[d][u]==0)mark(u,d,false);}
        }
    }
    void setRoute(int d,int m,vector<Edit>* edit){
        assert(d>=2&&d<=g.t&&0<=m&&m<MODE);
        if(m==curr.route[d])return;
        if(edit)edit->push_back({-1,d,curr.route[d]});
        curr.route[d]=m;
        const auto& tr=tree[m];
        uint16_t temp[V]{};
        for(int v=0;v<g.n;++v)temp[v]=terms[d][v];
        const auto* ord=tr.order.data();for(int i=g.n-1;i>=0;--i){
            const int v=ord[i];
            if(v!=g.r)temp[tr.parent[v]]+=temp[v];
            bool o=cover[d][v]>0,b=temp[v]>0;
            if(o!=b)mark(v,d,b);
        }
        __builtin_memcpy(cover[d],temp,sizeof(temp));
    }
    void rollback(const vector<Edit>& ed,int old){
        for(auto it=ed.rbegin();it!=ed.rend();++it){
            auto [v,d,x]=*it;
            if(v<0)setRoute(d,x,nullptr);else setTerm(v,d,x,nullptr);
        }
        refresh();assert(score==old);
    }
    void load(const Request& req){
        for(int v=0;v<g.n;++v){
            for(Mask x=curr.own[v]^req.own[v];x;x&=x-1){
                const int d=low(x);
                setTerm(v,d, bool(req.own[v]&bit(d)),nullptr);
            }
        }
        for(int d=2;d<=g.t;++d)setRoute(d,req.route[d],nullptr);
        refresh();
    }
    // Replace all manually requested phases of one cell by the exact best
    // schedule conditional on not opening any new ancestor route. Removal of
    // the old calendar may itself change ancestor masks; use that resulting
    // base for exact DP, compare actual global score and revert if not better.
    int repackCell(int v,vector<Edit>& moves,bool shadow){
        const int orig=score;
        ++dpTried;
        for(Mask z=curr.own[v];z;z&=z-1)setTerm(v,low(z),false,&moves);
        const Mask forced=access[v];
        auto shell=[&](int change){
            int p=1;
            for(Mask z=forced&~bit(1);z;z&=z-1){
                int q=low(z);addSlot(p,q,change);p=q;
            }
        };
        shell(-1);
        refresh();
        const int outside=score;
        int val[Q]{},pr[Q];
        fill_n(val,Q,-100000000); fill_n(pr,Q,-1);
        val[1]=0;
        int lower=1;
        int bestGain=0;
        for(int q=2;q<=g.t+1;++q){
            const bool fixed=bool(forced&bit(q));
            if(!fixed){
                const int u=tree[curr.route[q]].parent[v];
                assert(u>=0);
                if(u!=g.r&&!cover[q][u])continue;
            }
            const int d=q-1;
            int avail=0,bonus[Q]{};
            for(int p=1;p<d;++p){
                avail+=slot[d][p];
                const int take=avail<stock[d][p]?avail:stock[d][p];
                avail-=take;
                if(take<stock[d][p])bonus[p]=d-p+1;
            }
            // One extra slot at P has exactly one first unmatched compatible
            // crop in this row. After that job is consumed, the slot count
            // returns to its baseline, so no later job changes.
            for(int p=d-1;p>=1;--p)if(!bonus[p])bonus[p]=bonus[p+1];
            const int pen=fixed?0:1;
            for(int p=lower;p<q;++p)if(val[p]>-100000000){
                const int raw=val[p]+bonus[p]*(Q+1)-pen;
                if(raw>val[q]){
                    val[q]=raw;pr[q]=p;
                }
            }
            // val may have a small negative tie penalty when no planting
            // fits; a mandatory edge can always choose no optional date.
            assert(pr[q]>=0 || !fixed);
            if(fixed)lower=q;
        }
        shell(+1);
        refresh();
        assert(pr[g.t+1]>=0);
        for(int q=g.t+1;q!=1;q=pr[q]){
            assert(pr[q]>=1);
            if(!(forced&bit(q)))setTerm(v,q,true,&moves);
        }
        refresh();
        bestGain=(val[g.t+1]+Q)/(Q+1);
        assert(score==outside+bestGain);
        const int diff=score-orig;
        if(diff<=0||shadow){
            rollback(moves,orig);moves.clear();return 0;
        }
        ++dpKept;dpNet+=diff;
        return diff;
    }
    // Full audit of count, opened path union and global score; independent
    // of the incremental addSlot/mark and truncated empty windows.
    void audit()const{
        assert(nt==0);
        int counts[Q][Q]{};
        array<Mask,V> masks;
        fill(masks.begin(),masks.end(),bit(1)|bit(g.t+1));
        for(int d=2;d<=g.t;++d){
            array<int,V> plain{};
            for(int v=0;v<g.n;++v){
                bool exists=bool(curr.own[v]&bit(d));
                assert(exists==terms[d][v]);
                if(exists)for(int u=v;u>=0;u=tree[curr.route[d]].parent[u])++plain[u];
            }
            for(int v=0;v<g.n;++v){
                assert(plain[v]==cover[d][v]);
                if(plain[v]>0&&v!=g.r)masks[v]|=bit(d);
            }
        }
        for(int v=0;v<g.n;++v){
            assert(masks[v]==access[v]);
            if(v==g.r)continue;
            int last=1;
            for(int d=2;d<=g.t+1;++d)if(masks[v]&bit(d)){
                if(d-last>=2)++counts[d-1][last];
                last=d;
            }
        }
        int s=0;
        for(int d=1;d<=g.t;++d){
            for(int p=1;p<=g.t;++p)assert(counts[d][p]==slot[d][p]);
            s+=endingValue(d);
        }
        assert(s==score);
    }
    vector<Task> output()const{
        array<vector<pair<int,int>>,Q> demand;
        array<vector<pair<int,int>>,Q> inventory;
        for(int v=0;v<g.n;++v)if(v!=g.r){
            int p=1;
            for(Mask x=access[v]&~bit(1);x;x&=x-1){
                int q=low(x);
                if(q-p>=2)demand[q-1].emplace_back(p,v);
                p=q;
            }
        }
        for(int i=0;i<int(g.crops.size());++i)
            inventory[g.crops[i].d].emplace_back(g.crops[i].s,i);
        vector<Task> out;
        int exact=0;
        for(int d=2;d<=g.t;++d){
            auto &a=demand[d],&b=inventory[d];
            sort(a.begin(),a.end());sort(b.begin(),b.end());
            int i=0;
            for(auto [s,id]:b){
                if(i>=int(a.size()))break;
                if(a[i].first>s)continue;
                auto [p,v]=a[i++];out.push_back({id,v,p});exact+=d-s+1;
            }
        }
        assert(exact==score);
        return out;
    }
};
struct Search {
    State s;
    Xor rng;
    vector<int> leaves,nodes;
    array<vector<int>,V> children,sub;
    int n,t;
    explicit Search(const Grid& g):s(g),n(g.n),t(g.t){
        const auto& tr=s.tree[0];
        for(int v:tr.order)if(v!=g.r)children[tr.parent[v]].push_back(v);
        auto walk=[&](auto&& self,int u)->void{
            if(u!=g.r)nodes.push_back(u);
            if(children[u].empty()&&u!=g.r)leaves.push_back(u);
            sub[u].push_back(u);
            for(int v:children[u]){
                self(self,v);
                sub[u].insert(sub[u].end(),sub[v].begin(),sub[v].end());
            }
        };
        walk(walk,g.r);
    }
    Request calendar(int period,int bias,bool dispersal=false){
        Request v;
        for(int i=0;i<int(leaves.size());++i){
            const int u=leaves[i];
            const int off=(dispersal?rng.take(period):((i*period)/int(leaves.size())+bias)%period);
            for(int d=2+off;d<=t;d+=period)v.own[u]|=bit(d);
        }
        return v;
    }
    int randomOwned(int u){
        Mask z=s.curr.own[u];
        int cnt=popcount(uint64_t(z))+popcount(uint64_t(z>>64));
        if(!cnt)return -1;
        for(int k=rng.take(cnt);k--;z&=z-1){}
        return low(z);
    }
    void propose(int mode,vector<Edit>& edits){
        const int v=(rng.take(7)==0?nodes[rng.take(nodes.size())]:leaves[rng.take(leaves.size())]);
        int action=rng.take(100),x=randomOwned(v);
        if(((mode==3||mode==4)&&action<6)||((mode==7||mode==8)&&action>=94)){
            s.repackCell(v,edits,mode==4||mode==8);
            return;
        }
        if((mode==2||mode==7||mode==8)&&action<17){
            int d=2+rng.take(t-1);s.setRoute(d,rng.take(MODE),&edits);
            return;
        }
        if(mode>=1&&action>=17&&action<40){
            int a=v;
            for(int steps=1+rng.take(4);steps--&&s.tree[0].parent[a]!=s.g.r;)
                a=s.tree[0].parent[a];
            if(sub[a].size()>80)a=v;
            if(x<0)x=2+rng.take(t-1);
            const int shift=(rng.take(2)?-1:1)*(1+rng.take(4));
            const int lo=max(2,x-rng.take(3)),hi=min(t,x+rng.take(3));
            for(int u:sub[a]){
                Mask z=s.curr.own[u];
                for(int d=lo;d<=hi;++d)if(z&bit(d)){
                    int e=d+shift;
                    if(e<2||e>t||(z&bit(e)))continue;
                    s.setTerm(u,d,false,&edits);s.setTerm(u,e,true,&edits);
                }
            }
            return;
        }
        if(x<0||action>=88){
            int d=2+rng.take(t-1);
            s.setTerm(v,d,true,&edits);
        }else if(action>=80){
            s.setTerm(v,x,false,&edits);
        }else{
            const int delta=(rng.take(2)?-1:1)*(1+rng.take(action<67?4:11));
            int y=x+delta;
            if(y>=2&&y<=t&&!(s.curr.own[v]&bit(y))){
                s.setTerm(v,x,false,&edits);s.setTerm(v,y,true,&edits);
            }
        }
    }
    vector<Task> run(int ms,int mode,bool instrumentation){
        if(nodes.empty()||t<2)return {};
        Clock::time_point start=Clock::now();
        Request best;
        int value=-1,starts=0;
        for(int period:{8,10,12,14,17,20})for(int bias:{0,3}){
            s.load(calendar(period,bias));
            if(s.score>value){value=s.score;best=s.curr;}
            ++starts;
        }
        s.load(best);
        int initial=value,steps=0,trials=0,accepted=0,updates=0,route=0;
        const int fixed=ms<0?-ms:0;
        vector<Edit> edits;edits.reserve(240);
        double progress=0,temp=28;
        const int cap=ms>0?ms:1;
        if(!fixed && ms==0)progress=1;
        for(;progress<1;++steps){
            if((steps&63)==0){
                progress=fixed? double(steps)/fixed :
                  chrono::duration<double,milli>(Clock::now()-start).count()/cap;
                if(progress>=1|| (fixed&&steps>=fixed))break;
                temp=24*pow(0.035,max(0.0,progress));
            }
            if(fixed&&steps>=fixed)break;
            edits.clear();
            int old=s.score;
            propose(mode,edits);
            if(edits.empty())continue;
            ++trials;
            s.refresh();const int delta=s.score-old;
            if(delta>=0||rng.unit()<exp(delta/temp)){
                ++accepted;
                route+=edits[0].v<0;
                if(s.score>value){value=s.score;best=s.curr;++updates;}
            } else s.rollback(edits,old);
            if(instrumentation&&(steps&127)==0)s.audit();
        }
        s.load(best);s.audit();
        assert(s.score==value);
        cerr<<"season mode="<<mode<<" initial="<<initial<<" season_area="<<s.score
            <<" starts="<<starts<<" steps="<<steps<<" trials="<<trials
            <<" accepted="<<accepted<<" best_updates="<<updates<<" route_kept="<<route
            <<" dp_tried="<<s.dpTried<<" dp_kept="<<s.dpKept<<" dp_gain="<<s.dpNet
            <<" changed="<<s.cellChanges<<" date_updates="<<s.evalDates<<" leaves="<<leaves.size()<<"\n";
        return s.output();
    }
};
struct ConnectedPhases{
    const Grid& g;
    struct Change{int v,d;bool on;};
    struct Ports{
        int id[4];int n=0;
        FI const int* begin()const{return id;}
        FI const int* end()const{return id+n;}
        FI int operator[](int i)const{return id[i];}
        FI int size()const{return n;}
        FI bool has(int x)const{
            for(int i=0;i<n;++i)if(id[i]==x)return true;
            return false;
        }
    } nearby[V];
    struct Bits{
        uint64_t w[7]{};
        FI bool operator==(const Bits& a)const{return (w[0]==a.w[0]&&w[1]==a.w[1]&&w[2]==a.w[2]&&w[3]==a.w[3]&&w[4]==a.w[4]&&w[5]==a.w[5]&&w[6]==a.w[6]);}
        FI void reset(){__builtin_memset(w,0,sizeof(w));}
        FI bool operator[](int i)const{return w[i>>6]>>(i&63)&1;}
        FI void set(int i,bool val=true){
            if(val)w[i>>6]|=1ull<<(i&63);else w[i>>6]&=~(1ull<<(i&63));
        }
    };
    struct Record{
        Change changes[4*Q];int n=0;
        FI void reserve(int){}
        FI void clear(){n=0;}
        FI void push_back(Change c){assert(n<4*Q);changes[n++]=c;}
        FI int size()const{return n;}
        FI bool empty()const{return n==0;}
        FI const Change& operator[](int i)const{return changes[i];}
    };
    Mask dates[V]{},best[V]{};


    uint8_t open[Q][V]{};
    int seenScratch[V]{};
    int stamp=0;
    int stock[Q][Q]{},value[Q]{},touch[Q]{},count=0,score=0,optimum=0;
    uint16_t slots[Q][Q]{};
    const monotone_stock::Scan<Q>* const sameStock;
    uint64_t scoreChecks=0;
    bool dirty[Q]{};
    long long deletes=0,smallCert=0,bfs=0,visited=0,rejected=0,patches=0,dpCalls=0,dpWins=0;
    Xor rng;
    Bits activeBits[Q]{};
    unsigned short staticSplit[V]{};
    struct Cache {Bits on{},cut{};unsigned lru=0;};
    Cache phaseCache[Q][2]{};
    Bits recent[Q]{};
    int cutMode=0;
    unsigned epochCut=0;
    long long globalCut=0,cacheHit=0,cacheBuild=0,cacheNodes=0;
    void prepCuts(){
        if(!cutMode)return;
        for(int i=2;i<=g.t;++i)
            for(int v=0;v<g.n;++v)activeBits[i].set(v,open[i][v]);
        // On a four-neighbor grid, encode which neighbor subsets are
        // disconnected even if every real field except v is traversable.
        for(int v=0;v<g.n;++v){
            int grp[V];fill_n(grp,g.n,-1);grp[v]=-2;
            int n=0,port[4]{};
            for(int u:nearby[v]){
                if(grp[u]<0){
                    int q[V],b=0,e=0;q[e++]=u;grp[u]=n++;
                    while(b<e){
                        const int x=q[b++];
                        for(int y:nearby[x])if(grp[y]==-1)grp[y]=grp[u],q[e++]=y;
                    }
                }
            }
            const int l=nearby[v].size();
            for(int i=0;i<l;++i)port[i]=grp[nearby[v][i]];
            for(int bit=1;bit<1<<l;++bit){
                unsigned parts=0;
                for(int i=0;i<l;++i)if(bit>>i&1)parts|=1u<<port[i];
                if(parts&(parts-1))staticSplit[v]|=1u<<bit;
            }
        }
    }
    const Bits* known[Q]{};
    int knownUses=0;
    int cachedCut(int phase,int v){
        static constexpr int NO=-1;
        if(cutMode==1)return NO;
        auto &set=activeBits[phase];
        auto &ways=phaseCache[phase];
        for(auto& a:ways)if(a.lru&&a.on==set){
            ++cacheHit;a.lru=++epochCut;known[phase]=&a.cut;
            return a.cut[v] ? 0 : 1;
        }
        if(recent[phase]!=set){recent[phase]=set;return NO;}
        auto& a=ways[int(ways[0].lru>ways[1].lru)];
        ++cacheBuild;a.lru=++epochCut;a.on=set;a.cut.reset();
        int tin[V]{};int tick=0;
        auto dfs=[&](auto&& self,int u,int p)->int{
            int low=tin[u]=++tick,children=0;
            ++cacheNodes;
            for(int w:nearby[u])if(open[phase][w]&&w!=p){
                if(tin[w])low=min(low,tin[w]);
                else{
                    ++children;
                    const int z=self(self,w,u);
                    if(p>=0&&z>=tin[u])a.cut.set(u);
                    low=min(low,z);
                }
            }
            if(p<0&&children>1)a.cut.set(u);
            return low;
        };
        dfs(dfs,g.r,-1);known[phase]=&a.cut;
        return a.cut[v]?0:1;
    }

    explicit ConnectedPhases(const State& source,int mode=0):g(source.g),sameStock(source.prefix) {
        for(int v=0;v<g.n;++v){
            dates[v]=best[v]=source.access[v];
            for(int u:g.adj[v])nearby[v].id[nearby[v].n++]=u;
        }
        cutMode=mode;
        for(int d=0;d<Q;++d)copy_n(source.stock[d],Q,stock[d]);
        for(int v=0;v<g.n;++v){
            if(v==g.r){
                for(int d=1;d<=g.t+1;++d)open[d][v]=1;
                continue;
            }
            int last=0;
            for(Mask z=dates[v];z;z&=z-1){
                const int d=low(z);open[d][v]=1;
                if(last)slot(last,d,1);
                last=d;
            }
        }
        refresh();optimum=score;assert(score==source.score);prepCuts();
        if(rent)for(int i=0;i<g.n;++i)for(int d=2;d<=g.t;++d)loadAt[i]+=open[d][i];
    }
    FI void slot(int left,int right,int x){
        if(right-left<2)return;
        const int d=right-1;
        const int next=int(slots[d][left])+x;
        assert(0<=next&&next<=g.n-1);
        slots[d][left]=uint16_t(next);
        if(fast)shortage[d]=0;
        if(!dirty[d])dirty[d]=true,touch[count++]=d;
    }
    template<class Int> int row(int d,const Int* sl)const{
        int a=0,score=0;
        for(int p=1;p<d;++p){
            a+=sl[p];
            const int n=min(a,stock[d][p]);a-=n;score+=n*(d-p+1);
        }
        return score;
    }
    int refresh(){
        const int old=score;
        for(int i=0;i<count;++i){
            const int d=touch[i],ans=sameStock[d].value(d,stock[d],slots[d],g.n-1);
#ifdef AHC023_PHASESCAN_AUDIT
            ++scoreChecks;
            assert(ans==row(d,slots[d]));
#endif
            score+=ans-value[d];value[d]=ans;
            dirty[d]=false;
        }
        count=0;return score-old;
    }
    int loadAt[V]{},fee=0,preFee=0;
    double lambda=0;
    FI int chargeStep(int v,bool on)const{return on?2*loadAt[v]+1:1-2*loadAt[v];}
    FI int newFee(int v,Mask z)const{
        if(!rent)return 0;
        int a=__builtin_popcountll(uint64_t(z))+__builtin_popcountll(uint64_t(z>>64))-2;
        return a*a-loadAt[v]*loadAt[v];
    }
    FI void mark(int v,int d,bool on,Record* log=nullptr){
        if(rent){fee+=chargeStep(v,on);loadAt[v]+=on?1:-1;}
        assert(v!=g.r&&d>=2&&d<=g.t&&bool(open[d][v])!=on);
        const Mask z=dates[v],w=bit(d);
        const int p=high(z&(w-1)),q=low(z&~(w|(w-1)));
        if(on){slot(p,q,-1);slot(p,d,1);slot(d,q,1);}
        else {slot(p,d,-1);slot(d,q,-1);slot(p,q,1);}
        dates[v]^=w;open[d][v]=on;
        known[d]=nullptr;if(cutMode)activeBits[d].set(v,on);
        if(log)log->push_back({v,d,on});
    }
    FI bool canAdd(int v,int d)const{
        if(open[d][v])return false;
        for(int w:nearby[v])if(open[d][w])return true;
        return false;
    }
    bool rawRemove(int v,int d){
        if(!open[d][v]||v==g.r)return false;
        ++deletes;
        if(known[d]){++knownUses;return !(*known[d])[v];}
        int nb[4],n=0;
        unsigned occupied=0,i=0;
        for(int u:nearby[v]){
            if(open[d][u]){nb[n++]=u;occupied|=1u<<i;}
            ++i;
        }
        if(cutMode&&(staticSplit[v]>>occupied&1u)){++globalCut;++rejected;return false;}
        assert(n>0&&n<=4);
        if(n==1){++smallCert;return true;}
        // Sufficient short-path witness: some pairs of ports connect around
        // v on the nearby square. If their port graph is connected, avoid BFS.
        unsigned mask[4];
        for(int i=0;i<n;++i)mask[i]=1u<<i;
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j){
            bool yes=false;
            for(int w:nearby[nb[i]])if(w!=v&&open[d][w]){
                const auto& b=nearby[nb[j]];
                if(b.has(w)){yes=true;break;}
            }
            if(yes){mask[i]|=1u<<j; mask[j]|=1u<<i;}
        }
        unsigned local=1;
        for(int k=0;k<n-1;++k)for(int i=0;i<n;++i)if(local>>i&1u)local|=mask[i];
        if(local==(1u<<n)-1){++smallCert;return true;}
        if(cutMode==2){
            const int a=cachedCut(d,v);
            if(a>=0){rejected+=!a;return a;}
        }
        // Only the connectivity between former neighbors of v matters:
        // every path through v can then be rerouted without it.
        ++bfs;
        auto& prep=seenScratch;
        assert(stamp<2000000000);
        ++stamp;
        int q[V],tail=0,left=n-1;
        q[tail++]=nb[0];prep[nb[0]]=prep[v]=stamp;
        for(int at=0;at<tail;++at){
            const int w=q[at];++visited;
            for(int u:nearby[w])if(open[d][u]&&prep[u]!=stamp){
                prep[u]=stamp;
                if(u==nb[1]||(n>2&&u==nb[2])||(n>3&&u==nb[3])){
                    if(!--left)return true;
                }
                q[tail++]=u;
            }
        }
        ++rejected;return false;
    }
    void undo(Record& log,int want){
        for(int i=log.n;i--;)
            mark(log[i].v,log[i].d,!log[i].on);
        refresh();assert(score==want);
        log.clear();
    }
    void isolatedSlots(int v,int change){
        int l=1;
        for(Mask z=dates[v]&~bit(1);z;z&=z-1){
            const int right=low(z);slot(l,right,change);l=right;
        }
    }
    double temperature=8;
    // Row marginals. For prefix inventory minus prefix slot counts h, an extra
    // slot takes the next strict record, a deletion loses the next weak record.
    // Removing an old slot at P inserts its weak record into the set of strict
    // records. This gives all possible replanting starts without mutating the row.
    Mask once[Q]{},shortage[Q]{},tight[Q]{};
    FI void prepRow(int q){if(!shortage[q-1])fillRow(q);}
    void fillRow(int q){
        const int d=q-1;
        if(shortage[d])return;
        Mask a=bit(q),b=a,c=0;
        int s=0,p=1;
#if defined(__SSE2__)
        if((quick&8)&&sameStock[d].small){
            int carry=0,best=0;
            const auto one=_mm_set1_epi16(1);
            auto gather=[](__m128i u){return _mm_movemask_epi8(_mm_packs_epi16(u,_mm_setzero_si128()));};
            for(;p+7<d;p+=8){
                auto z=_mm_loadu_si128((const __m128i*)(slots[d]+p));
                z=_mm_add_epi16(z,_mm_slli_si128(z,2));
                z=_mm_add_epi16(z,_mm_slli_si128(z,4));
                z=_mm_add_epi16(z,_mm_slli_si128(z,8));
                z=_mm_add_epi16(z,_mm_set1_epi16(carry));carry=_mm_extract_epi16(z,7);
                auto f=_mm_sub_epi16(_mm_loadu_si128((const __m128i*)(sameStock[d].prefix+p)),z);
                auto m=_mm_max_epi16(f,_mm_set1_epi16(best));
                m=_mm_max_epi16(m,_mm_slli_si128(m,2));
                m=_mm_max_epi16(m,_mm_slli_si128(m,4));
                m=_mm_max_epi16(m,_mm_slli_si128(m,8));
                auto jump=_mm_sub_epi16(m,_mm_insert_epi16(_mm_slli_si128(m,2),best,0));
                best=_mm_extract_epi16(m,7);
                a|=Mask(gather(_mm_cmpgt_epi16(jump,_mm_setzero_si128())))<<p;
                b|=Mask(gather(_mm_cmpeq_epi16(f,m)))<<p;
                c|=Mask(gather(_mm_cmpeq_epi16(jump,one)))<<p;
            }
            s=best+carry-(p>1?sameStock[d].prefix[p-1]:0);
        }
#endif
        for(;p<d;++p){
            s+=int(slots[d][p])-stock[d][p];
            if(s<=0){if(s==-1)c|=bit(p);b|=bit(p);if(s<0)a|=bit(p),s=0;}
        }
        shortage[d]=a;tight[d]=b;once[d]=c;
    }
    FI static int after(Mask z,int p){return low(z&(-bit(p)));}
    // Compute the incremental value relative to deleting this cell's old row.
    FI Mask sale(int q,int old,int& loss){
        prepRow(q);Mask z=shortage[q-1];
        if(old&&old+1<q){
            int r=after(tight[q-1],old);loss+=q-r;
            z|=bit(r);
        }
        return z;
    }
    FI Mask allowed(int v)const{
        Mask z=0;
        for(int u:nearby[v]){if(u==g.r)return bit(g.t+2)-2;z|=dates[u];}
        return z;
    }
    int bridgePlan=0,bridgeUsed=0,bridgeTries=0,bridgeScore=0;
    void fastCell(int v,Record& log){
        ++dpCalls;
        const Mask ends=bit(1)|bit(g.t+1);
        const Mask own=dates[v];Mask options=(allowed(v)|own)&~bit(1);
        Mask forced=ends;
        for(Mask z=own&~ends;z;z&=z-1){
            int q=low(z);
            bool cut=known[q]?(*known[q])[v]:!canRemove(v,q);
            if(cut)forced|=bit(q);
        }
        int val[Q],pred[Q],old=1,loss=0;
        Mask need=forced;
        // Reserve a gate's marginal crop before pricing the neighboring target.
        const Mask direct=options|bit(1);
        int portal[Q],bonus[Q];
        Mask reserved[Q];
        const bool useBridge=bridge&&rng.take(100)<bridge;
        if(useBridge) {
            ++bridgePlan;
            for(int u:nearby[v])if(u!=g.r){
                Mask reach=allowed(u)&~direct;
                for(Mask z=reach;z;z&=z-1){
                    int q=low(z);
                    int worth=insertion(u,q);
                    if((options&bit(q))&&worth<=bonus[q])continue;
                    int p=high(dates[u]&(bit(q)-1));
                    int sold=after(shortage[q-1],p);
                    reserved[q]=bit(sold)&once[q-1];
                    bonus[q]=worth;portal[q]=u;
                    options|=bit(q);
                }
            }
        }
        bool perturb=explore>0&&rng.take(100)<explore;
        if(perturb&&style<=3){
            bool close=style==1?rng.take(2):style==2;
            Mask subset=close?own&~forced:options&~own;
            if(subset){
                int q=randomDay(subset);
                if(close){sale(q,high(own&(bit(q)-1)),loss);options^=bit(q);}
                else need|=bit(q);
            }else perturb=false;
        }
        const int randScale=(perturb&&style>=4)?int(Q*temperature*.42):0;
        int cur=1;
        val[1]=0;
        Mask front=bit(1);
        for(Mask z=options;z;z&=z-1){
            int q=low(z);bool has=own&bit(q),keep=need&bit(q);
            if(style==1||style==2){
                if(has)old=high(own&(bit(q)-1));
            }
            Mask st=sale(q,has?old:0,loss);
            if(has)old=q;
            const bool distant=useBridge&&!(direct&bit(q));
            if(distant&&charge)st&=~reserved[q];
            int vmax=-100000,pr=-1;
            for(Mask a=front;a;a&=a-1){
                int p=low(a),first=after(st,p);
                int sc=val[p]+(q-first)*Q;
                if(sc>vmax)vmax=sc,pr=p;
            }
            int noise=randScale&&!keep?int(rng.take(7)-3)*randScale:0;
            const int toll=distant&&bonus[q]<0?bonus[q]:0;
            val[q]=vmax-!keep+noise+toll*Q;pred[q]=pr;
            if(keep||val[q]>val[cur]){if(keep)front=0;front|=bit(q);cur=q;}
        }
        const int diff=(val[g.t+1]+Q-1)/Q-loss;
        if(!perturb){assert(diff>=0);if(diff<=0)return;}
        Mask want=bit(1);
        for(int q=g.t+1;q!=1;q=pred[q])want|=bit(q);
        const int initial=score;
        Mask hopped=want&~direct;
        if(!hopped&&!randScale&&(quick&2)&&!consent(diff,newFee(v,want)))return;
        if(hopped){++bridgeTries;for(Mask z=hopped;z;z&=z-1){int q=low(z);mark(portal[q],q,true,&log);++bridgeUsed;}}
        for(Mask z=own^want;z;z&=z-1){int q=low(z);mark(v,q,!!(want&bit(q)),&log);}
        refresh();if(!randScale&&!hopped)assert(score==initial+diff);dpWins+=score>initial;if(hopped)bridgeScore+=max(0,score-initial);
    }

    long long gate_test=0,gate_changed=0,gate_up=0,gate_mass=0,gate_trial=0,gate_keep=0,gate_delta=0,gate_swap=0;
    FI int randomDay(Mask z){
        if(!z)return -1;
        const int cnt=__builtin_popcountll(uint64_t(z))+__builtin_popcountll(uint64_t(z>>64));
        for(int k=rng.take(cnt);k--;z&=z-1){}
        return low(z);
    }
    // Collect all small components disconnected by closing the internal gate.
    // At most one uncatalogued component may remain. If not identified as the
    // root side explicitly, leave it and every known root vertex intact.
    int detached(int v,int d,int* list,int cap){
        if(v==g.r||!open[d][v])return 0;
        ++stamp;auto& seen=seenScratch;seen[v]=stamp;int count=1;list[0]=v;
        int large=0;
        for(int u:nearby[v])if(open[d][u]&&seen[u]!=stamp){
            int b=count,e=count;list[e++]=u;seen[u]=stamp;bool root=u==g.r;
            while(b<e&&!root&&e<=cap){
                int x=list[b++];
                for(int w:nearby[x])if(open[d][w]&&seen[w]!=stamp){
                    seen[w]=stamp;list[e++]=w;
                    if(w==g.r){root=true;break;}
                }
            }
            if(root||e>cap){
                if(++large>1)return 0;
            }else count=e;
        }
        // If our flood encountered g.r via this side it was retained. If a
        // large side had an unvisited root, no second large side was allowed.
        return large==1?count:0;
    }
    void gateMove(int v,Record& log){
        ++gate_test;Mask ends=bit(1)|bit(g.t+1);
        int d=randomDay(dates[v]&~ends);if(d<0)return;
        int a[48],n=detached(v,d,a,2+rng.take(14));
        if(!n)return;
        int op=rng.take(100);
        int q=-1;
        if(op<44){
            Mask b=allowed(v)&~(dates[v]|ends);
            if(!b)return;
            int l=max(2,d-10),r=min(g.t,d+10);
            q=randomDay(b&(bit(r+1)-bit(l)));
            if(q<0)return;
        }
        ++gate_changed;gate_mass+=n;
        for(int i=0;i<n;++i)mark(a[i],d,false,&log);
        if(q>0){
            for(int i=0;i<n;++i)if(!open[q][a[i]])mark(a[i],q,true,&log);
        }else if(op<85){
            // Transfer the freed harvest to another gate in the same phase.
            int u=-1;
            for(int j=0;j<14;++j){
                int w=rng.take(g.n);
                if(canAdd(w,d)&&seenScratch[w]!=stamp){u=w;break;}
            }
            if(u<0)return;
            ++gate_swap;
            mark(u,d,true,&log);
            for(int i=1;i<n;++i){
                auto &nb=nearby[u];int w=nb[rng.take(nb.size())];
                if(open[d][w])break;
                mark(w,d,true,&log);u=w;
            }
        }
    }

    long long bids=0,offers=0,trades=0,tradeWins=0,tradeGain=0,links=0,bestTerms=0,extenders=0;
    FI int insertion(int v,int q){
        const auto b=bit(q),z=dates[v];
        assert(!(z&b));
        int p=high(z&(b-1)),e=low(z&(-b));
        prepRow(q);prepRow(e);
        int r=after(tight[e-1],p);
        int inc=q-after(shortage[q-1],p);
        if(r<q)inc-=after(shortage[e-1],q)-r;
        return inc;
    }
    FI int deletion(int v,int q){
        const auto b=bit(q),z=dates[v];
        assert(z&b);
        int p=high(z&(b-1)),e=low(z&(-(b+b)));
        prepRow(q);prepRow(e);
        int r=after(shortage[e-1],p);
        int inc=after(tight[q-1],p)-q;
        if(r<q)inc+=after(tight[e-1],q)-r;
        return inc;
    }
    // With other openings fixed, a freed crop and the whole displaced suffix
    // of that harvest row become available to every district on the boundary.
    int reserve(int v,int d,int span,int& inc){
        int u=-1;inc=INT_MIN;
        int t=rng.take(g.n);
        auto visit=[&](int a){
            if(a==v||a==g.r||!canAdd(a,d))return;
            int z=insertion(a,d);++bids;
            if(z>inc)inc=z,u=a;
        };
        if(span>0){
            for(int j=0;j<span;++j){visit(t);t=rng.take(g.n);}
        }else{
            for(int j=t;j<g.n;++j)visit(j);
            for(int j=0;j<t;++j)visit(j);
        }
        return u;
    }
    void exchange(int v,Record& log){
        int d=randomDay(dates[v]&~(bit(1)|bit(g.t+1)));
        if(d<0||!canRemove(v,d))return;
        int prev=score,delta=deletion(v,d);
        ++offers;
        mark(v,d,false,&log);
        int inc;int u=reserve(v,d,samples,inc);
        if(u>=0&&(inc>0||(!inc&&rng.take(2)))){
            mark(u,d,true,&log);delta+=inc;++trades;
        }
        if(debugMode){refresh();assert(score-prev==delta);}
        if(delta>0)++tradeWins,tradeGain+=delta;
    }
    // Grow a passage from an existing gate and immediately assign the
    // best newly reachable branch end before checking both changes together.
    void extend(int v,Record& log){
        int d=randomDay(allowed(v)&~dates[v]);
        if(d<0)return;
        int ideal=0,target=-1;
        int prev=score,net=insertion(v,d);
        mark(v,d,true,&log);
        for(int u:nearby[v])if(!open[d][u]){
            int z=insertion(u,d);
            if(z>ideal)ideal=z,target=u;
        }
        if(target>=0){mark(target,d,true,&log);++links;}
        ++extenders;
        if(net+ideal>0)++bestTerms;
        if(debugMode){refresh();assert(score==prev+net+ideal);}
    }


    // Lazy connectivity cache keyed exactly by the day mask. No hash collisions.
    // Ring proposals can transiently alter one day before canRemove is called.
    struct Memo{Bits mask{},seen{},yes{};};
    array<Memo,Q> memo{};
    long long hit=0,miss=0,earlyReject=0,earlyKeep=0;
    FI bool canRemove(int v,int d){
        if(!(quick&1))return rawRemove(v,d);
        if(!open[d][v]||v==g.r)return false;
        Memo& m=memo[d];
        if(m.mask!=activeBits[d]){
            m.mask=activeBits[d];m.seen.reset();
        }
        if(m.seen[v]){++hit;return m.yes[v];}
        ++miss;
        bool b=rawRemove(v,d);
        m.seen.set(v);m.yes.set(v,b);return b;
    }
    bool predicted=false;
    int forecast=0;
    FI bool consent(int delta,int projected=0){
        if(!(quick&2))return true;
        double gain=delta-lambda*projected;
        preFee=projected;
        if(gain<0&&rng.unit()>=exp(gain/temperature)){++earlyReject;return false;}
        ++earlyKeep;predicted=true;forecast=delta;return true;
    }
    // Holding the endpoint q fixed, shifting p to t changes the prefix
    // inventory by one on [min(p,t),max(p,t)). The first affected record
    // starts the loss or gain, and the opposite kind of record ends it.
    FI int slide(int q,int p,int t){
        prepRow(q);
        if(p<t){
            int r=after(tight[q-1],p);
            return r<t?r-after(shortage[q-1],t):0;
        }
        int r=after(shortage[q-1],t);
        return r<p?after(tight[q-1],p)-r:0;
    }
    FI int shifted(int v,int d,int e){
        Mask z=dates[v];
        int p=high(z&(bit(d)-1)),q=low(z&(-bit(d+1)));
        if(e<p||e>q)return deletion(v,d)+insertion(v,e);
        prepRow(d);prepRow(e);
        return (after(tight[d-1],p)-d)+(e-after(shortage[e-1],p))+slide(q,d,e);
    }

    struct Path{short a[18];int n;};
    vector<Path> routeAround[V][6];
    const Path* routeData[V][6]{};
    int routeN[V][6]{};
    int nodeIndex[V][4]{};
    long long routeProbed=0,routeSeen=0,routeChosen=0,routeCount=0,routeUp=0,routeCommitted=0,routeDelta=0;
    bool rerouting=false;
    FI static int slotPair(int i,int j){return j*(j-1)/2+i;}
    void prepBypass(){
        // For each pair of neighbors of a possible cut, enumerate local
        // rectangular detours and one shortest nonrectangular detour.
        auto add=[&](int v,int i,int j,const vector<int>& z){
            int k=slotPair(i,j);if(z.size()>18||z.size()<3)return;
            for(auto& q:routeAround[v][k])
                if((int)z.size()==q.n&&equal(z.begin(),z.end(),q.a))return;
            Path p{};p.n=z.size();copy(z.begin(),z.end(),p.a);
            routeAround[v][k].push_back(p);++routeCount;
        };
        auto edge=[&](int a,int b){return find(nearby[a].begin(),nearby[a].end(),b)!=nearby[a].end();};
        for(int y=0;y<g.h;++y)for(int x=0;x<g.w;++x)
            for(int h=1;h<=6&&y+h<g.h;++h)for(int w=1;w<=6&&x+w<g.w&&w+h<=7;++w){
                int k=y*g.w+x;
                vector<int> z{k};bool ok=true;
                for(int step:{1,g.w,-1,-g.w}){
                    for(int t=0;t<(abs(step)==1?w:h);++t){
                        int u=z.back();
                        if(!edge(u,u+step)){ok=false;break;}
                        z.push_back(u+step);
                    }
                    if(!ok)break;
                }
                if(!ok)continue;
                z.pop_back();
                for(int m=0;m<int(z.size());++m){
                    int v=z[m];
                    vector<int> p;
                    for(int t=1;t<int(z.size());++t)p.push_back(z[(m+t)%z.size()]);
                    auto pos=[&](int u){return int(find(nearby[v].begin(),nearby[v].end(),u)-nearby[v].begin());};
                    int i=pos(p.front()),j=pos(p.back());
                    if(i>j){swap(i,j);reverse(p.begin(),p.end());}
                    add(v,i,j,p);
                }
            }
        for(int v=0;v<g.n;++v)for(int j=1;j<int(nearby[v].size());++j)for(int i=0;i<j;++i){
            int u=nearby[v][i],w=nearby[v][j];
            int par[V],dist[V]{},q[V],b=0,e=0;fill_n(par,g.n,-1);
            par[v]=v;par[u]=u;q[e++]=u;
            while(b<e&&par[w]<0){
                int a=q[b++];if(dist[a]>=15)break;
                for(int t:nearby[a])if(par[t]<0)par[t]=a,dist[t]=dist[a]+1,q[e++]=t;
            }
            if(par[w]<0)continue;
            vector<int> p;
            for(int x=w;x!=u;x=par[x])p.push_back(x);
            p.push_back(u);reverse(p.begin(),p.end());add(v,i,j,p);
        }
    }
    // Exact score of the simultaneous same-day route change. The row D=q-1
    // is always shared. Later endpoints change their start, usually singly.
    // Compute a single movement from the two marginal masks. For collisions
    // on the same endpoint, temporarily apply all movements in that one row.
    int arcPrice(int v,int d,const Path& path,int l,int h){
        int count=0,r[20],p[20],t[20];unsigned char freq[Q]{};
        auto entry=[&](int u){
            int a=high(dates[u]&(bit(d)-1));
            int b=low(dates[u]&(-bit(d+1)));
            bool drop=open[d][u];
            if(d>a+1)slots[d-1][a]+=drop?-1:1;
            r[count]=b;p[count]=drop?d:a;t[count]=drop?a:d;++count;
            ++freq[b];
        };
        entry(v);
        for(int i=0;i<path.n;++i)
            if(i<l||i>h||!open[d][path.a[i]])entry(path.a[i]);
        auto scoreRow=[&](int q){
            int x=q-1;return sameStock[x].value(x,stock[x],slots[x],g.n-1)-value[x];};
        int z=scoreRow(d);
        for(int i=0;i<count;++i){
            int q=r[i];
            if(freq[q]==1)z+=slide(q,p[i],t[i]);
            else {
                if(p[i]+1<q)--slots[q-1][p[i]];
                if(t[i]+1<q)++slots[q-1][t[i]];
            }
        }
        for(int i=0;i<count;++i){
            int q=r[i],a=min(p[i],t[i]);
            if(d>a+1)slots[d-1][a]+=p[i]==d?1:-1;
            if(freq[q]!=1){
                if(freq[q])z+=scoreRow(q),freq[q]=0;
                if(t[i]+1<q)--slots[q-1][t[i]];
                if(p[i]+1<q)++slots[q-1][p[i]];
            }
        }
        return z;
    }
    void bypass(int v,int d,Record& log){
        ++routeProbed;
        auto key=[&](int u){
            int p=-1,k=-1;
            for(int j=0;j<(int)nearby[u].size();++j)if(open[d][nearby[u][j]]){
                if(k>=0)return -1;
                if(p<0)p=j;else k=slotPair(p,j);
            }
            return k;
        };
        int sub=key(v);if(sub<0)return;
        int nmenu=routeN[v][sub]; if(!nmenu)return;
        auto* menu=routeData[v][sub];
        ++routeSeen;
        int best=-10000,which=-1,first=-1,last=-1;
        const int start=rng.take(nmenu);
        for(int r=0;r<(nmenu<width?nmenu:width);++r){
            int ix=(start+r)%nmenu;
            auto& path=menu[ix];const auto& p=path.a;int l=0,h=path.n-1;
            // Strip a contiguous prefix/suffix of nonbranching active vertices.
            // All neighbors outside the removed arc stay attached to one of
            // the two retained endpoints, which are joined via the complement.
            while(l+1<h&&p[l]!=g.r&&open[d][p[l+1]]&&key(p[l])>=0)++l;
            while(h-1>l&&p[h]!=g.r&&open[d][p[h-1]]&&key(p[h])>=0)--h;
            int delta=0;
            for(int i=0;i<path.n;++i){
                if(i==l||i==h)continue;
                int u=p[i];
                if(i<l||i>h)delta+=deletion(u,d);
                else if(!open[d][u])delta+=insertion(u,d);
            }
            if(delta>best){best=delta;which=ix;first=l;last=h;}
        }
        if(which<0)return;
        auto& chosen=menu[which];
        if(quick&4){
            int delta=arcPrice(v,d,chosen,first,last);
            int toll=0;
            if(rent){
                toll=chargeStep(v,false);
                for(int j=0;j<chosen.n;++j){
                    int u=chosen.a[j];
                    if(j<first||j>last)toll+=chargeStep(u,false);
                    else if(!open[d][u])toll+=chargeStep(u,true);
                }
            }
            if(!consent(delta,toll))return;
        }
        rerouting=true;++routeChosen;
        mark(v,d,false,&log);
        for(int i=0;i<chosen.n;++i){
            int u=chosen.a[i];
            if(i<first||i>last)mark(u,d,false,&log);
            else if(!open[d][u])mark(u,d,true,&log);
        }
    }


    void wholeCell(int v,Record& log){
        ++dpCalls;
        const int initial=score;
        Mask forced=bit(1)|bit(g.t+1),available=forced;
        for(int d=2;d<=g.t;++d){
            if(open[d][v]){
                available|=bit(d);
                if(!canRemove(v,d))forced|=bit(d);
                else mark(v,d,false,&log);
            }else if(canAdd(v,d))available|=bit(d);
        }
        isolatedSlots(v,-1);refresh();
        const int rest=score;
        int vopt[Q],pred[Q];fill_n(vopt,Q,-10000000);fill_n(pred,Q,-1);vopt[1]=0;
        int anchor=1;
        for(int q=2;q<=g.t+1;++q)if(available&bit(q)){
            const int d=q-1;int av=0,bon[Q]{};
            for(int p=1;p<d;++p){
                av+=slots[d][p];const int n=min(av,stock[d][p]);av-=n;
                if(n<stock[d][p])bon[p]=d-p+1;
            }
            for(int p=d-1;p>=1;--p)if(!bon[p])bon[p]=bon[p+1];
            const bool isForced=bool(forced&bit(q));
            for(int p=anchor;p<q;++p)if(vopt[p]>-10000000){
                const int t=vopt[p]+bon[p]*Q-!isForced;
                if(t>vopt[q])vopt[q]=t,pred[q]=p;
            }
            if(isForced){assert(pred[q]>=1);anchor=q;}
        }
        isolatedSlots(v,1);
        assert(pred[g.t+1]>=1);
        for(int q=g.t+1;q!=1;q=pred[q])if(!(forced&bit(q)))mark(v,q,true,&log);
        refresh();
        const int proposed=(vopt[g.t+1]+Q-1)/Q;
        assert(score==rest+proposed&&score>=initial);
        if(score>initial)++dpWins;
        else undo(log,initial);
    }
    void neighbor(int mode,Record& log){
        int v=rng.take(g.n-1);
        if(v>=g.r)++v;
        Mask z=dates[v]&~(bit(1)|bit(g.t+1));
        const int action=rng.take(100);
        int d=2+rng.take(g.t-1);
        if(z&&rng.take(5)!=0){
            const int k=__builtin_popcountll(uint64_t(z))+__builtin_popcountll(uint64_t(z>>64));
            for(int i=rng.take(k);i--;z&=z-1){}
            d=low(z);
        }
        if(action>=100-cell/10&&mode==3){
            if(fast)fastCell(v,log);else wholeCell(v,log);
            return;
        }
        if(detour&&open[d][v]&&rng.take(100)<detour){bypass(v,d,log);return;}
        if(gate+trade+grow){
            int a=rng.take(100);
            if(a<trade){exchange(v,log);return;}
            if(a<trade+grow){extend(v,log);return;}
            if(a<trade+grow+gate){gateMove(v,log);return;}
        }
        if(action<48){
            if(open[d][v]){
                if(canRemove(v,d)&&(!(quick&2)||consent(deletion(v,d),chargeStep(v,false))))mark(v,d,false,&log);
            }else if(canAdd(v,d)&&(!(quick&2)||consent(insertion(v,d),chargeStep(v,true))))mark(v,d,true,&log);
            return;
        }
        if(action<84){
            const int e=d+(rng.take(2)?-1:1)*(1+rng.take(action<74?4:12));
            if(2<=e&&e<=g.t&&canAdd(v,e)&&canRemove(v,d)&&(!(quick&2)||consent(shifted(v,d,e)))){
                mark(v,e,true,&log);mark(v,d,false,&log);
            }
            return;
        }
        // Ring swap: open one currently closed square around the old
        // passage, then close the old square if the outside stays connected.
        if(!open[d][v])return;
        const auto& adj=nearby[v];
        const int i=rng.take(adj.size());
        int u=adj[i];
        if(open[d][u]&&rng.take(2)){
            const auto& n=nearby[u];u=n[rng.take(n.size())];
        }
        if(!canAdd(u,d)||u==g.r)return;
        const int old=score;
        mark(u,d,true,&log);
        if(canRemove(v,d)){
            mark(v,d,false,&log);++patches;
        }else undo(log,old);
    }
    void restore(const Mask* requested){
        for(int v=0;v<g.n;++v)if(v!=g.r)
            for(Mask z=dates[v]^requested[v];z;z&=z-1){
                const int d=low(z);
                mark(v,d,bool(requested[v]&bit(d)));
            }
        refresh();
    }
    void audit()const{
        assert(count==0);
        for(int d=2;d<=g.t;++d){
            bitset<V> reach;reach[g.r]=true;
            int q[V],tail=0;q[tail++]=g.r;
            for(int i=0;i<tail;++i)
                for(int v:nearby[q[i]])if(open[d][v]&&!reach[v])reach[v]=true,q[tail++]=v;
            for(int v=0;v<g.n;++v){
                assert(bool(open[d][v])==reach[v]);
                if(v!=g.r)assert(bool(dates[v]&bit(d))==reach[v]);
            }
        }
        int rec[Q][Q]{};
        for(int v=0;v<g.n;++v)if(v!=g.r){
            int p=1;
            for(int q=2;q<=g.t+1;++q)if(dates[v]&bit(q)){
                if(q-p>=2)++rec[q-1][p];
                p=q;
            }
        }
        int v=0;for(int d=1;d<=g.t;++d){
            assert(equal(rec[d],rec[d]+Q,slots[d]));v+=row(d,rec[d]);
        }
        assert(v==score);
    }
    vector<Task> solution()const{
        array<vector<pair<int,int>>,Q> stockIds,spaces;
        for(int i=0;i<(int)g.crops.size();++i)stockIds[g.crops[i].d].emplace_back(g.crops[i].s,i);
        for(int v=0;v<g.n;++v)if(v!=g.r){
            int p=1;
            for(Mask z=dates[v]&~bit(1);z;z&=z-1){
                const int d=low(z);if(d-p>=2)spaces[d-1].emplace_back(p,v);p=d;
            }
        }
        vector<Task> a;int scoreTest=0;
        for(int d=2;d<=g.t;++d){
            auto &p=stockIds[d],&q=spaces[d];sort(p.begin(),p.end());sort(q.begin(),q.end());
            int used=0;
            for(auto [s,i]:p){
                if(used==(int)q.size())break;
                if(s<q[used].first)continue;
                auto [t,v]=q[used++];a.push_back({i,v,t});scoreTest+=d-s+1;
            }
        }
        assert(scoreTest==score);return a;
    }
    vector<Task> optimize(int ms,int mode,bool fullAudit=false){
        if(g.t<2||g.n<=1||!ms)return solution();
        const int initial=score;
        const auto start=Clock::now();
        Record log;log.reserve(2*Q);
        int steps=0,kept=0,upr=0; double now=0,tmp=5;
        if(detour){
            prepBypass();
            for(int v=0;v<g.n;++v)for(int j=0;j<6;++j){
                routeN[v][j]=routeAround[v][j].size();
                routeData[v][j]=routeAround[v][j].data();
            }
        }
        for(;;++steps){
            if(!(steps&127)){
                now=ms<0?double(steps)/(-ms):chrono::duration<double,milli>(Clock::now()-start).count()/ms;
                if(now>=1)break;
                temperature=tmp=(heat*.1)*pow(2.0/heat,now);
                lambda=rent*.0001*max(0.,1.-now*100./fade);
            }
            if(ms<0&&steps>=-ms)break;
            const int old=score;log.clear();fee=0;rerouting=false;predicted=false;neighbor(mode,log);
            const bool branched=gate_changed!=gate_trial;gate_trial=gate_changed;
            if(log.empty())continue;
            refresh();
            const int delta=score-old;
            if(predicted)assert(forecast==delta);
            if(predicted&&rent)assert(fee==preFee);
            double energy=delta-lambda*fee;
            if(predicted||energy>=0||rng.unit()<exp(energy/tmp)){
               ++kept;upr+=delta>0;
               if(rerouting){routeCommitted++;routeUp+=delta>0;routeDelta+=delta;}
               if(branched){++gate_keep;gate_delta+=delta;gate_up+=delta>0;}
               if(score>optimum)optimum=score,__builtin_memcpy(best,dates,sizeof(best));
            }else undo(log,old);
            if(fullAudit&&!(steps&31))audit();
        }
        restore(best);assert(score==optimum&&score>=initial);audit();
        cerr<<" knownUses="<<knownUses<<" routeProbed="<<routeProbed<<" routeSeen="<<routeSeen<<" routeChosen="<<routeChosen<<" routeCount="<<routeCount<<" routeUp="<<routeUp<<" routeCommitted="<<routeCommitted<<" routeDelta="<<routeDelta<<" memo_hit="<<hit<<" memo_miss="<<miss<<" early_reject="<<earlyReject<<" early_keep="<<earlyKeep<<" bridgePlan="<<bridgePlan<<" bridgeUsed="<<bridgeUsed<<" bridgeTries="<<bridgeTries<<" bridgeScore="<<bridgeScore<<" bids="<<bids<<" offers="<<offers<<" trades="<<trades<<" tradeWins="<<tradeWins<<" tradeGain="<<tradeGain<<" links="<<links<<" bestTerms="<<bestTerms<<" extenders="<<extenders<<" gate_test="<<gate_test<<" gate_changed="<<gate_changed<<" gate_up="<<gate_up<<" gate_keep="<<gate_keep<<" gate_delta="<<gate_delta<<" gate_swap="<<gate_swap<<" gate_mass="<<gate_mass;
        cerr<<" connected_start="<<initial<<" connected_best="<<score<<" connected_steps="<<steps
            <<" connected_kept="<<kept<<" connected_up="<<upr<<" cut_tests="<<deletes<<" local_cert="<<smallCert
            <<" bfs="<<bfs<<" bfs_visits="<<visited<<" cut_fails="<<rejected<<" ring_swaps="<<patches
            <<" dp_calls="<<dpCalls<<" dp_wins="<<dpWins<<" global_cut="<<globalCut<<" cut_cache_hits="<<cacheHit<<" cut_cache_build="<<cacheBuild<<" cut_cache_nodes="<<cacheNodes
#ifdef AHC023_PHASESCAN_AUDIT
            <<" phase_row_checks="<<scoreChecks
#endif
            <<'\n';
        return solution();
    }
};




#undef FI
} // namespace season23
#ifdef FIXED_WORK
int main(int argc,char**argv){
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    int* args[]={&rent,&fade,&detour,&width,&quick,&bridge,&charge,&explore,&style,&trade,&grow,&samples,&fast,&gate,&heat,&cell,&season,&warm,&work,&debugMode};
    for(int i=1;i<argc&&i<=20;++i)*args[i-1]=std::stoi(argv[i]);
    season23::Grid g;assert(g.read());
    auto a=std::make_unique<season23::Search>(g);
    auto t0=std::clock();
    auto b=a->run(-warm,season,debugMode);
    auto t1=std::clock();
    season23::ConnectedPhases state(a->s,2);
    b=state.optimize(-work,3,debugMode);
    auto t2=std::clock();
    std::cerr<<"area="<<state.score<<" warm_us="<<1000000LL*(t1-t0)/CLOCKS_PER_SEC<<" connected_us="<<1000000LL*(t2-t1)/CLOCKS_PER_SEC<<'\n';
    std::cout<<b.size()<<"\n";
    for(auto x:b)std::cout<<x.id+1<<' '<<x.v/g.w<<' '<<x.v%g.w<<' '<<x.p<<'\n';
}
#else
int main(){
    using namespace season23;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    auto started=Clock::now();
    auto stop=started+chrono::milliseconds(1700);
    Grid g;
    if(!g.read())return 1;
    auto a=make_unique<Search>(g);
    auto answer=a->run(WARM,season,false);
    auto state=make_unique<ConnectedPhases>(a->s,2);
    int remain=chrono::duration_cast<chrono::milliseconds>(stop-Clock::now()).count();
    if(remain>3)answer=state->optimize(remain,3,false);
    int area=0;
    cout<<answer.size()<<'\n';
    for(auto [id,v,p]:answer){
        area+=g.crops[id].d-g.crops[id].s+1;
        cout<<id+1<<' '<<v/g.w<<' '<<v%g.w<<' '<<p<<'\n';
    }
    cerr<<"area="<<area<<'\n';
}
#endif
