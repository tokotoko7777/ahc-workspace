#pragma GCC optimize("O3")
#include <bits/stdc++.h>
#if defined(__SSE2__) && !defined(AHC23_FORCE_SCALAR_STOCK)
#include <emmintrin.h>
#endif
namespace monotone_stock {
template<int Q> struct Scan {
    std::array<std::int16_t,Q> prefix{};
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
                const __m128i a=_mm_loadu_si128(reinterpret_cast<const __m128i*>(prefix.data()+i));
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
                carry+=slots[i]; largest=std::max(largest,prefix[i]-carry); lost+=largest;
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

namespace season23 {
using namespace std;
using Clock=chrono::steady_clock;
using Mask=unsigned __int128;
constexpr int V=400,T=100,Q=T+2,MODE=5;
static Mask bit(int p){return Mask(1)<<p;}
static int low(Mask z){
    assert(z);const uint64_t a=z;
    return a?countr_zero(a):64+countr_zero(uint64_t(z>>64));
}
static int high(Mask z){
    assert(z);const uint64_t a=z>>64;
    return a?127-countl_zero(a):63-countl_zero(uint64_t(z));
}
struct Xor {
    uint64_t x=0x6be8f917f4ac19bfULL;
    uint64_t draw(){x^=x<<13;x^=x>>7;x^=x<<17;return x;}
    int take(int n){assert(n>0);return draw()%unsigned(n);}
    double unit(){return (draw()>>11)*0x1p-53;}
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
    array<int,V> parent{};
    vector<int> order;
};
static Tree makeTree(const Grid& g,int mode){
    array<int,V> ds;ds.fill(1<<20);
    Tree tr;tr.parent.fill(-1);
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
struct Request{Mask own[V]{};array<uint8_t,Q> route{};};
struct Edit{int v,d,old;};
struct State{
    const Grid& g;
    array<Tree,MODE> tree;
    array<Mask,V> access{};
    array<array<uint16_t,V>,Q> cover{};
    array<bitset<V>,Q> terms{};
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
    void addSlot(int p,int q,int delta){
        if(p>=q-1)return; // Need P <= S < D=q-1.
        int d=q-1;
        const int x=int(slot[d][p])+delta;
        assert(0<=x&&x<=g.n-1);
        slot[d][p]=x;
        if(!dirty[d])dirty[d]=true,touched[nt++]=d;
    }
    void mark(int v,int d,bool on){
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
    void setTerm(int v,int d,bool on,vector<Edit>* edit){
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
        array<uint16_t,V> temp{};
        for(int v=0;v<g.n;++v)temp[v]=terms[d][v];
        for(auto it=tr.order.rbegin();it!=tr.order.rend();++it){
            const int v=*it;
            if(v!=g.r)temp[tr.parent[v]]+=temp[v];
            bool o=cover[d][v]>0,b=temp[v]>0;
            if(o!=b)mark(v,d,b);
        }
        cover[d]=temp;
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
                const int take=min(avail,stock[d][p]);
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
    array<Mask,V> dates{},best{};
    uint8_t open[Q][V]{};
    array<int,V> seenScratch{};
    int stamp=0;
    int stock[Q][Q]{},value[Q]{},touch[Q]{},count=0,score=0,optimum=0;
    uint16_t slots[Q][Q]{};
    const monotone_stock::Scan<Q>* const sameStock;
    uint64_t scoreChecks=0;
    bool dirty[Q]{};
    long long deletes=0,smallCert=0,bfs=0,visited=0,rejected=0,patches=0,dpCalls=0,dpWins=0;
    Xor rng;
    array<bitset<V>,Q> activeBits{};
    array<unsigned short,V> staticSplit{};
    struct Cache {bitset<V> on{},cut{};unsigned lru=0;};
    array<array<Cache,2>,Q> phaseCache{};
    array<bitset<V>,Q> recent{};
    int cutMode=0;
    unsigned epochCut=0;
    long long globalCut=0,cacheHit=0,cacheBuild=0,cacheNodes=0;
    void prepCuts(){
        if(!cutMode)return;
        for(int i=2;i<=g.t;++i)
            for(int v=0;v<g.n;++v)activeBits[i][v]=open[i][v];
        // On a four-neighbor grid, encode which neighbor subsets are
        // disconnected even if every real field except v is traversable.
        for(int v=0;v<g.n;++v){
            int grp[V];fill_n(grp,g.n,-1);grp[v]=-2;
            int n=0,port[4]{};
            for(int u:g.adj[v]){
                if(grp[u]<0){
                    int q[V],b=0,e=0;q[e++]=u;grp[u]=n++;
                    while(b<e){
                        const int x=q[b++];
                        for(int y:g.adj[x])if(grp[y]==-1)grp[y]=grp[u],q[e++]=y;
                    }
                }
            }
            const int l=g.adj[v].size();
            for(int i=0;i<l;++i)port[i]=grp[g.adj[v][i]];
            for(int bit=1;bit<1<<l;++bit){
                unsigned parts=0;
                for(int i=0;i<l;++i)if(bit>>i&1)parts|=1u<<port[i];
                if(parts&(parts-1))staticSplit[v]|=1u<<bit;
            }
        }
    }
    int cachedCut(int phase,int v){
        static constexpr int NO=-1;
        if(cutMode==1)return NO;
        auto &set=activeBits[phase];
        auto &ways=phaseCache[phase];
        for(auto& a:ways)if(a.lru&&a.on==set){
            ++cacheHit;a.lru=++epochCut;
            return a.cut[v] ? 0 : 1;
        }
        if(recent[phase]!=set){recent[phase]=set;return NO;}
        auto& a=ways[int(ways[0].lru>ways[1].lru)];
        ++cacheBuild;a.lru=++epochCut;a.on=set;a.cut.reset();
        int tin[V]{};int tick=0;
        auto dfs=[&](auto&& self,int u,int p)->int{
            int low=tin[u]=++tick,children=0;
            ++cacheNodes;
            for(int w:g.adj[u])if(open[phase][w]&&w!=p){
                if(tin[w])low=min(low,tin[w]);
                else{
                    ++children;
                    const int z=self(self,w,u);
                    if(p>=0&&z>=tin[u])a.cut[u]=true;
                    low=min(low,z);
                }
            }
            if(p<0&&children>1)a.cut[u]=true;
            return low;
        };
        dfs(dfs,g.r,-1);
        return a.cut[v]?0:1;
    }

    explicit ConnectedPhases(const State& source,int mode=0):g(source.g),dates(source.access),best(dates),sameStock(source.prefix) {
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
    }
    void slot(int left,int right,int x){
        if(right-left<2)return;
        const int d=right-1;
        const int next=int(slots[d][left])+x;
        assert(0<=next&&next<=g.n-1);
        slots[d][left]=uint16_t(next);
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
    void mark(int v,int d,bool on,vector<Change>* log=nullptr){
        assert(v!=g.r&&d>=2&&d<=g.t&&bool(open[d][v])!=on);
        const Mask z=dates[v],w=bit(d);
        const int p=high(z&(w-1)),q=low(z&~(w|(w-1)));
        if(on){slot(p,q,-1);slot(p,d,1);slot(d,q,1);}
        else {slot(p,d,-1);slot(d,q,-1);slot(p,q,1);}
        dates[v]^=w;open[d][v]=on;
        if(cutMode)activeBits[d][v]=on;
        if(log)log->push_back({v,d,on});
    }
    bool canAdd(int v,int d)const{
        if(open[d][v])return false;
        for(int w:g.adj[v])if(open[d][w])return true;
        return false;
    }
    bool canRemove(int v,int d){
        if(!open[d][v]||v==g.r)return false;
        ++deletes;
        int nb[4],n=0;
        unsigned occupied=0,i=0;
        for(int u:g.adj[v]){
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
            for(int w:g.adj[nb[i]])if(w!=v&&open[d][w]){
                const auto& b=g.adj[nb[j]];
                if(find(b.begin(),b.end(),w)!=b.end()){yes=true;break;}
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
            for(int u:g.adj[w])if(open[d][u]&&prep[u]!=stamp){
                prep[u]=stamp;
                if(u==nb[1]||(n>2&&u==nb[2])||(n>3&&u==nb[3])){
                    if(!--left)return true;
                }
                q[tail++]=u;
            }
        }
        ++rejected;return false;
    }
    void undo(vector<Change>& log,int want){
        for(auto i=log.rbegin();i!=log.rend();++i)
            mark(i->v,i->d,!i->on);
        refresh();assert(score==want);
        log.clear();
    }
    void isolatedSlots(int v,int change){
        int l=1;
        for(Mask z=dates[v]&~bit(1);z;z&=z-1){
            const int right=low(z);slot(l,right,change);l=right;
        }
    }
    void wholeCell(int v,vector<Change>& log){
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
    void neighbor(int mode,vector<Change>& log){
        int v=rng.take(g.n-1);
        if(v>=g.r)++v;
        Mask z=dates[v]&~(bit(1)|bit(g.t+1));
        const int action=rng.take(100);
        int d=2+rng.take(g.t-1);
        if(z&&rng.take(5)!=0){
            const int k=popcount(uint64_t(z))+popcount(uint64_t(z>>64));
            for(int i=rng.take(k);i--;z&=z-1){}
            d=low(z);
        }
        if(action>=97&&mode==3){
            wholeCell(v,log);return;
        }
        if(action<48){
            if(open[d][v]){
                if(canRemove(v,d))mark(v,d,false,&log);
            }else if(canAdd(v,d))mark(v,d,true,&log);
            return;
        }
        if(action<84){
            const int e=d+(rng.take(2)?-1:1)*(1+rng.take(action<74?4:12));
            if(2<=e&&e<=g.t&&canAdd(v,e)&&canRemove(v,d)){
                mark(v,e,true,&log);mark(v,d,false,&log);
            }
            return;
        }
        // Ring swap: open one currently closed square around the old
        // passage, then close the old square if the outside stays connected.
        if(!open[d][v])return;
        const auto& adj=g.adj[v];
        const int i=rng.take(adj.size());
        int u=adj[i];
        if(open[d][u]&&rng.take(2)){
            const auto& n=g.adj[u];u=n[rng.take(n.size())];
        }
        if(!canAdd(u,d)||u==g.r)return;
        const int old=score;
        mark(u,d,true,&log);
        if(canRemove(v,d)){
            mark(v,d,false,&log);++patches;
        }else undo(log,old);
    }
    void restore(const array<Mask,V>& requested){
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
                for(int v:g.adj[q[i]])if(open[d][v]&&!reach[v])reach[v]=true,q[tail++]=v;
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
        vector<Change> log;log.reserve(2*Q);
        int steps=0,kept=0,upr=0; double now=0,tmp=5;
        for(;;++steps){
            if(!(steps&127)){
                now=ms<0?double(steps)/(-ms):chrono::duration<double,milli>(Clock::now()-start).count()/ms;
                if(now>=1)break;
                tmp=8*pow(.025,now);
            }
            if(ms<0&&steps>=-ms)break;
            const int old=score;log.clear();neighbor(mode,log);
            if(log.empty())continue;
            refresh();
            const int delta=score-old;
            if(delta>=0||rng.unit()<exp(delta/tmp)){
               ++kept;upr+=delta>0;
               if(score>optimum)optimum=score,best=dates;
            }else undo(log,old);
            if(fullAudit&&!(steps&31))audit();
        }
        restore(best);assert(score==optimum&&score>=initial);audit();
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



} // namespace season23
int main(int argc,char** argv){
    using namespace season23;
    ios::sync_with_stdio(false);cin.tie(nullptr);
    Grid g;if(!g.read()||g.n<2||g.t<2)return 1;
    const bool audit=argc>1?stoi(argv[1])!=0:false;
    const int warm=argc>2?stoi(argv[2]):-20000;
    const int connected=argc>3?stoi(argv[3]):-50000;
    assert(warm<0&&connected<0);
    Search search(g);search.run(warm,7,audit);
    const auto t=Clock::now();
    ConnectedPhases z(search.s,2);
    auto a=z.optimize(connected,3,audit);
    const auto elapsed=chrono::duration_cast<chrono::microseconds>(Clock::now()-t).count();
    cerr<<" connected_profile_us="<<elapsed<<'\n';
    cout<<a.size()<<'\n';for(auto [j,v,p]:a)cout<<j+1<<' '<<v/g.w<<' '<<v%g.w<<' '<<p<<'\n';
}
