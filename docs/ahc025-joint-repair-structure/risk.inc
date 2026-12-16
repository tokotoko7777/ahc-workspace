namespace jrisk25{
using namespace std;
struct Info{int considered=0,taken=0,saves=0;double start=0.,end=0.;} info;
inline double gini(double mu,double var){
    const double a=abs(mu);
    if(var<=1.e-10)return a;
    const double sd=sqrt(var),x=a/sd;
    if(x>=7.)return a;
    constexpr int R=256,K=7*R;
    static const auto grid=[] {
        array<double,K+1> y{};
        for(int i=0;i<=K;++i){
            const double t=double(i)/R;
            y[i]=.79788456080286535588*exp(-.5*t*t)+t*erf(t*.70710678118654752440);
        }
        return y;
    }();
    const double z=x*R;const int i=int(z);
    return sd*(grid[i]+(z-i)*(grid[i+1]-grid[i]));
}
void refine(Balancer& b,const Moments& m,mt19937 rng,int steps,cert::Clock::time_point stop){
    const int n=b.n,d=b.d;
    vector<vector<int>> g=b.group,best=b.group;
    vector<array<double,100>> adj(d);
    double mean[26]{},cov[26][26]{},e[26][26]{},cur=0.;
    for(int a=0;a<d;++a){
        for(int x:g[a]){
            mean[a]+=m.mean[x];
            for(int y=0;y<n;++y)adj[a][y]+=m.C[x][y];
        }
        for(int c=0;c<d;++c)for(int y:g[c])cov[a][c]+=adj[a][y];
    }
    for(int a=0;a<d;++a)for(int c=0;c<a;++c){
        e[a][c]=e[c][a]=gini(mean[a]-mean[c],cov[a][a]+cov[c][c]-2*cov[a][c]);
        cur+=e[a][c];
    }
    double record=cur;info.start=cur;
    for(int t=0;t<steps;++t){
        if((t&127)==0&&cert::Clock::now()>=stop)break;
        const int a=rng()%d, b0=rng()%(d-1), c=b0+(b0>=a);
        const int ai=rng()%g[a].size(),ci=rng()%g[c].size();
        const int x=g[a][ai],y=(t%6==0&&g[a].size()>1)?-1:g[c][ci];
        const double mu=m.mean[x]-(y>=0?m.mean[y]:0.);
        const double vv=m.C[x][x]+(y>=0?m.C[y][y]-2*m.C[x][y]:0.);
        double cv[26],p[26]{},q[26]{};
        for(int v=0;v<d;++v)cv[v]=adj[v][x]-(y>=0?adj[v][y]:0.);
        auto value=[&](int v,int w,int scale){
            const double z=mean[v]-mean[w]+scale*mu;
            const double va=cov[v][v]+cov[w][w]-2*cov[v][w]+2*scale*(cv[v]-cv[w])+scale*scale*vv;
            return gini(z,va);
        };
        const double r=value(a,c,-2);
        double delta=r-e[a][c];
        for(int v=0;v<d;++v)if(v!=a&&v!=c){
            p[v]=value(a,v,-1);q[v]=value(c,v,1);
            delta+=p[v]+q[v]-e[a][v]-e[c][v];
        }
        ++info.considered;
        if(delta>0.){
            const double f=1.-double(t)/steps,T=(.013*f*f*f+.00001)*d;
            if(delta>T*12||generate_canonical<double,32>(rng)>=exp(-delta/T))continue;
        }
        ++info.taken;cur+=delta;
        if(y>=0)swap(g[a][ai],g[c][ci]);
        else {g[a][ai]=g[a].back();g[a].pop_back();g[c].push_back(x);}
        for(int j=0;j<n;++j){
            const double w=m.C[x][j]-(y>=0?m.C[y][j]:0.);
            adj[a][j]-=w;adj[c][j]+=w;
        }
        for(int v=0;v<d;++v)if(v!=a&&v!=c){
            cov[a][v]=cov[v][a]=cov[a][v]-cv[v];
            cov[c][v]=cov[v][c]=cov[c][v]+cv[v];
            e[a][v]=e[v][a]=p[v];e[c][v]=e[v][c]=q[v];
        }
        cov[a][a]+=-2*cv[a]+vv;
        cov[c][c]+=2*cv[c]+vv;
        cov[a][c]=cov[c][a]=cov[a][c]+cv[a]-cv[c]-vv;
        e[a][c]=e[c][a]=r;mean[a]-=mu;mean[c]+=mu;
#ifdef J25_START_CHECK
        if((t&63)==0){
            double verify=0.;
            for(int u=0;u<d;++u)for(int v=0;v<d;++v){
                double z=0.;for(int i:g[u])for(int j:g[v])z+=m.C[i][j];
                assert(abs(z-cov[u][v])<1.e-7);
                if(v<u)verify+=gini(mean[u]-mean[v],cov[u][u]+cov[v][v]-2*cov[u][v]);
            }
            assert(abs(verify-cur)<1.e-7);
        }
#endif
        if(cur<record-1.e-9){best=g;record=cur;++info.saves;}
    }
    info.end=record;
    b.group=move(best);
    for(int a=0;a<d;++a){
        b.load[a]=0.;sort(b.group[a].begin(),b.group[a].end());
        for(int i:b.group[a])b.where[i]=a,b.load[a]+=m.mean[i];
    }
}
}
