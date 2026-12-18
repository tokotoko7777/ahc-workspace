#pragma GCC optimize("O3")
#include "kernel.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <tuple>
#include <vector>
using namespace std;
using namespace ahc_ordinal_gradient;
struct RNG{
    uint64_t x;
    uint64_t gen(){x^=x>>12;x^=x<<25;x^=x>>27;return x*2685821657736338717ULL;}
    int in(int a,int b){return a+gen()%(b-a+1);}
    float f(){return float((gen()>>40)&16777215)/16777216.f;}
};
uint64_t clock_cpu(){
    timespec q;const auto k=clock_gettime(CLOCK_THREAD_CPUTIME_ID,&q);assert(k==0);
    return UINT64_C(1000000000)*q.tv_sec+q.tv_nsec;
}
bool same(float x,float y){return bit_cast<unsigned>(x)==bit_cast<unsigned>(y);}
void check_vec(const vector<V>& a,const vector<V>& b){
    assert(a.size()==b.size());
    for(unsigned i=0;i<a.size();++i)for(int j=0;j<2;++j)assert(same(a[i][j],b[i][j]));
}
void qa(){
    RNG r{0x89436c6467e008fa};
    for(int t=0;t<2200;++t){
        int n=r.in(2,35),cnt=r.in(1,250),M=r.in(1,500);
        vector<V> x(n);
        vector<E> e,q;
        for(auto& p:x)for(auto& a:p){
            if(t%3==0)a=float(r.in(-30,30))/64.f;
            else a=float(r.in(-65,60))/47.f;
        }
        for(int i=0;i<cnt;++i){
            auto a=r.in(0,n-1),b=r.in(0,n-1);
            if(t%11!=0&&a==b)b=(b+1)%n;
            e.emplace_back(a,b); // deliberately include duplicates and zeros
        }
        for(int i=0;i<M;++i)q.emplace_back(r.in(0,cnt-1),r.in(0,cnt-1));
        Scratch base(n,cnt),lazy(n,cnt),sparse(n,cnt),hybrid(n,cnt);
        for(int step=0;step<5;++step){
            base.calc(x,e,q,Mode::Eager);
            lazy.calc(x,e,q,Mode::Lazy);
            sparse.calc(x,e,q,Mode::Sparse);
            hybrid.calc(x,e,q,Mode::Hybrid);
            for(const auto* a:{&lazy,&sparse,&hybrid}){
                check_vec(base.force(),a->force());
                for(int i=0;i<cnt;++i)assert(same(base.delta()[i],a->delta()[i]));
            }
            for(auto& y:x){y[0]+=r.f()*.5f-.25f;y[1]+=r.f()*.5f-.25f;}
        }
    }
    cout<<"qa 2200 systems 11000 exact gradient/accumulation replays\n";
}
struct Geometry {
    vector<V> lo,hi;
    vector<E> edges,cmp;
    vector<float> prec;
    int n=0,L=0,Q=0,kind=0;
    Geometry(uint64_t z,int kind,int n,int L,int Q):lo(n),hi(n),prec(n),n(n),L(L),Q(Q),kind(kind){
        RNG r{z};
        vector<array<int,2>> x(n),c(n);
        auto sq=[](int a){return a*a;};
        for(int i=0;i<n;++i){
            const int h=i%5;
            if(kind==0||kind==2)x[i]={r.in(0,10000),r.in(0,10000)};
            if(kind==1)x[i]={(h%3)*3200+r.in(100,2700),(h/3)*4600+r.in(100,3500)};
            if(kind==3){
                x[i]={r.in(0,10000),r.in(0,10000)};
                if(i%3==0)x[i][1]=4500+r.in(-1100,1100);
            }
            const int w=kind==2?r.in(10,630):kind==3?r.in(900,3300):r.in(15,2500);
            for(int j=0;j<2;++j){
                const int hi0=min(10000,x[i][j]+r.in(0,w)),lo0=max(0,hi0-w);
                hi[i][j]=hi0/2000.0f;
                lo[i][j]=lo0/2000.0f;
                c[i][j]=(hi0+lo0)/2;
            }
        }
        vector<int> cache(n*n,-1),deg(n);
        auto intern=[&](int a,int b){
            if(a>b)swap(a,b);const int key=a*n+b;
            if(cache[key]<0){cache[key]=edges.size();edges.emplace_back(a,b);}
            return cache[key];
        };
        auto ground=[&](int a,int b){
            const int sq=sqdist(x[a],x[b]);
            return int(sqrt(double(sq)));
        };
        for(int i=0;i<Q;++i){
            const int u=r.in(0,n-1);vector<pair<int,int>> near;
            for(int j=0;j<n;++j)if(j!=u)
                near.emplace_back(sq(c[j][0]-c[u][0])+sq(c[j][1]-c[u][1])+r.in(0,170000),j);
            const int k=min<int>(near.size(),2*L);
            partial_sort(near.begin(),near.begin()+k,near.end());near.resize(k);
            vector<int> v{u};
            for(int j=0;j<L-1;++j){
                int w=r.in(j,k-1);swap(near[j],near[w]);v.push_back(near[j].second);
            }
            sort(v.begin(),v.end());
            vector<int> p(L,-1);vector<pair<int,int>> D(L,{INT32_MAX,INT32_MAX});D[0]={0,0};
            vector<unsigned char> marked(L);
            vector<vector<int>> T(L);vector<vector<char>> mst(L,vector<char>(L));
            for(int a=0;a<L;++a){
                int b=-1;
                for(int j=0;j<L;++j)if(!marked[j]&&(b<0||D[j]<D[b]))b=j;
                assert(b>=0);marked[b]=1;
                if(p[b]>=0){T[b].push_back(p[b]);T[p[b]].push_back(b);mst[b][p[b]]=mst[p[b]][b]=1;}
                for(int j=0;j<L;++j)if(!marked[j]){
                    const auto [x,y]=minmax(v[b],v[j]);const int key=x*n+y;
                    const auto z=pair{ground(x,y),key};if(z<D[j])D[j]=z,p[j]=b;
                }
            }
            for(int i=0;i<L;++i)for(int j=i+1;j<L;++j)if(!mst[i][j]){
                const int a=intern(v[i],v[j]);
                auto go=[&](auto&& self,int u,int from)->bool{
                    if(u==j)return true;
                    for(int x:T[u])if(x!=from&&self(self,x,u)){
                        const int b=intern(v[u],v[x]);
                        cmp.emplace_back(a,b);return true;
                    }
                    return false;
                };
                assert(go(go,i,-1));
            }
        }
        sort(cmp.begin(),cmp.end());cmp.erase(unique(cmp.begin(),cmp.end()),cmp.end());
        for(auto [u,v]:cmp){
            auto [a,b]=edges[u];auto [c,d]=edges[v];++deg[a];++deg[b];++deg[c];++deg[d];
        }
        for(int i=0;i<n;++i)prec[i]=.017f*__builtin_sqrtf(float(deg[i]));
    }
    static int sqdist(const array<int,2>&a,const array<int,2>&b){
        const int x=a[0]-b[0],y=a[1]-b[1];return x*x+y*y;
    }
};
struct Result{
    vector<V> x;
    uint64_t time=0,roots=0,active=0,needed=0,hash=0;
};
Result run(const Geometry& g,Mode mode,int R,int S,uint64_t seed){
    const int n=g.n,m=g.edges.size();
    Scratch s(n,m);RNG r{seed};Result output;output.x.reserve(R*n);
    vector<V> x(n),anchor(n),v(n),sq(n);
    const auto t=clock_cpu();
    for(int p=0;p<R;++p){
        for(int i=0;i<n;++i)for(int k=0;k<2;++k){
            anchor[i][k]=g.lo[i][k]+(g.hi[i][k]-g.lo[i][k])*r.f();
            x[i][k]=anchor[i][k];
        }
        fill(v.begin(),v.end(),V{});fill(sq.begin(),sq.end(),V{});
        for(int i=0;i<S;++i){
            const auto w=s.calc(x,g.edges,g.cmp,mode);
            output.roots+=w.square_roots;output.active+=w.nonzero;output.needed+=w.needed;
            const auto& force=s.force();
            const float eta=.021f*(1.0f-.71f*i/S);
            for(int t=0;t<n;++t)for(int k=0;k<2;++k){
                float span=g.hi[t][k]-g.lo[t][k];if(span<.12f)span=.12f;
                const float f=force[t][k]+g.prec[t]*(x[t][k]-anchor[t][k])/(span*span);
                v[t][k]=.84f*v[t][k]+.16f*f;
                sq[t][k]=.96f*sq[t][k]+.04f*f*f;
                const float a=x[t][k]-eta*v[t][k]/(.00001f+__builtin_sqrtf(sq[t][k]));
                x[t][k]=a<g.lo[t][k]?g.lo[t][k]:a>g.hi[t][k]?g.hi[t][k]:a;
            }
            for(const auto u:{0,17,n-1})for(float q:x[u])
                output.hash=(output.hash^bit_cast<unsigned>(q))*0x11c9dc5caedce29bULL;
        }
        output.x.insert(output.x.end(),x.begin(),x.end());
    }
    output.time=clock_cpu()-t;
    return output;
}
vector<E> downstream(const Geometry& g,const Result& r){
    const int n=g.n,ps=int(r.x.size())/n;assert(ps*n==int(r.x.size()));
    vector<array<int,2>> integer;integer.reserve(r.x.size());
    for(auto x:r.x)integer.push_back({int(lround(x[0]*2000.f)),int(lround(x[1]*2000.f))});
    vector<E> all;
    for(int from=0;from<n;from+=17){
        const int after=min(n,from+17),n0=after-from;
        vector<float> w(n0*n0);
        for(int u=from;u<after;++u)for(int v=u+1;v<after;++v){
            float e=0;
            for(int i=0;i<ps;++i){
                const auto a=integer[i*n+u],b=integer[i*n+v];
                const int x=a[0]-b[0],y=a[1]-b[1];
                e+=__builtin_sqrtf(float(x*x+y*y));
            }
            w[(u-from)*n0+v-from]=w[(v-from)*n0+u-from]=e/ps;
        }
        vector<char> seen(n0);
        vector<float> key(n0,1e30f);key[0]=0;
        vector<int> parent(n0,-1);
        for(int k=0;k<n0;++k){
            int j=-1;
            for(int u=0;u<n0;++u)if(!seen[u]&&(j<0||key[u]<key[j]))j=u;
            seen[j]=1;
            if(parent[j]>=0){int a=from+j,b=from+parent[j];all.emplace_back(min(a,b),max(a,b));}
            for(int q=0;q<n0;++q)if(!seen[q]&&w[j*n0+q]<key[q])key[q]=w[j*n0+q],parent[q]=j;
        }
    }
    return all;
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    constexpr int R=8,S=60,Nsc=16;
    uint64_t seed=0x048e7fe36bde3331ULL;
    for(int a=0;a<Nsc;++a){
        const int n=(a%4==0?160:a%4==1?500:800),L=3+(a*5)%13,
                  q=(n==160?120:n==500?260:400);
        Geometry g(seed+a*0x9e3779b97f4a7c15ULL,a/4,n,L,q);
        array<Result,4> v;
        for(int i=0;i<4;++i){
            const int u=(i+a)%4;v[u]=run(g,static_cast<Mode>(u),R,S,seed^a);
        }
        for(int j=1;j<4;++j){
            assert(v[j].hash==v[0].hash&&v[j].active==v[0].active);
            check_vec(v[0].x,v[j].x);
            const auto t0=downstream(g,v[0]),t1=downstream(g,v[j]);
            assert(t0==t1);
        }
        cout<<"scene "<<a<<' '<<n<<' '<<L<<' '<<q<<' '<<g.edges.size()<<' '<<g.cmp.size()<<'\n';
        for(int j=0;j<4;++j){
            const auto& r=v[j];
            cout<<"arm "<<j<<' '<<r.time<<' '<<r.roots<<' '<<r.active<<' '<<r.needed<<' '
                <<r.hash<<' '<<r.x.size()<<'\n';
        }
    }
}
