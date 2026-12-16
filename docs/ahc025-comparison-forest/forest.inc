
namespace forest025 {
using namespace std;
using cert::Clock;
using cert::Set;
using cert::Book;
struct RankGraph {
    int n,use=0;
    array<Set,100> reach{};
    explicit RankGraph(int n):n(n){for(int i=0;i<n;++i)reach[i].add(i);}
    bool ge(int a,int b)const{return reach[a].contains(Set::one(b));}
    int infer(int a,int b)const{
        bool x=ge(a,b),y=ge(b,a);
        return !x&&!y?cert::unknown:int(x)-int(y);
    }
    void edge(int a,int b){
        if(ge(a,b))return;
        const auto now=reach[b];
        for(int i=0;i<n;++i)if(ge(i,a))reach[i]=reach[i]|now;
    }
    template<class F>int cmp(int a,int b,F f){
        int s=infer(a,b);
        if(s!=cert::unknown){++use;return s;}
        s=f(a,b);
        if(s>=0)edge(a,b);
        if(s<=0)edge(b,a);
        return s;
    }
};
struct TournamentData {
    vector<int> best,frontier;
    array<int,100> population{};
    array<vector<int>,100> child;
    int n=0,root=-1;
    explicit TournamentData(int x=0):n(x){}
};
template<class Ask>
TournamentData topTree(vector<int> ids,int money,RankGraph& rg,Ask real){
    const int n=ids.size();TournamentData tr(n);
    const int M=bit_ceil(unsigned(n)),depth=countr_zero(unsigned(M));
    assert(money>=n-1);
    vector<int> T(2*M,-1);array<int,100>L{};
    auto ask=[&](int i,int j){
        return rg.cmp(i,j,[&](int a,int b){assert(money>0);--money;return real(a,b);});
    };
    auto reset=[&](int x){
        const int a=T[2*x],b=T[2*x+1];
        if(a<0)T[x]=b;
        else if(b<0)T[x]=a;
        else T[x]=ask(a,b)>=0?a:b;
    };
    int k=0;
    auto place=[&](auto&& place,int at,int n)->void{
        if(!n)return;
        if(at>=M){assert(n==1);const int x=ids[k++];T[at]=x;L[x]=at;return;}
        if(n==1){place(place,2*at,1);return;}
        place(place,2*at,(n+1)/2);place(place,2*at+1,n/2);
    };
    place(place,1,n);assert(k==n);
    for(int i=M-1;i>0;--i)reset(i);
    while(money>=depth&&int(tr.best.size())<n-2){
        const int w=T[1];tr.best.push_back(w);
        T[L[w]]=-1;
        for(int i=L[w]/2;i>0;i/=2)reset(i);
    }
    tr.root=T[1];
    for(int i=1;i<M;++i){
        const int a=T[2*i],b=T[2*i+1];
        if(a<0||b<0)continue;
        const int w=T[i],other=w==a?b:a;
        assert(rg.infer(w,other)==0||rg.infer(w,other)==1);
        tr.child[w].push_back(other);
    }
    auto each=[&](auto&& self,int x)->int{
        tr.frontier.push_back(x);int z=1;
        for(int y:tr.child[x])z+=self(self,y);
        tr.population[x]=z;return z;
    };
    each(each,tr.root);
    assert(int(tr.frontier.size()+tr.best.size())==n);
    return tr;
}
void tournamentMoments(const vector<TournamentData>& forest,Moments& m,int d,int samples){
    const int n=m.n;
    const double F=-expm1(-double(n)/d);
    array<double,100> V{},Z{},pos{};
    array<array<double,100>,100> sum{};
    array<int,100> dad;
    for(const auto& tr:forest)for(int x:tr.frontier)for(int y:tr.child[x])dad[y]=x;
    mt19937 r(3172931);
    auto uniform=[&]{return (double(r())+.5)/4294967296.;};
    auto quantile=[&](double z){return -log1p(-F*z);};
    array<double,100> inv;
    for(const auto& tr:forest)for(int x:tr.frontier)inv[x]=1./tr.population[x];
    for(int it=0;it<samples;++it){
        for(const auto& tr:forest){
            double cap=1.;
            for(int j=0;j<int(tr.best.size());++j){
                cap*=pow(uniform(),1./(tr.n-j));
                V[tr.best[j]]=quantile(cap);
            }
            for(int x:tr.frontier){
                const double top=x==tr.root?cap:pos[dad[x]];
                pos[x]=top*pow(uniform(),inv[x]);
                V[x]=quantile(pos[x]);
            }
        }
        for(int i=0;i<n;++i){
            Z[i]+=V[i];
            for(int j=0;j<n;++j)sum[i][j]+=V[i]*V[j];
        }
    }
    for(int i=0;i<n;++i)m.mean[i]=Z[i]/samples;
    for(int i=0;i<n;++i)for(int j=0;j<n;++j){
        double z=sum[i][j]/samples-m.mean[i]*m.mean[j];
        if(i==j)z+=.000001;
        m.C[i][j]=z;
    }
}
void treeShrink(Moments& m){
    array<double,100> row{};
    const int n=m.n;double var=0.;
    for(int i=0;i<n;++i){for(int j=0;j<n;++j)row[i]+=m.C[i][j];var+=row[i];}
    if(var<=1.e-7)return;
    const double shrink=.65/var;
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)m.C[i][j]-=shrink*row[i]*row[j];
}
void posteriorStart(Balancer& b,const Moments& m,mt19937 rng,Clock::time_point stop,int iters){
    const int n=b.n,d=b.d;
    vector<vector<double>> h(n,vector<double>(n));
    vector<double> w(n);for(int i=0;i<n;++i)w[i]=max(.0001,m.mean[i]);
    for(int i=0;i<n;++i)for(int j=0;j<n;++j)h[i][j]=w[i]*w[j]+m.C[i][j];
    vector<vector<int>> g0=b.group,g1(d);
    vector<int> by(n);iota(by.begin(),by.end(),0);
    stable_sort(by.begin(),by.end(),[&](int a,int c){return w[a]>w[c];});
    vector<double> load(d);
    for(int i:by){
        const int s=min_element(load.begin(),load.end())-load.begin();
        load[s]+=w[i];g1[s].push_back(i);
    }
    auto val=[&](const vector<vector<int>>& x){
        double z=0.;
        for(auto& g:x)for(int u:g)for(int v:g)z+=h[u][v];
        return z;
    };
    vector<vector<int>> g=val(g0)<val(g1)?move(g0):move(g1);
    vector<vector<double>> f(d,vector<double>(n));
    for(int a=0;a<d;++a)for(int u:g[a])for(int j=0;j<n;++j)f[a][j]+=h[u][j];
    vector<vector<int>> kept=g;
    double cur=val(g),bst=cur;
    for(int t=0;t<iters;++t){
        if((t&1023)==0&&Clock::now()>=stop)break;
        const int a=rng()%d,b0=rng()%(d-1),c=b0+(b0>=a);
        const int i=rng()%g[a].size(),j=rng()%g[c].size(),x=g[a][i],y=t%5?g[c][j]:-1;
        if(y<0&&g[a].size()==1)continue;
        double delta=f[c][x]-f[a][x]+h[x][x];
        if(y>=0)delta+=f[a][y]-f[c][y]+h[y][y]-2.*h[x][y];
        delta*=2.;
        if(delta>=-1.e-12){
            const double a=1.-double(t)/iters,temp=.045*a*a*a+.00001;
            if(delta>.45||generate_canonical<double,32>(rng)>=exp(-delta/temp))continue;
        }
        cur+=delta;
        if(y>=0){swap(g[a][i],g[c][j]);}else{
            g[a][i]=g[a].back();g[a].pop_back();g[c].push_back(x);
        }
        for(int k=0;k<n;++k){
            double z=h[x][k]-(y>=0?h[y][k]:0.);
            f[a][k]-=z;f[c][k]+=z;
        }
        if(cur<bst-1.e-10){bst=cur;kept=g;}
    }
    b.group=move(kept);
    for(int g=0;g<d;++g){
        auto& t=b.group[g];sort(t.begin(),t.end());b.load[g]=0.;
        for(int i:t){b.where[i]=g;b.load[g]+=w[i];}
    }
}
} // namespace forest025
