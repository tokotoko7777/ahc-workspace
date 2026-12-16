#ifndef P25_EARLY
#define P25_EARLY 0
#endif
#ifndef P25_PHASE_FIX
#define P25_PHASE_FIX 0
#endif
#ifndef P25_WORK
#define P25_WORK 75000
#endif
#ifndef P25_CAP
#define P25_CAP 1
#endif
namespace pre25 {
using namespace std;
using cert::Set;
using cert::Clock;
struct Counts{int cap=0,rank=0,physical=0,proof=0,placed=0,changes=0;double ms=0.;} count;
struct Choice{int a,b,c;double z;};
double variance(Moments& m,Set a,Set b){
    double v=m.noise;
    a.each([&](int i){a.each([&](int j){v+=m.C[i][j];});b.each([&](int j){v-=2*m.C[i][j];});});
    b.each([&](int i){b.each([&](int j){v+=m.C[i][j];});});
    return max(1.e-7,v);
}
vector<int> order(const Moments& m){
    vector<int> ids(m.n);iota(ids.begin(),ids.end(),0);
    stable_sort(ids.begin(),ids.end(),[&](int i,int j){return m.mean[i]>m.mean[j];});
    return ids;
}
bool spend(Scale& s,cert::Book& book,Set a,Set b,int& ask,int& sign){
    sign=book.infer(a,b);
    if(sign!=cert::unknown){++count.proof;return true;}
    if(ask<=0||s.queries<=0)return false;
    assert(a&&b&&a.cut(b)==a);sign=s.cmp(a.items(),b.items());--ask;++count.physical;return true;
}
void thresholds(Moments& m,Scale& s,cert::Book& book,int asks,int d,Clock::time_point stop,int rule){
    // No bag assignment: find ambiguous one-vs-two thresholds among items.
    // Only actual new sign answers enter the exact book. Numeric updates are not certificates.
    const int n=m.n;
    array<int,100> use{},solo{};
    for(int it=0;it<asks&&s.queries>0&&Clock::now()<stop;++it){
        auto by=order(m);
        Choice best{-1,-1,-1,0.};
        for(int ai=0;ai<min(n-2,max(2*d,n*2/3));++ai){
            const int a=by[ai];
            if(solo[a]>=3)continue;
            for(int bi=ai+1;bi<n-1;++bi){
                const int b=by[bi];const double target=m.mean[a]-m.mean[b];
                auto p=lower_bound(by.begin()+bi+1,by.end(),target,[&](int i,double x){return m.mean[i]>x;});
                int at=p-by.begin();
                for(int j=max(bi+1,at-2);j<min(n,at+2);++j){
                    const int c=by[j];if(c==a||c==b)continue;
                    const Set A=Set::one(a),B=Set::one(b)|Set::one(c);
                    if(book.infer(A,B)!=cert::unknown)continue;
                    const double v=variance(m,A,B), delta=m.mean[a]-m.mean[b]-m.mean[c];
                    if(abs(delta)>2.5*sqrt(v))continue;
                    // Reduction weighted toward well-priced contrasts for different heavy items.
                    double r=0.;
                    for(int k=0;k<n;++k){
                        const double x=m.C[a][k]-m.C[b][k]-m.C[c][k];
                        r+=x*x*(rule==1?1.0:1./(.3+max(.001,m.mean[k])));
                    }
                    const double e=r/v*exp(-.5*delta*delta/v)/(1.+.4*solo[a]+.035*(use[b]+use[c]));
                    if(e>best.z)best={a,b,c,e};
                }
            }
        }
        if(best.a<0)break;
        const auto [a,b,c,z]=best; 
        s.cmp(array{a},array{b,c});
        ++count.physical;++solo[a];++use[b];++use[c];
    }
}
void sync(Balancer& b,const Moments& m,vector<Set> a){
    for(int i=0;i<b.n;++i)b.w[i]=max(.0001,m.mean[i]);
    for(int g=0;g<b.d;++g){assert(a[g]);b.group[g]=a[g].items();b.load[g]=0;
        for(int u:b.group[g]){b.where[u]=g;b.load[g]+=b.w[u];}}
}
void measured_prefix(Balancer& b,Moments& m,Scale& s,cert::Book& book,int budget,Clock::time_point stop,int rule,vector<int>& fixed){
    auto ids=order(m);
    vector<Set> a(b.d);vector<int> g(b.d);iota(g.begin(),g.end(),0);
    vector<double> f(b.d);
    int j=0;for(;j<b.d;++j){a[j].add(ids[j]);f[j]=m.mean[ids[j]];}
    for(;j<b.n;++j){
        // All bags are partial. Comparing their present sum directly chooses the
        // better marginal placement for the next positive item. No final allocation
        // exists yet, and these decisions can optionally be repaired later.
        int light=min_element(f.begin(),f.end())-f.begin(), before=light;
        if(budget>0&&Clock::now()<stop&&j<b.n-min(b.d,b.n/8)){
            stable_sort(g.begin(),g.end(),[&](int x,int y){return f[x]<f[y];});
            for(int k=1;k<min(b.d,rule==3?4:2);++k){
                const int t=g[k];
                const double sd=sqrt(variance(m,a[light],a[t]));
                if(rule!=3&&f[t]-f[light]>(j<3*b.d?1.05:0.70)*sd)break;
                int sign;
                if(!spend(s,book,a[light],a[t],budget,sign))break;
                if(sign>0)light=t;
            }
            ++count.placed;count.changes+=(light!=before);
            for(int k=0;k<b.d;++k){f[k]=0.;a[k].each([&](int u){f[k]+=max(.0001,m.mean[u]);});}
            if(rule==4)fixed[ids[j]]=light;
        }
        a[light].add(ids[j]);f[light]+=max(.0001,m.mean[ids[j]]);
    }
    sync(b,m,move(a));
}
void restart(Balancer& b,const Moments& m,mt19937 rng,Clock::time_point stop,int iters,const vector<int>& lock){
    const int n=b.n,d=b.d;
    vector<array<double,100>> f(d);
    array<array<double,100>,100> h;
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)
        h[i][j]=max(.0001,m.mean[i])*max(.0001,m.mean[j])+m.C[i][j];
    auto g=b.group,kept=g;
    double z=0.;
    for(int j=0;j<d;++j){
        for(int u:g[j])for(int i=0;i<n;++i)f[j][i]+=h[u][i];
        for(int u:g[j])z+=f[j][u];
    }
    double bst=z;
    for(int k=0;k<iters;++k){
        if((k&511)==0&&Clock::now()>=stop)break;
        const int a=rng()%d,t=rng()%(d-1),c=t+(t>=a);
        const int i=rng()%g[a].size(),j=rng()%g[c].size();
        const int x=g[a][i],y=(k%5?g[c][j]:-1);
        if(lock[x]>=0||(y>=0&&lock[y]>=0)||(y<0&&g[a].size()==1))continue;
        double delta=f[c][x]-f[a][x]+h[x][x];
        if(y>=0)delta+=f[a][y]-f[c][y]+h[y][y]-2.*h[x][y];
        delta*=2.;
        if(delta>=-1.e-12){
            const double t=1.-double(k)/iters,temp=.045*t*t*t+.00001;
            if(delta>.45||generate_canonical<double,32>(rng)>=exp(-delta/temp))continue;
        }
        z+=delta;
        if(y>=0)swap(g[a][i],g[c][j]);
        else {g[a][i]=g[a].back();g[a].pop_back();g[c].push_back(x);}
        for(int t=0;t<n;++t){const double v=h[x][t]-(y>=0?h[y][t]:0.);f[a][t]-=v;f[c][t]+=v;}
        if(z<bst-1.e-10){bst=z;kept=g;}
    }
    vector<Set> a(d);
    for(int g=0;g<d;++g){a[g]=Set::from(kept[g]);}
    sync(b,m,move(a));
}
void preassign(Balancer& b,Moments& m,Scale& s,cert::Book& book,mt19937 rng,Clock::time_point stop,int Q){
    const auto start=Clock::now();
    count.rank=Q-s.queries;
    const int basecap=min(s.queries/3,clamp(Q/16,3,2*b.d+3));
    count.cap=min(s.queries/2,basecap*P25_CAP);
    if constexpr(P25_EARLY==0)forest025::posteriorStart(b,m,rng,stop,P25_WORK);
    else if constexpr(P25_EARLY==1||P25_EARLY==2||P25_EARLY==6||P25_EARLY==7){
        // Arm 2: same threshold tape, but do not reselect the assignment.
        // Arm 6: spend the same quota on legally redundant asks instead.
        if constexpr(P25_EARLY==2||P25_EARLY==6)forest025::posteriorStart(b,m,rng,stop,P25_WORK);
        if constexpr(P25_EARLY==6){
            auto A=order(m); assert(book.infer(Set::one(A[0]),Set::one(A[1]))!=cert::unknown||book.exact.size());
            auto e=book.exact.begin();assert(e!=book.exact.end());auto z=e->first;
            for(int i=0;i<count.cap;++i)s.cmp(z.l.items(),z.r.items()),++count.physical;
        }else{
            s.model=&m;
            thresholds(m,s,book,count.cap,b.d,P25_PHASE_FIX?stop:min(stop,start+chrono::milliseconds(160)),P25_EARLY==7?1:0);
            s.model=nullptr;
        }
        if constexpr(P25_EARLY==1||P25_EARLY==7)forest025::posteriorStart(b,m,rng,stop,P25_WORK);
        if constexpr(P25_EARLY==2){vector<Set> A;for(auto& g:b.group)A.push_back(Set::from(g));sync(b,m,move(A));}
    }else{
        vector<int> fixed(b.n,-1);
        s.model=&m;
        measured_prefix(b,m,s,book,count.cap,stop,P25_EARLY==8?3:P25_EARLY==4?4:0,fixed);
        s.model=nullptr;
        if constexpr(P25_EARLY==3||P25_EARLY==4||P25_EARLY==8)restart(b,m,rng,stop,P25_WORK,fixed);
    }
    count.ms=chrono::duration<double,milli>(Clock::now()-start).count();
}
}
