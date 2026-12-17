#ifndef AHC022_DIP_MODE
#define AHC022_DIP_MODE 0
#endif
#ifndef AHC022_DIP_MS
#define AHC022_DIP_MS 460
#endif
namespace dipole22 {
using Steady=std::chrono::steady_clock;
struct Layout {
    int L,M;
    std::vector<int> shift,ys,xs;
    std::vector<double> g;
    std::vector<std::vector<double>> column;
    std::vector<std::array<int,4>> near;
    explicit Layout(int n):L(n),M(n*n),shift(M),ys(M),xs(M),g(M),column(M),near(M) {
        std::vector<double> z(M),f(M);
        for(int u=0;u<L;++u)for(int v=0;v<L;++v){
            z[u*L+v]=std::cos(2.0*std::numbers::pi*u*v/L);shift[u*L+v]=(u-v+L)%L;
        }
        for(int k=0;k<L;++k)for(int x=0;x<L;++x){
            double q=0;
            for(int j=0;j<L;++j)if(k||j)q+=z[x*L+j]/(4-2*z[L+k]-2*z[L+j]);
            f[k*L+x]=q;
        }
        for(int y=0;y<L;++y)for(int x=0;x<L;++x){
            const int p=y*L+x;
            double q=0;
            for(int k=0;k<L;++k)q+=z[y*L+k]*f[k*L+x];
            g[p]=q/M;ys[p]=y*L;xs[p]=x;
            near[p]={((y+1)%L)*L+x,((y+L-1)%L)*L+x,ys[p]+(x+1)%L,ys[p]+(x+L-1)%L};
        }
    }
    double G(int p,int q)const{return g[shift[ys[p]+q/L]*L+shift[xs[p]*L+xs[q]]];}
    double resistance(int p,int q)const{return 2*(g[0]-G(p,q));}
    const std::vector<double>& col(int j){
        auto& a=column[j];
        if(a.empty()){a.resize(M);for(int p=0;p<M;++p)a[p]=G(p,j);}
        return a;
    }
    long long energy(const std::vector<int>& a)const{
        long long z=0;
        for(int p=0;p<M;++p)for(int j:{0,2}){const long long b=a[p]-a[near[p][j]];z+=b*b;}
        return z;
    }
};
struct Feature{int a,b,f,d;double rate;};
struct Pair{int i,j,dist;double score=0;std::vector<Feature> offers;};
using Terms=std::vector<std::pair<int,double>>;
struct Rule{Terms term;double old,target,diag;};
struct Shared{int a,b,d;double price,mass=0;std::vector<int> cover;};
struct Board{std::vector<int> t,palette;long long e=0;double ratio=1;};
struct Space{std::vector<double> pair;double debt=0,weakest=0;};
struct Outcome{Board field,scaled;int status=0,edges=0,guards=0;long long oldE=0;double minratio=0,debt_ratio=0;};
static std::vector<Pair> collect(const Layout& h,const std::vector<std::vector<int>>& loc,
        const std::vector<std::pair<int,int>>& exits,const std::vector<std::pair<int,int>>& offs,
        const std::vector<int>& t){
    const int N=loc.size();
    std::vector<Pair> A;
    for(int i=0;i<N;++i)for(int j=0;j<i;++j){
        const int y=abs(exits[i].first-exits[j].first),x=abs(exits[i].second-exits[j].second);
        Pair P{i,j,std::min(y,h.L-y)+std::min(x,h.L-x)};
        for(int f=0;f<int(offs.size());++f){
            int a=loc[i][f],b=loc[j][f];
            if(t[a]<t[b])std::swap(a,b);
            const int d=t[a]-t[b];
            if(!d)continue;
            const auto [u,v]=offs[f];
            const double r=d/std::sqrt(double(10+abs(u)+abs(v)));
            P.score+=r*r;P.offers.push_back({a,b,f,d,r});
        }
        std::sort(P.offers.begin(),P.offers.end(),[](const auto& a,const auto& b){
            return std::pair{-a.rate,a.f}<std::pair{-b.rate,b.f};
        });
        A.push_back(std::move(P));
    }
    return A;
}
static std::vector<Rule> shared(Layout& h,const std::vector<Pair>& pairs,Steady::time_point stop){
    std::unordered_map<int,int> index;
    std::vector<Shared> es;
    std::vector<double> weight;
    std::vector<std::vector<int>> affects(pairs.size());
    int left=0;
    for(int i=0;i<int(pairs.size());++i){
        const auto& p=pairs[i];
        const double w=.33+1/(1+p.score/7000)+(p.dist<=2?.52:0);
        weight.push_back(w);
        if(p.offers.empty())return {};
        ++left;
        for(auto f:p.offers){
            if(f.rate<.87*p.offers.front().rate)break;
            const int key=f.a*h.M+f.b;
            auto [a,added]=index.try_emplace(key,int(es.size()));
            if(added){
                const double r=std::round(h.resistance(f.a,f.b)*1e12)*1e-12;
                es.push_back({f.a,f.b,f.d,1+.6*std::pow(f.d/200.,2)/r});
            }
            auto& off=es[a->second];
            if(!off.cover.empty()&&off.cover.back()==i)continue;
            off.cover.push_back(i);off.mass+=w;affects[i].push_back(a->second);
        }
    }
    std::vector<int> live,version(es.size());
    for(const auto& p:es)live.push_back(p.cover.size());
    using Key=std::tuple<long long,int,int>;
    std::priority_queue<Key> heap;
    auto rank=[&](int e){return std::llround(es[e].mass/es[e].price*1e10);};
    for(int e=0;e<int(es.size());++e)heap.emplace(rank(e),-e,0);
    std::vector<unsigned char> seen(pairs.size()),bought(es.size());
    std::vector<Rule> A;
    while(left){
        if((A.size()&31)==0&&Steady::now()>=stop)return {};
        int e=-1;
        while(!heap.empty()){
            const auto [r,neg,w]=heap.top();heap.pop();const int c=-neg;
            if(w==version[c]&&!bought[c]&&live[c]){e=c;break;}
        }
        if(e<0)return {};
        const auto& p=es[e];bought[e]=1;
        A.push_back({{{p.a,1.},{p.b,-1.}},double(p.d),.85*p.d,h.resistance(p.a,p.b)});
        for(int x:p.cover)if(!seen[x]){
            seen[x]=1;--left;
            for(int f:affects[x])if(!bought[f]){
                es[f].mass-=weight[x];--live[f];++version[f];
                if(live[f])heap.emplace(rank(f),-f,version[f]);
            }
        }
    }
    return A;
}
static double dot(const std::vector<double>& a,const Terms& row){
    double s=0;for(auto [p,b]:row)s+=a[p]*b;return s;
}
static std::optional<std::vector<double>> solve(Layout& h,const std::vector<int>& ref,
         const std::vector<Rule>& rules,int stages,Steady::time_point stop){
    const int n=rules.size(),M=h.M;
    std::vector<double> v(M),l(n);
    std::vector<std::vector<double>> atoms(n);
    for(int turn=0;turn<stages;++turn)for(int k=0;k<n;++k){
        if((k&63)==0&&Steady::now()>=stop)return {};
        const int i=turn&1?n-1-k:k;
        const auto& a=rules[i];
        const double b=std::max(0.,l[i]+(a.target-dot(v,a.term))/a.diag),z=b-l[i];
        if(std::abs(z)<1e-10)continue;
        l[i]=b;
        auto& K=atoms[i];
        if(K.empty()){
            K.resize(M);
            for(auto [j,coef]:a.term){
                const auto& g=h.col(j);
                for(int x=0;x<M;++x)K[x]+=coef*g[x];
            }
        }
        for(int x=0;x<M;++x)v[x]+=z*K[x];
    }
    double gamma=1;
    for(const auto& a:rules)if(const double s=dot(v,a.term);s<a.target)gamma=std::min(gamma,(a.old-a.target)/(a.old-s));
    const double mean=std::accumulate(ref.begin(),ref.end(),0.)/M;
    for(int p=0;p<M;++p){
        const double b=ref[p],d=v[p]+mean-b;
        if(d>0)gamma=std::min(gamma,(1000-b)/d);
        else if(d<0)gamma=std::min(gamma,-b/d);
    }
    double A=0,B=0;
    for(int p=0;p<M;++p)for(int k:{0,2}){
        const int q=h.near[p][k];
        const double b=ref[p]-ref[q],d=v[p]-v[q]-b;
        A+=d*d;B+=b*d;
    }
    if(A>0)gamma=std::min(gamma,-B/A);
    gamma=std::max(0.,gamma);
    for(int p=0;p<M;++p)v[p]=ref[p]+gamma*(v[p]+mean-ref[p]);
    for(const auto& a:rules)if(dot(v,a.term)+1e-7<a.target)return {};
    return v;
}
static Board palette(const Layout& h,const std::vector<char>& fixed,int amp,const std::vector<double>& v){
    Board z;
    for(int k=0;k<17;++k)z.palette.push_back(500+std::lround(amp*(k/8.-1)));
    for(int p=0;p<h.M;++p){
        if(!fixed[p]){z.t.push_back(std::clamp(int(std::lround(v[p])),0,1000));continue;}
        int q=0;
        for(int i=1;i<17;++i)if(std::abs(z.palette[i]-v[p])<std::abs(z.palette[q]-v[p]))q=i;
        z.t.push_back(z.palette[q]);
    }
    for(int r=0;r<65;++r)for(int p=0;p<h.M;++p)if(!fixed[p]){
        int t=2;for(int q:h.near[p])t+=z.t[q];z.t[p]=t/4;
    }
    z.e=h.energy(z.t);return z;
}
static Board scale(const Layout& h,const std::vector<char>& fixed,const std::vector<int>& ref,
                   long long origin,long long target){
    Board B;double best=1e99;
    const double r0=std::sqrt(double(target)/origin);
    std::vector<int> t(h.M);
    for(int i=-30;i<=30;++i){
        const double r=r0+i*.00018;
        if(r<0||r>1)continue;
        for(int p=0;p<h.M;++p)t[p]=500+std::lround((ref[p]-500)*r);
        const long long e=h.energy(t);
        const double d=std::abs(double(e)/target-1);
        if(d<best){best=d;B.t=t;B.e=e;B.ratio=r;}
    }
    for(int p=0;p<h.M;++p)if(fixed[p])B.palette.push_back(B.t[p]);
    std::sort(B.palette.begin(),B.palette.end());
    B.palette.erase(std::unique(B.palette.begin(),B.palette.end()),B.palette.end());
    return B;
}
static Space information(const std::vector<std::vector<int>>& loc,const std::vector<Pair>& E,
          const std::vector<std::pair<int,int>>& offs,const Board& C,int s,int a){
    Levels v;v.build(a,s,true,&C.palette);
    std::array<int,1001> id;id.fill(-1);
    for(int i=0;i<v.k;++i)id[v.t[i]]=i;
    std::vector<double> near(loc.size(),1e90);
    Space R;
    for(const auto& p:E){
        double z=0;
        for(int f=0;f<int(offs.size());++f){
            const auto [x,y]=offs[f];
            const int i=id[C.t[loc[p.i][f]]],j=id[C.t[loc[p.j][f]]];
            assert(i>=0&&j>=0);
            z+=v.distance[i][j]*11/(10+abs(x)+abs(y));
        }
        R.pair.push_back(z);near[p.i]=std::min(near[p.i],z);near[p.j]=std::min(near[p.j],z);
    }
    R.weakest=*std::min_element(near.begin(),near.end());
    for(double v:near)R.debt+=1/std::max(v,1e-9);
    return R;
}
static int guards(const Layout& h,const std::vector<Pair>& pairs,const std::vector<int>& ref,
                  const std::vector<std::pair<int,int>>& offs,const Space& mid,const Space& flat,
                  int n,std::vector<Rule>& rules){
    std::vector<std::vector<int>> vv(n);
    const int n0=rules.size();
    for(int j=0;j<int(pairs.size());++j){vv[pairs[j].i].push_back(j);vv[pairs[j].j].push_back(j);}
    std::vector<int> dst;std::vector<unsigned char> seen(pairs.size());
    auto key=[](double x){return std::llround(std::clamp(x,-1e6,1e6)*1e12);};
    for(auto& row:vv){
        std::sort(row.begin(),row.end(),[&](int a,int b){return std::pair{key(mid.pair[a]),a}<std::pair{key(mid.pair[b]),b};});
        for(int j=0;j<std::min(int(row.size()),3);++j){
            const int x=row[j];if(!seen[x]&&mid.pair[x]<flat.pair[x]*1.03){seen[x]=1;dst.push_back(x);}
        }
    }
    std::sort(dst.begin(),dst.end(),[&](int a,int b){
        auto rank=[&](int x){return std::tuple{key(mid.pair[x]/std::max(1e-12,flat.pair[x])),key(flat.pair[x]),x};};
        return rank(a)<rank(b);
    });
    if(dst.size()>70)dst.resize(70);
    for(int j:dst){
        std::map<int,double> list;double norm=0;
        for(auto f:pairs[j].offers){
            const auto [x,y]=offs[f.f];const double q=double(f.d)/(10+abs(x)+abs(y));
            norm+=q;list[f.a]+=q;list[f.b]-=q;
        }
        Rule z{};z.diag=0;
        for(auto [a,v]:list)if(std::abs(v)>1e-10){z.term.emplace_back(a,v/norm);z.old+=v/norm*ref[a];}
        for(auto [a,u]:z.term)for(auto [b,v]:z.term)z.diag+=u*v*h.G(a,b);
        if(z.diag<=1e-12||z.old<=0)continue;
        z.target=.91*z.old;rules.push_back(std::move(z));
    }
    return int(rules.size())-n0;
}
static Outcome choose(int l,int s,int amp,const std::vector<int>& old,const std::vector<char>& fixed,
       const std::vector<std::vector<int>>& loc,const std::vector<std::pair<int,int>>& exits,
       const std::vector<std::pair<int,int>>& offs,Steady::time_point stop){
    Outcome U;
    if(Steady::now()>=stop)return U;
    Layout h(l);U.oldE=h.energy(old);
    if(U.oldE<=0)return U;
    const auto P=collect(h,loc,exits,offs,old);
    auto rules=shared(h,P,stop);
    if(rules.empty())return U;
    U.edges=rules.size();U.status=1;
    auto f=solve(h,old,rules,24,stop);
    if(!f)return U;
    auto mid=palette(h,fixed,amp,*f);
    auto midscale=scale(h,fixed,old,U.oldE,std::max(1LL,mid.e));
    if(midscale.t.empty()||mid.e<=0||Steady::now()>=stop)return U;
    U.status=2;
    const auto info=information(loc,P,offs,mid,s,amp),flat=information(loc,P,offs,midscale,s,amp);
    U.guards=guards(h,P,old,offs,info,flat,loc.size(),rules);
    auto result=solve(h,old,rules,36,stop);
    if(!result)return U;
    U.status=3;U.field=palette(h,fixed,amp,*result);
    if(U.field.e>=U.oldE||U.field.e<=0)return U;
    U.scaled=scale(h,fixed,old,U.oldE,U.field.e);
    if(U.scaled.t.empty()||U.scaled.e<=0||std::abs(double(U.scaled.e)/U.field.e-1)>.01)return U;
    const auto a=information(loc,P,offs,U.field,s,amp),b=information(loc,P,offs,U.scaled,s,amp);
    U.minratio=a.weakest/std::max(1e-12,b.weakest);U.debt_ratio=a.debt/b.debt;
    if(a.weakest<=0||Steady::now()>=stop)return U;
    U.status=4;return U;
}
} // namespace dipole22
