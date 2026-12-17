#pragma once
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
inline uint64_t charge(const PlaneLog& l){return l.outer+l.z+l.line_eval+l.points;}
template<class Continue>
optional<Ans> plane_guarded(const T& t,const Axis& h,V g,int q,PlaneLog& log,Continue keep){
    if(!keep(log))return nullopt;
    assert(1<=q&&q<=30);
    auto best=initial(t,g,q);
    const V d=mul(minusv(t[h.im],g),q);
    I plane_best=-1,width=0;
    const I nd=dot(h.n,d);
    for(int x=0;x<=q;++x){
        const V dx=madd(d,h.a,x);const I n0=nd+h.na*x;
        for(int y=0;y<=q-x;++y){
            if(!(log.outer&15U)&&!keep(log))return nullopt;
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
    if(!keep(log))return nullopt;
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
