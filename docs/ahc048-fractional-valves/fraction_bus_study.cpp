#pragma GCC optimize("O3")
#include <bits/stdc++.h>
using namespace std;
#ifndef AHC048_MIRROR
#define AHC048_MIRROR 0
#endif
bool arrangement(int n,int bands){
    return AHC048_MIRROR?5*((bands+1)/2)<=n:3*bands<=n;
}
using C=array<double,3>;
using Clock=chrono::steady_clock;
struct Recipe {
    float x,y,z;
    uint64_t lo=0,hi=0;
    array<uint8_t,10> ids{};
    int serial=0;
    float get(int k)const{return k==0?x:(k==1?y:z);}
};
struct Tree {
    struct Node{int l,r,a=-1,b=-1;array<float,3> lo{},hi{};};
    vector<Node> node;
    vector<Recipe>& source;
    explicit Tree(vector<Recipe>& points):source(points){node.reserve(points.size()/5+3);build(0,points.size());}
    int build(int l,int r){
        const int index=node.size();Node u{l,r};
        for(int k=0;k<3;++k){u.lo[k]=FLT_MAX;u.hi[k]=-FLT_MAX;}
        for(int i=l;i<r;++i)for(int k=0;k<3;++k){u.lo[k]=min(u.lo[k],source[i].get(k));u.hi[k]=max(u.hi[k],source[i].get(k));}
        node.push_back(u);
        if(r-l>16){
            int k=0;for(int i=1;i<3;++i)if(u.hi[i]-u.lo[i]>u.hi[k]-u.lo[k])k=i;
            const int m=(l+r)/2;
            nth_element(source.begin()+l,source.begin()+m,source.begin()+r,[&](const Recipe& a,const Recipe& b){
                return a.get(k)<b.get(k)||(a.get(k)==b.get(k)&&a.serial<b.serial);
            });
            const int a=build(l,m),b=build(m,r);node[index].a=a;node[index].b=b;
        }
        return index;
    }
    float bound(const array<float,3>& p,int id)const{
        const auto& r=node[id];float z=0;
        for(int k=0;k<3;++k){
            float d=p[k]<r.lo[k]?r.lo[k]-p[k]:(p[k]>r.hi[k]?p[k]-r.hi[k]:0);
            z+=d*d;
        }
        return z;
    }
    void query(const array<float,3>& p,int id,uint64_t a,uint64_t b,uint64_t ga,uint64_t gb,double& e,int& best)const{
        const auto& u=node[id];
        if(u.a<0)for(int j=u.l;j<u.r;++j){
            const auto& r=source[j];
            const float x=r.x-p[0],y=r.y-p[1],z=r.z-p[2];const float d=x*x+y*y+z*z;
            if(d>e||(d==e&&(best<0||r.serial>=source[best].serial))||((a-r.lo)&ga)!=ga||((b-r.hi)&gb)!=gb)continue;
            e=d;best=j;
        }else{
            const float x=bound(p,u.a),y=bound(p,u.b);
            const int f=x<=y?u.a:u.b,g=x<=y?u.b:u.a;
            if(min(x,y)<=e)query(p,f,a,b,ga,gb,e,best);
            if(max(x,y)<=e)query(p,g,a,b,ga,gb,e,best);
        }
    }
};
struct Plate {
    int N=20,K,H,T,D,q,bands,per;
    vector<C> tube,target;
    vector<vector<int>> horiz,vert;
    vector<int> count,ready;
    vector<bool> awake;
    vector<array<int,5>> ops;
    vector<array<uint8_t,10>> recipes;
    int pours=0,used=0;
    int donor(int j)const{
        const int b=j/per;
        return AHC048_MIRROR?5*(b/2)+(b%2?4:0):3*b;
    }
    int valve(int j)const{
        const int b=j/per;
        return AHC048_MIRROR?5*(b/2)+(b%2?3:1):3*b+1;
    }
    int bus(int j)const{return AHC048_MIRROR?5*((j/per)/2)+2:3*(j/per)+2;}
    int left(int j)const{return 1+q*(j%per);}
    void pour(int r,int c,int k){ops.push_back({1,r,c,k,0});++pours;}
    void edge(int r,int c,int y,int x){ops.push_back({4,r,c,y,x});}
    void serve(){ops.push_back({2,2,0,0,0});}
    void emit(){
        horiz.assign(N,vector<int>(N-1,1));vert.assign(N-1,vector<int>(N,1));
        for(int r=0;r<N-1;++r)vert[r][0]=0;
        for(int g=0;g<bands;++g){
            const int r=bus(g*per);
            fill(horiz[r].begin(),horiz[r].end(),0);
        }
        for(int j=0;j<K;++j)if(count[j]){
            ++used;
            const int r=donor(j),l=left(j);
            for(int d=0;d<q;++d){if(d)horiz[r][l+d-1]=0;vert[min(r,valve(j))][l+d]=0;}
        }
        ready.assign(K,q);awake.assign(K,false);
        vector<int> remaining=count;
        for(int t=0;t<H;++t){
            const auto r=recipes[t];
            if(r[0]==255){
                pour(2,0,r[1]);serve();continue;
            }
            vector<pair<int,int>> links;
            for(int j=0;j<q;++j){
                int k=r[j],v=valve(k),z=left(k);
                if(!awake[k]){
                    awake[k]=true;
                    pour(donor(k),z,k);pour(donor(k),z,k);
                    for(int i=0;i<q;++i)edge(donor(k),z+i,v,z+i);
                }
                assert(ready[k]>0);const int a=z+q-ready[k];--ready[k];--remaining[k];
                edge(v,a,bus(k),a);links.push_back({k,a});
            }
            serve();
            for(auto [k,x]:links)edge(valve(k),x,bus(k),x);
            int prev=-1;
            for(auto [k,x]:links)if(k!=prev){
                if(ready[k]==0){
                    if(remaining[k]>0){
                        const int r=donor(k),v=valve(k),z=left(k);
                        for(int j=0;j<q;++j)edge(r,z+j,v,z+j);
                        pour(r,z,k);
                        for(int j=0;j<q;++j)edge(r,z+j,v,z+j);
                    }
                    ready[k]=q;
                }
                prev=k;
            }
        }
    }
    long long solve(int z,Clock::time_point stop,bool use_kd=true){
        q=z;per=(N-1)/q;if(!per)return LLONG_MAX;
        bands=(K+per-1)/per;
        if(!arrangement(N,bands))return LLONG_MAX;
        long long combos=1;
        for(int i=1;i<=q;++i)combos=combos*(K+i-1)/i;
        if(combos>275000)return LLONG_MAX;
        const int dose_bound=(T-2*H-(3*q+3)*K)/(4*q);
        const int nd=min(H,max(0,dose_bound));
        if(nd<=0)return LLONG_MAX;
        vector<Recipe> bank;
        array<uint8_t,10> ids{};vector<int> alloc(K);
        const auto make=[&](auto&& self,int l,int at,C sum,uint64_t lo,uint64_t hi)->void{
            if(at==q){bank.push_back({float(sum[0]/q),float(sum[1]/q),float(sum[2]/q),lo,hi,ids,int(bank.size())});return;}
            for(int j=l;j<K;++j){
                ids[at]=uint8_t(j);
                C a=sum;for(int m=0;m<3;++m)a[m]+=tube[j][m];
                self(self,j,at+1,a,lo+(j<12?(1ULL<<(5*j)):0),hi+(j>=12?(1ULL<<(5*(j-12))):0));
            }
        };
        make(make,0,0,C{},0,0);
        if(Clock::now()>=stop)return LLONG_MAX;
        optional<Tree> tree;
        if(use_kd)tree.emplace(bank);
        double err=0.;
        auto norm=[](C a,C b){double s=0.;for(int j=0;j<3;++j)s+=(a[j]-b[j])*(a[j]-b[j]);return s;};
        vector<int> single(H);vector<double> sd(H);vector<pair<double,int>> difficult;
        for(int i=0;i<H;++i){
            sd[i]=DBL_MAX;for(int j=0;j<K;++j){double v=norm(tube[j],target[i]);if(v<sd[i])sd[i]=v,single[i]=j;}
            difficult.emplace_back(-sd[i],i);
        }
        sort(difficult.begin(),difficult.end());vector<unsigned char> dose(H);
        for(int i=0;i<nd;++i)dose[difficult[i].second]=1;
        ready.assign(K,q);count.assign(K,0);recipes.clear();
        // Generate the lane guard instead of relying on a literal width.
        uint64_t ga=0,gb=0;
        for(int j=0;j<K;++j)if(j<12)ga|=1ULL<<(5*j+4);else gb|=1ULL<<(5*(j-12)+4);
        for(int i=0;i<H;++i){
            if(!(i&15)&&Clock::now()>=stop)return LLONG_MAX;
            double e=sd[i];int best=-1;
            if(dose[i]){
                uint64_t av0=ga,av1=gb;
                for(int j=0;j<K;++j)if(j<12)av0|=uint64_t(ready[j])<<(5*j);else av1|=uint64_t(ready[j])<<(5*(j-12));
                const float x=target[i][0],y=target[i][1],z=target[i][2];
                int j=-1;
                if(tree)tree->query({x,y,z},0,av0,av1,ga,gb,e,best);
                else for(const auto& r:bank){
                    ++j;
                    float dx=r.x-x,dy=r.y-y,dz=r.z-z;
                    float dd=dx*dx+dy*dy+dz*dz;
                    if(dd>=e||((av0-r.lo)&ga)!=ga||((av1-r.hi)&gb)!=gb)continue;
                    e=dd;best=j;
                }
            }
            if(best<0){
                array<uint8_t,10> a{};a[0]=255;a[1]=single[i];recipes.push_back(a);err+=sqrt(sd[i]);
            }else{
                const auto& a=bank[best].ids;recipes.push_back(a);C result{};
                for(int j=0;j<q;++j){
                    int k=a[j];--ready[k];++count[k];
                    for(int m=0;m<3;++m)result[m]+=tube[k][m]/q;
                }
                for(int j=0;j<q;++j)if(!ready[a[j]])ready[a[j]]=q;
                err+=sqrt(norm(result,target[i]));
            }
        }
        emit();assert(int(ops.size())<=T);
        return 1+1LL*D*(pours-H)+llround(1e4*err);
    }
    void print()const{
        for(const auto& z:horiz)for(int j=0;j<int(z.size());++j)cout<<z[j]<<(j+1==int(z.size())?'\n':' ');
        for(const auto& z:vert)for(int j=0;j<int(z.size());++j)cout<<z[j]<<(j+1==int(z.size())?'\n':' ');
        for(auto [op,r,c,k,d]:ops){cout<<op<<' '<<r<<' '<<c;if(op==1)cout<<' '<<k;if(op==4)cout<<' '<<k<<' '<<d;cout<<'\n';}
    }
};
#ifndef AHC048_DOSE_TEST
int main(){
    ios::sync_with_stdio(false); cin.tie(nullptr);
    Plate source;
    if(!(cin>>source.N>>source.K>>source.H>>source.T>>source.D))return 1;
    source.tube.resize(source.K);source.target.resize(source.H);
    for(auto& c:source.tube)for(auto& x:c)cin>>x;
    for(auto& c:source.target)for(auto& x:c)cin>>x;
    const auto stop=Clock::now()+chrono::milliseconds(2150);
    Plate best;long long score=LLONG_MAX;int tried=0;
    for(int q:{4,3,5,6,8,7,9,10,2}){
        if(Clock::now()>=stop)break;
        auto p=source;auto s=p.solve(q,stop);++tried;
        if(s<score)score=s,best=std::move(p);
    }
    if(score==LLONG_MAX)return 8;
    best.print();
    cerr<<"FRACTION "<<best.q<<' '<<best.used<<' '<<best.pours<<' '<<score<<' '<<tried<<'\n';
}
#endif
