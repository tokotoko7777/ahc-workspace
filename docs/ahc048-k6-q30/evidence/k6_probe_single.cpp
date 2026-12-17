#pragma GCC optimize("O3")
#include <bits/stdc++.h>
namespace k6 {
using namespace std;
using I=int64_t;using J=__int128_t;
using V=array<I,3>;using W=array<int,6>;using T=array<V,6>;
struct Ans{I e=numeric_limits<I>::max();W w{}; friend bool operator==(Ans,Ans)=default;};
struct PlaneLog {uint64_t outer=0,slab=0,slab_kept=0,root=0,z=0,line=0,line_eval=0,points=0;};
struct TreeLog {uint64_t boxes=0,cut=0,points=0;};
inline V minusv(V a,V b){for(int d=0;d<3;++d)a[d]-=b[d];return a;}
inline V madd(V a,V b,I w){for(int d=0;d<3;++d)a[d]+=w*b[d];return a;}
inline V mul(V a,I x){for(auto& y:a)y*=x;return a;}
inline I dot(V a,V b){I c=0;for(int i=0;i<3;++i)c+=a[i]*b[i];return c;}
inline J dotJ(V a,V b){J c=0;for(int i=0;i<3;++i)c+=J(a[i])*b[i];return c;}
inline V cross(V a,V b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
inline I err(V r){return dot(r,r);}
inline void offer(Ans& a,I e,W w){if(e<a.e||(e==a.e&&w>a.w))a={e,w};}
inline Ans initial(const T& t,V g,int q){
    Ans a;
    for(int i=0;i<6;++i){W w{};w[i]=q;offer(a,err(mul(minusv(t[i],g),q)),w);}
    return a;
}
inline I check(const T& t,V g,int q,W w){
    V d=mul(g,-q);int n=0;
    for(int i=0;i<6;++i){assert(w[i]>=0);n+=w[i];d=madd(d,t[i],w[i]);}
    assert(n==q);return err(d);
}
template<class Z>int round_clamp(Z n,Z d,int m){
    assert(d>0&&m>=0);
    if(n<=0)return 0;
    if(n>=d*m)return m;
    return int(n/d+(2*(n%d)>=d));
}
inline I floordiv(I n,I d){assert(d>0);return n/d-(n%d<0);}
inline I ceildiv(I n,I d){return -floordiv(-n,d);}
inline I floor_sqrt(J x){
    assert(x>=0);I m=I(sqrtl(static_cast<long double>(x)));
    while(J(m)*m>x)--m;
    while(J(m+1)*(m+1)<=x)++m;
    return m;
}
struct Axis{
    int ia,ib,iz,il,iu,im;
    V a,b,z,l,u,n,ln; // Outer ia,ib,iz, inner il,iu,im; iu < im for last tie.
    I na,nb,nz,uu,lu;
    J nn,LL;
};
inline Axis prepare_plane(const T& t){
    long double peak=-1., secondary=-1.;
    Axis out{};
    for(int i=0;i<6;++i)for(int j=i+1;j<6;++j)for(int k=j+1;k<6;++k){
        array<int,3> in={i,j,k},other{};
        for(int h=0,z=0;h<6;++h)if(h!=i&&h!=j&&h!=k)other[z++]=h;
        for(int ii=0;ii<3;++ii){
            int l=in[ii],u=in[(ii+1)%3],m=in[(ii+2)%3];if(u>m)swap(u,m);
            const V vl=minusv(t[l],t[m]),vu=minusv(t[u],t[m]),n=cross(vl,vu);
            const J nn=dotJ(n,n);const I uu=dot(vu,vu);
            for(int zz=0;zz<3;++zz){
                int z=other[zz],a=other[(zz+1)%3],b=other[(zz+2)%3];if(a>b)swap(a,b);
                const V va=minusv(t[a],t[m]),vb=minusv(t[b],t[m]),vz=minusv(t[z],t[m]);
                const I na=dot(n,va),nb=dot(n,vb),nz=dot(n,vz);
                const long double p=nn>0?static_cast<long double>(nz)*nz/static_cast<long double>(nn):0.L;
                const long double s=static_cast<long double>(nn)+uu;
                if(p>peak||(p==peak&&s>secondary)){
                    peak=p;secondary=s;out={a,b,z,l,u,m,va,vb,vz,vl,vu,n,n,na,nb,nz,uu,dot(vl,vu),nn,nn};
                }
            }
        }
    }
    return out;
}
inline Ans plane(const T& t,const Axis& h,V g,int q,PlaneLog& log){
    assert(1<=q&&q<=30);
    auto best=initial(t,g,q);
    const V d=mul(minusv(t[h.im],g),q);
    I plane_best=-1,width=0;
    const I nd=dot(h.n,d);
    for(int x=0;x<=q;++x){
        const V dx=madd(d,h.a,x);const I n0=nd+h.na*x;
        for(int y=0;y<=q-x;++y){
            ++log.outer;
            const int r=q-x-y;
            int lo=0,hi=r;
            if(h.nn){
                ++log.slab;
                if(plane_best!=best.e){plane_best=best.e;width=floor_sqrt(J(plane_best)*h.nn);++log.root;}
                I c=n0+h.nb*y,s=h.nz;
                if(s<0){c=-c;s=-s;}
                if(!s){
                    if(c< -width||c>width)continue;
                }else{
                    const I a=max<I>(0,ceildiv(-width-c,s)),b=min<I>(r,floordiv(width-c,s));
                    if(a>b)continue;
                    lo=int(a);hi=int(b);
                }
            }
            log.slab_kept+=hi-lo+1;
            const V dy=madd(dx,h.b,y);
            V dz=madd(dy,h.z,lo);
            for(int z=lo;z<=hi;++z,dz=madd(dz,h.z,1)){
                ++log.z;
                const int left=r-z;
                int a=0,b=left;
                if(h.uu){
                    ++log.line;
                    const V cr=cross(dz,h.u);
                    const J f0=dotJ(cr,cr),f1=dotJ(cr,h.ln),limit=J(best.e)*h.uu;
                    auto F=[&](int v){++log.line_eval;return (h.LL*v+2*f1)*v+f0;};
                    if(h.LL==0){if(F(0)>limit)continue;}
                    else{
                        const int c=round_clamp(-f1,h.LL,left);
                        if(F(c)>limit)continue;
                        if(a<c&&F(a)>limit){int x0=a,x1=c;while(x1-x0>1){int k=(x0+x1)/2;if(F(k)<=limit)x1=k;else x0=k;}a=x1;}
                        if(c<b&&F(b)>limit){int x0=c,x1=b;while(x1-x0>1){int k=(x0+x1)/2;if(F(k)<=limit)x0=k;else x1=k;}b=x0;}
                    }
                }
                auto dl=madd(dz,h.l,a);I num=-dot(dl,h.u);
                for(int l=a;l<=b;++l,dl=madd(dl,h.l,1),num-=h.lu){
                    ++log.points;
                    const int L=left-l;
                    const int u=h.uu?round_clamp(num,h.uu,L):L;
                    const V v=madd(dl,h.u,u);
                    W w{};w[h.ia]=x;w[h.ib]=y;w[h.iz]=z;w[h.il]=l;w[h.iu]=u;w[h.im]=L-u;
                    offer(best,err(v),w);
                }
            }
        }
    }
    assert(best.e==check(t,g,q,best.w));
    return best;
}
inline uint32_t key(W w){uint32_t a=0;for(int v:w){assert(0<=v&&v<32);a=(a<<5)|uint32_t(v);}return a;}
inline W fromkey(uint32_t a){W w{};for(int t=5;t>=0;--t){w[t]=a&31;a>>=5;}return w;}
struct Point{array<int32_t,3> pos;uint32_t key;};
struct Node{array<int32_t,3> lo,hi;uint32_t maxkey;int s,e,left=-1,right=-1;};
class Lattice{
    vector<Point> p;
    vector<Node> nd;
    static constexpr int Leaf=12;
    int make(int s,int e){
        assert(e>s);
        Node n;n.s=s;n.e=e;n.lo=n.hi=p[s].pos;n.maxkey=0;
        for(int x=s;x<e;++x){for(int k=0;k<3;++k){n.lo[k]=min(n.lo[k],p[x].pos[k]);n.hi[k]=max(n.hi[k],p[x].pos[k]);}
            n.maxkey=max(n.maxkey,p[x].key);}
        slab_points+=e-s;
        const int id=int(nd.size());nd.push_back(n);
        if(e-s>Leaf){
            int k=0;for(int d=1;d<3;++d)if(n.hi[d]-n.lo[d]>n.hi[k]-n.lo[k])k=d;
            const int m=(s+e)/2;nth_element(p.begin()+s,p.begin()+m,p.begin()+e,[k](Point a,Point b){return a.pos[k]<b.pos[k];});
            const int a=make(s,m),b=make(m,e);nd[id].left=a;nd[id].right=b;
        }
        return id;
    }
    static I bound(V t,const Node& n,TreeLog& l){
        ++l.boxes;I z=0;
        for(int i=0;i<3;++i){const I a=t[i]-clamp(t[i],I(n.lo[i]),I(n.hi[i]));z+=a*a;}
        return z;
    }
    void query(int id,I lb,V t,I& e,uint32_t& key,TreeLog& l) const {
        const auto& n=nd[id];
        if(lb>e||(lb==e&&n.maxkey<=key)){++l.cut;return;}
        if(n.left<0){
            for(int i=n.s;i<n.e;++i){
                ++l.points;I f=0;
                for(int d=0;d<3;++d){const I a=t[d]-p[i].pos[d];f+=a*a;}
                const uint32_t k=p[i].key;
                if(f<e||(f==e&&k>key)){e=f;key=k;}
            }
            return;
        }
        I a=bound(t,nd[n.left],l),b=bound(t,nd[n.right],l);
        int x=n.left,y=n.right;
        if(a>b||(a==b&&nd[x].maxkey<nd[y].maxkey)){swap(x,y);swap(a,b);}
        query(x,a,t,e,key,l);query(y,b,t,e,key,l);
    }
public:
    uint64_t raw=0,slab_points=0;
    int q;
    explicit Lattice(const T& t,int q):q(q){
        assert(1<=q&&q<=30);
        uint64_t size=1;for(int i=1;i<=5;++i)size=size*(q+i)/i;
        p.reserve(size);
        W w{};
        auto enum_pt=[&](auto&& self,int i,int rem,V cur)->void {
            if(i==5){
                w[i]=rem;auto z=madd(cur,t[5],rem);
                p.push_back({{int32_t(z[0]),int32_t(z[1]),int32_t(z[2])},key(w)});return;
            }
            for(int d=0;d<=rem;++d,cur=madd(cur,t[i],1)){w[i]=d;self(self,i+1,rem-d,cur);}
        };
        enum_pt(enum_pt,0,q,{});
        raw=p.size();assert(raw==size);
        // Dedup preserves the original-index global lexicographic tie.
        sort(p.begin(),p.end(),[](const Point& a,const Point& b){return a.pos!=b.pos?a.pos<b.pos:a.key>b.key;});
        p.erase(unique(p.begin(),p.end(),[](const Point&a,const Point&b){return a.pos==b.pos;}),p.end());
        size_t cap=1;while(cap*Leaf<p.size())cap*=2;
        nd.reserve(2*cap-1);const int root=make(0,int(p.size()));assert(root==0);
    }
    size_t distinct()const{return p.size();}
    size_t nodes()const{return nd.size();}
    size_t bytes()const{return p.capacity()*sizeof(Point)+nd.capacity()*sizeof(Node);}
    Ans solve(const T& t,V g,TreeLog& l)const {
        auto a=initial(t,g,q);I e=a.e;uint32_t w=key(a.w);
        const V at=mul(g,q);
        query(0,bound(at,nd[0],l),at,e,w,l);
        auto out=Ans{e,fromkey(w)};
        assert(out.e==check(t,g,q,out.w));return out;
    }
};
inline Ans brute(const T&t,V g,int q){
    W w{};Ans sol;
    // Separate raw six-weight enumeration, no bbox, quotient, or slab.
    auto rec=[&](auto&& self,int i,int rem,V cur)->void {
        if(i==5){w[i]=rem;offer(sol,err(madd(cur,t[5],rem)),w);return;}
        for(int d=0;d<=rem;++d){w[i]=d;self(self,i+1,rem-d,madd(cur,t[i],d));}
    };
    rec(rec,0,q,mul(g,-q));return sol;
}
} // namespace k6

#include <bits/stdc++.h>
namespace path6 {
using namespace std;
using W=array<int,6>;
constexpr int N=20,L=N*N,Q=30;
using Edge=pair<int,int>;
using Walls=array<bitset<L>,L>; // true means connected
inline int row(int c){return c/N;}
inline int col(int c){return c%N;}
inline bool adjacent(int a,int b){return a>=0&&a<L&&b>=0&&b<L&&abs(row(a)-row(b))+abs(col(a)-col(b))==1;}
struct Layout {int spine;vector<vector<int>> branch;};
inline int lane_count(int x,int q){
    int z=0;for(int w:{x,N-1-x})if(w)z+=N/((q+w-1)/w);
    return z;
}
inline Layout layout(int s,int q){
    Layout g{s,{}};
    for(int dir:{-1,+1}){
        const int w=dir<0?s:N-1-s;
        if(!w)continue;
        const int band=(q+w-1)/w;
        for(int r=0;r+band<=N;r+=band){
            vector<int> p;
            for(int i=0;i<band&&int(p.size())<q;++i)
                for(int j=0;j<w&&int(p.size())<q;++j) {
                    const int depth=i%2?w-j:j+1;
                    p.push_back((r+i)*N+s+dir*depth);
                }
            g.branch.push_back(move(p));
        }
    }
    assert(int(g.branch.size())==lane_count(s,q));
    return g;
}
inline Walls initial(const Layout& g,int q){
    Walls a{};
    array<int,L> seen{};
    auto add=[&](int u,int v){assert(adjacent(u,v)&&!a[u][v]);a[u][v]=a[v][u]=true;};
    for(int y=0;y<N;++y){const int s=y*N+g.spine;seen[s]=1;if(y)add(s-N,s);}
    for(auto& p:g.branch){
        assert(int(p.size())==q&&adjacent(p[0],row(p[0])*N+g.spine));
        for(int j=0;j<q;++j){const int u=p[j];assert(0<=u&&u<L&&!seen[u]);seen[u]=1;if(j)add(p[j-1],u);}
    }
    assert(accumulate(seen.begin(),seen.end(),0)==N+int(g.branch.size())*q);
    return a;
}
struct Op {int mode,site,extra;}; // add(tube), deliver(), toggle(neighbor)
struct Counts {
    int pulls=0,injects=0,pieces=0,cuts=0,detach=0,wrap=0,left=0,active=0,requested=0,
        used_colors=0,remainder_colors=0,delta=0,full_batches=0,draw_color_count=0,imbalance=0;
};
struct Render {vector<Op> op;Counts st;};
inline Render render(const Layout& g,const vector<W>& targets){
    const int H=int(targets.size());assert(g.branch.size()==12&&H>=1);
    W need{};
    int M=0,S=0;for(auto& w:targets){
        assert(accumulate(w.begin(),w.end(),0)==Q);
        int k=0;for(int d:w){assert(d>=0);k+=d>0;}
        if(k==1)continue;
        ++M;S+=k;
        for(int i=0;i<6;++i)need[i]+=w[i];
    }
    Render z;auto& n=z.st;
    n.requested=H;n.active=M;n.draw_color_count=S;
    for(int v:need){
        n.used_colors+=v>0;n.remainder_colors+=v%Q>0;n.delta+=v%Q;n.full_batches+=v/Q;
    }
    assert(n.delta%Q==0);n.delta/=Q;
    const int a=n.used_colors,r=n.remainder_colors,delta=n.delta,G=n.full_batches;
    assert(G==M-delta&&r<=a);const int B=G+r;
    int tot=0;
    struct State{int head=0;bool loaded=false;};
    array<State,12> stock{};
    array<int,6> id{};
    const int at=g.spine;
    const auto gate=[&](int lane){const int p=g.branch[lane][0];return row(p)*N+g.spine;};
    auto add=[&](int p,int c){z.op.push_back({1,p,c});++n.injects;};
    auto close=[&](int p,int t){assert(adjacent(p,t));z.op.push_back({4,p,t});};
    for(auto& w:targets){
        auto pure=find(w.begin(),w.end(),Q);
        vector<int> release;
        if(pure!=w.end())add(at,int(pure-w.begin()));
        else for(int c=0;c<6;++c){
            int want=w[c];
            while(want>0) {
                const int lane=2*c+id[c];const auto& p=g.branch[lane];auto& s=stock[lane];
                if(!s.loaded){assert(!s.head);s.loaded=true;add(p.back(),c);}
                const int quota=Q-s.head,insert=min(quota,want),tail=s.head+insert;
                if(tail<Q){close(p[tail-1],p[tail]);++n.cuts;}
                close(s.head?p[s.head-1]:gate(lane),p[s.head]);++n.pieces;
                need[c]-=insert;want-=insert;s.head=tail;
                if(tail==Q){
                    s={};id[c]^=1;
                    if(need[c]>0)release.push_back(lane);
                }
                if(want>0){++n.wrap;assert(tail==Q);}
            }
        }
        ++n.pulls;z.op.push_back({2,at,0});
        // Exhausted branches are not empty until delivery.
        for(int j:release){close(gate(j),g.branch[j][0]);++n.detach;}
    }
    assert(all_of(need.begin(),need.end(),[](int n){return n==0;}));
    n.left=Q*(n.injects-H);n.imbalance=2*r-delta-a;
    assert(n.injects==H-M+B&&n.cuts==n.pieces-G&&n.detach==B-a&&n.pieces==S+n.wrap&&n.wrap<=G);
    const int actual=H+n.injects+2*n.pieces-G+B-a;
    assert(actual==2*H+2*n.pieces+n.imbalance&&actual==int(z.op.size()));
    assert(n.injects<=H+5&&actual<=16*H+6);
    if(r>0)assert(actual<=16*H+3);else assert(actual<=16*H);
    return z;
}
// Independent, exact physical replay. No layer head/queue/tube-state information from render.
struct Well{int rep,size;};
class Sim {
    Walls a;
    array<W,L> mass{};
    Well well(int s)const{
        bitset<L> seen;array<int,L> fifo;int l=0,r=0;seen[s]=true;fifo[r++]=s;
        int rep=s;
        while(l<r){
            const int v=fifo[l++];rep=min(rep,v);
            for(int d:{-N,-1,1,N}){
                const int u=v+d;
                if(adjacent(u,v)&&a[u][v]&&!seen[u]){seen[u]=true;fifo[r++]=u;}
            }
        }
        return {rep,r};
    }
    static int vol(const W& p){return accumulate(p.begin(),p.end(),0);}
public:
    explicit Sim(Walls a):a(move(a)){}
    void play(const vector<Op>& o,const vector<W>& target,int T,int want_left){
        assert(o.size()<=size_t(T));size_t deliver=0;
        for(auto [t,p,q]:o){
            assert(0<=p&&p<L);
            Well x=well(p);W cx=mass[x.rep];
            if(t==1){
                assert(0<=q&&q<6&&vol(cx)+Q<=Q*x.size);
                mass[x.rep][q]+=Q;
            }else if(t==2){
                assert(deliver<target.size()&&vol(cx)==Q&&cx==target[deliver++]);
                mass[x.rep]={};
            }else{
                assert(t==4&&adjacent(p,q));
                if(a[p][q]){
                    const int full=x.size;
                    a[p][q]=a[q][p]=false;
                    auto y=well(p),z=well(q);
                    // The layout graph is a forest and the toggled edge must split.
                    assert(y.rep!=z.rep&&y.size+z.size==full);
                    mass[x.rep]={};
                    for(int i=0;i<6;++i){
                        assert(cx[i]*y.size%full==0); // exact q-dose allocation in this stress family
                        mass[y.rep][i]=cx[i]*y.size/full;
                        mass[z.rep][i]=cx[i]-mass[y.rep][i];
                    }
                }else{
                    const auto y=well(q);
                    assert(x.rep!=y.rep);
                    a[p][q]=a[q][p]=true;
                    const auto z=well(p);
                    assert(z.rep==min(x.rep,y.rep)&&z.size==x.size+y.size);
                    for(int i=0;i<6;++i)cx[i]+=mass[y.rep][i];
                    mass[x.rep]={};mass[y.rep]={};mass[z.rep]=cx;
                    assert(vol(cx)<=z.size*Q);
                }
            }
        }
        assert(deliver==target.size());
        int residual=0;for(auto& x:mass)residual+=vol(x);
        assert(residual==want_left);
    }
};
} // namespace path6

using namespace std;
using namespace k6;
static void header(){
    cout<<"cohort\tcase\tq\ttargets\traw_points\tdistinct_points\tnodes\tpoint_bytes\tbuild_box_scan\tplane_outer\tplane_slabs\tplane_sqrt\tplane_z\tline_tests\tline_eval\tplane_leaf\ttree_boxes\ttree_cuts\ttree_leaf\tmax_plane_leaf\tmax_tree_leaf\tcheaper_vs_K5_support\n";
}
static void match(string cohort,string tag,int q,const T&t,const vector<V>& g,bool test_all){
    auto p=prepare_plane(t);Lattice table(t,q);
    PlaneLog a;TreeLog b;
    uint64_t mp=0,mb=0;
    for(const auto x:g){
        const uint64_t u=a.points,v=b.points;
        auto z=plane(t,p,x,q,a),w=table.solve(t,x,b);
        assert(z==w);
        if(test_all)assert(brute(t,x,q)==z);
        mp=max(mp,a.points-u);mb=max(mb,b.points-v);
    }
    cout<<cohort<<'\t'<<tag<<'\t'<<q<<'\t'<<g.size()<<'\t'<<table.raw<<'\t'<<table.distinct()<<'\t'<<table.nodes()<<'\t'<<table.bytes()<<'\t'<<table.slab_points<<'\t'
        <<a.outer<<'\t'<<a.slab<<'\t'<<a.root<<'\t'<<a.z<<'\t'<<a.line<<'\t'<<a.line_eval<<'\t'<<a.points<<'\t'<<b.boxes<<'\t'<<b.cut<<'\t'
        <<b.points<<'\t'<<mp<<'\t'<<mb<<"\tNA\n";
}
static void toy(){
    header();
    mt19937 rng(604830u);
    auto u=[&](int n)->int{return rng()%n;};
    for(int i=0;i<200;++i){
        auto r=I(rng())*1000000+int(rng()%10000);
        J x=J(r)*r+u(100);
        assert(floor_sqrt(x)==r);assert(floor_sqrt(J(r)*r-1)==r-1);
        const int c=u(201)-100,d=u(99)+1;
        const I f=floordiv(c,d),z=ceildiv(c,d);
        assert(f*d<=c&&c<(f+1)*d&&(z-1)*d<c&&c<=z*d);
    }
    for(int i=0;i<120;++i){
        int q=1+i%8;
        T t;vector<V> x(2);
        for(auto& v:t)for(auto& y:v)y=u(1+i%17);
        for(auto& v:x)for(auto& y:v)y=u(22); // includes points outside convex hull
        if(i%6==0)for(auto& v:t)v={v[0],2*v[0],3*v[0]};
        if(i%6==1)for(auto& v:t)v[2]=0;
        if(i%6==2)t.fill(t[0]);
        if(i%6==3)t[3]=t[4]=t[5];
        match("small",to_string(i),q,t,x,true);
    }
    for(int i=0;i<6;++i){
        T t;vector<V> x;
        for(auto& v:t)for(auto& y:v)y=u(100001);
        if(i==0){
            t={V{30,0,0},V{930,0,0},V{0,30,0},V{0,930,0},V{0,0,30},V{0,0,930}};
            x={{160,160,160}};
            assert((brute(t,x[0],30)==Ans{0,W{5,5,5,5,5,5}}));
        }else if(i==1){t.fill({34567,67890,0});x={{34567,67890,0},{50000,50000,50000}};}
        else if(i==2){for(int f=0;f<6;++f)t[f]={20000*f,3000*f,0};x={{40000,6000,0},{81500,90100,100000}};}
        else if(i==3){for(auto& v:t)v[2]=55555;x={{45000,55000,55555},{0,100000,55555}};}
        else if(i==4){t[1]=t[0];t[3]=t[2];t[5]=t[4];x={{0,0,0},{100000,100000,100000}};}
        else x={{50000,50000,50000},{99999,0,1}};
        match("q30-synth",to_string(i),30,t,x,true);
    }
}
static void phys(){
    auto g=path6::layout(3,30);assert(g.branch.size()==12);
    assert(path6::layout(4,30).branch.size()==12);
    int bound31=0;for(int x=0;x<20;++x)bound31=max(bound31,path6::lane_count(x,31));assert(bound31==11);
    cout<<"mode\tH\tops\tinjects\twrap\tpieces\tcuts\tdetach\tleft\n";
    mt19937 rng(640300);
    int repeats=0;
    for(int i=0;i<17;++i){
        int H=(i<4)?1000:24;
        vector<W> req(H);
        for(int j=0;j<H;++j){
            auto& w=req[j];w.fill(0);
            if(i==0){w[j%6]=30;}
            if(i==1){w.fill(5);}
            if(i==2){if(j==0)w.fill(5);else{w.fill(1);w[(j-1)%6]+=24;}}
            if(i>=3){
                if(i==3&&j%7==0){w[j%6]=30;continue;}
                for(int k=0;k<30;++k)++w[rng()%6];
            }
        }
        auto x=path6::render(g,req);
        if(i==2)assert(x.st.wrap>800&&x.st.left>0);
        if(i==1)assert(x.st.wrap==0&&x.st.active==1000);
        path6::Sim sim(path6::initial(g,30));
        sim.play(x.op,req,i<4?16006:16*H+6,x.st.left);
        ++repeats;
        auto n=x.st;
        cout<<i<<'\t'<<H<<'\t'<<x.op.size()<<'\t'<<n.injects<<'\t'<<n.wrap<<'\t'<<n.pieces<<'\t'<<n.cuts<<'\t'<<n.detach<<'\t'<<n.left<<'\n';
    }
    assert(repeats==17);
}
static void generated(int argc,char** argv){
    header();
    for(int j=2;j<argc;++j){
        ifstream in(argv[j]);
        int n,k,h,t,c;in>>n>>k>>h>>t>>c;
        assert(n==20&&k==6&&h==1000&&t==16006);
        auto read=[&](){V v;for(auto& a:v){string s;in>>s;size_t dot=s.find('.');assert(dot!=string::npos&&s.size()-dot-1==5);
                a=stoll(s.substr(0,dot))*100000+stoll(s.substr(dot+1));assert(0<=a&&a<=100000);}return v;};
        T u;for(auto& e:u)e=read();
        vector<V> x(12);for(auto& v:x)v=read();
        match("generated",to_string(j-2),30,u,x,true);
    }
}
int main(int argc,char** argv){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    assert(argc>=2);
    string s=argv[1];
    if(s=="toy")toy();
    else if(s=="geometry")phys();
    else if(s=="generated"&&argc>2)generated(argc,argv);
    else return 2;
}
