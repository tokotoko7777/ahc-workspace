namespace q16medium48 {
using Clock=std::chrono::steady_clock;
using I=std::int64_t;
using U=std::uint64_t;
using X=__uint128_t;
using P=std::array<int,3>;
constexpr int N=20,Q=16,CAP=23,HK=1000;
constexpr I INF=std::numeric_limits<I>::max();
constexpr int LOW=14000,HIGH=24000;
constexpr auto SLICE=std::chrono::milliseconds(100),MARGIN=std::chrono::milliseconds(80);
static_assert(20+23*16==388 && 10*HK+2*(20-1)==10038);

inline bool eligible(int n,int k,int h,int t) {
    return n==N && 15<=k && k<=20 && h==HK && LOW<=t && t<HIGH;
}
inline Clock::time_point stop_at(Clock::time_point global,Clock::time_point now) {
    return std::min(global-MARGIN,now+SLICE);
}
struct Stop{const char* why;};
constexpr inline void need(bool pred,const char* why){if(!pred)throw Stop{why};}
struct Watch {
    Clock::time_point cut;
    bool live;
    U limit=std::numeric_limits<U>::max(),charge=0,polls=0;
#ifdef AHC048_Q16_MORTON_QA
    std::string_view qa_phase{};
    unsigned qa_skip=0;
#endif
    constexpr void poll(const char* w) {
        ++polls;
#ifdef AHC048_Q16_MORTON_QA
        if(qa_phase==w && qa_skip--==0)throw Stop{w};
#endif
        if(charge>=limit || (live && Clock::now()>=cut))throw Stop{w};
    }
    constexpr void tick(const char* w) {
        if((++charge&4095)==0)poll(w);
    }
};
constexpr U HS=14695981039346656037ULL;
constexpr inline void mix(U& h,U a){h=(h^a)*1099511628211ULL;}

struct Recipe {
    P p{};
    std::array<std::uint8_t,6> term{};
    std::uint8_t n=0;
    constexpr int col(int i)const{return term[2*i];}
    constexpr int w(int i)const{return term[2*i+1];}
};
constexpr inline bool tie_less(const Recipe& a,const Recipe& b){
    return a.n!=b.n?a.n<b.n:a.term<b.term;
}
constexpr inline Recipe make_recipe(const std::vector<P>& tube,std::initializer_list<std::pair<int,int>> a){
    Recipe r;int last=-1,sum=0;
    for(auto [c,w]:a){
        need(r.n<3 && last<c && c<int(tube.size()) && 0<w && w<=Q,"recipe");
        const int j=2*r.n++;r.term[j]=c;r.term[j+1]=w;sum+=w;last=c;
        for(int i=0;i<3;++i)r.p[i]+=w*tube[c][i];
    }
    need(sum==Q,"recipe-volume");return r;
}
constexpr std::size_t points(int k){return k+15*k*(k-1)/2+105*k*(k-1)*(k-2)/6;}

struct Node{int l=0,r=0,a=-1,b=-1;P lo{},hi{};};
struct KD {
    std::vector<Recipe> items;
    std::vector<Node> node;
    Watch& ran;
    int root=-1;
    std::size_t mesh=0;
    constexpr KD(const std::vector<P>& tube,Watch& w):ran(w) {
        const int k=tube.size();items.reserve(points(k));
        auto add=[&](std::initializer_list<std::pair<int,int>> ts) {
            ran.tick("deadline-recipes");
            items.push_back(make_recipe(tube,ts));
        };
        for(int i=0;i<k;++i)add({{i,Q}});
        for(int i=0;i<k;++i)for(int j=i+1;j<k;++j)for(int a=1;a<Q;++a)
            add({{i,a},{j,Q-a}});
        for(int i=0;i<k;++i)for(int j=i+1;j<k;++j)for(int z=j+1;z<k;++z)
            for(int a=1;a+1<Q;++a)for(int b=1;a+b<Q;++b)
                add({{i,a},{j,b},{z,Q-a-b}});
        mesh=items.size();need(mesh==points(k),"mesh-count");
        ran.poll("deadline-before-sort");
        std::sort(items.begin(),items.end(),[&](const Recipe& a,const Recipe& b) {
            ran.tick("deadline-sort");
            return a.p!=b.p?a.p<b.p:tie_less(a,b);
        });
        items.erase(std::unique(items.begin(),items.end(),[&](const Recipe& a,const Recipe& b){
            ran.tick("deadline-dedup");
            return a.p==b.p;
        }),items.end());
        ran.poll("deadline-before-tree");
        node.reserve(items.size()/6+3);
        root=build(0,static_cast<int>(items.size()));
        ran.poll("deadline-after-tree");
    }
    constexpr int build(int l,int r){
        need(l<r,"tree-empty");
        Node n{l,r,-1,-1,items[l].p,items[l].p};
        for(int x=l+1;x<r;++x){
            ran.tick("deadline-tree-bounds");
            for(int j=0;j<3;++j){
                n.lo[j]=std::min(n.lo[j],items[x].p[j]);n.hi[j]=std::max(n.hi[j],items[x].p[j]);
            }
        }
        const int id=node.size();node.push_back(n);
        if(r-l<=24)return id;
        int axis=0;
        for(int j=1;j<3;++j)if(n.hi[j]-n.lo[j]>n.hi[axis]-n.lo[axis])axis=j;
        const int m=l+(r-l)/2;
        std::nth_element(items.begin()+l,items.begin()+m,items.begin()+r,[&](const Recipe& a,const Recipe& b){
            ran.tick("deadline-tree-partition");
            return a.p[axis]!=b.p[axis]?a.p[axis]<b.p[axis]:a.p<b.p;
        });
        const int a=build(l,m),b=build(m,r);
        node[id].a=a;node[id].b=b;return id;
    }
    static constexpr I dist(const P& a,const P& b){
        I z=0;for(int j=0;j<3;++j){const I d=I(a[j])-b[j];z+=d*d;}return z;
    }
    constexpr I bound(int i,const P& x)const{
        const auto& n=node[i];P p{};
        for(int j=0;j<3;++j)p[j]=std::clamp(x[j],n.lo[j],n.hi[j]);
        return dist(x,p);
    }
    constexpr void offer(int i,int& best,I& d,const P& x)const{
        const I z=dist(x,items[i].p);
        if(z<d||(z==d&&(best<0||tie_less(items[i],items[best]))))d=z,best=i;
    }
    constexpr void search(int i,I b,const P& x,int& best,I& d)const {
        if(b>d)return; // A tie can change the material path, so ties are not pruned.
        ran.tick("deadline-query");
        auto& n=node[i];
        if(n.a<0){
            for(int j=n.l;j<n.r;++j){ran.tick("deadline-query-leaf");offer(j,best,d,x);}
            return;
        }
        int a=n.a,c=n.b;I aa=bound(a,x),cc=bound(c,x);
        if(aa>cc){std::swap(aa,cc);std::swap(a,c);}
        search(a,aa,x,best,d);search(c,cc,x,best,d);
    }
    constexpr Recipe closest(P x)const {
        for(int& a:x)a*=Q;
        int i=-1;I d=INF;search(root,bound(root,x),x,i,d);
        need(i>=0,"query-empty");return items[i];
    }
    constexpr Recipe scan(P x)const {
        for(int& a:x)a*=Q;
        int i=-1;I d=INF;
        for(int j=0;j<int(items.size());++j)offer(j,i,d,x);
        need(i>=0,"scan-empty");return items[i];
    }
};

using Rank=std::uint32_t;
constexpr Rank RMAX=std::numeric_limits<Rank>::max();
constexpr Rank pack_rank(const Recipe& r){
    Rank x=Rank(r.n)<<30;
    for(int i=0;i<2*r.n;++i)x|=Rank(r.term[i])<<(25-5*i);
    return x;
}
constexpr Recipe recover(P p,Rank rank){
    Recipe r;r.p=p;r.n=rank>>30;
    for(int i=0;i<2*r.n;++i)r.term[i]=(rank>>(25-5*i))&31;
    return r;
}
} // q16medium48: frozen definitions only
