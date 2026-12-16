namespace jrec25 {
using namespace std;
using cert::Set;
struct Log{int potential=0,winner=0,parentBetter=0;double expected=0.,pred=0.;} log;
double evaluate(const jstart25::Parent& p,const Moments& m,const forest025::RankGraph& graph){
    const int n=p.n,d=p.d;
    assert(d<=7);
    vector<array<double,100>> adj(d);
    double mg[7]{},vv[7]{},edge[7][7]{};
    for(int a=0;a<d;++a){
        for(int i:p.g[a]){mg[a]+=m.mean[i];for(int j=0;j<n;++j)adj[a][j]+=m.C[i][j];}
        for(int i:p.g[a])vv[a]+=adj[a][i];
    }
    static const cert::PositiveParts approx;
    struct Bound {double a=0.,mu=0.,res=0.,sd=0.,sr=0.,rho=0.;int sign=0;};
    for(int a=0;a<d;++a)for(int c=a+1;c<d;++c){
        double cross=0.;for(int i:p.g[a])cross+=adj[c][i];
        const double v=max(1.e-7,vv[a]+vv[c]-2*cross);
        const double mm=mg[a]-mg[c];
        array<Bound,4> top{};
        auto tryMove=[&](int x,int y,int sign){
            if(!sign||sign==cert::unknown)return;
            const double mu=(x>=0?m.mean[x]:0.)-(y>=0?m.mean[y]:0.);
            const double cX=x>=0?adj[a][x]-adj[c][x]:0.;
            const double cY=y>=0?adj[a][y]-adj[c][y]:0.;
            const double z=max(1.e-7,(x>=0?m.C[x][x]:0.)+(y>=0?m.C[y][y]:0.)-(x>=0&&y>=0?2*m.C[x][y]:0.));
            const double sd=sqrt(z),sr=sqrt(max(1.e-7,v+z-2*(cX-cY)));
            const double rem=mm-mu;
            const double ac=approx.get(mu,sd,sign,sign)*approx.get(rem,sr,cert::unknown,sign);
            int last=0;
            for(int i=1;i<int(top.size());++i) if(top[i].a<top[last].a)last=i;
            if(ac>top[last].a)top[last]={ac,mu,rem,sd,sr,(cX-cY-z)/(sd*sr),sign};
        };
        for(int x:p.g[a]){
            if(p.g[a].size()>1)tryMove(x,-1,1);
            for(int y:p.g[c])tryMove(x,y,graph.infer(x,y));
        }
        if(p.g[c].size()>1)for(int y:p.g[c])tryMove(-1,y,-1);
        for(auto& z:top)if(z.a>0.){
            const double ev=2.*forest025::JointGain::value(z.mu,z.res,z.sd,z.sr,z.rho,z.sign,cert::unknown,z.sign);
            edge[a][c]=max(ev,edge[a][c]);++log.potential;
        }
    }
    // Only genuinely disjoint bag pairs can have their gains added.
    array<double,128> f{};
    for(unsigned mask=1;mask<(1u<<d);++mask){
        const int a=countr_zero(mask);
        const unsigned left=mask&(mask-1);
        double z=f[left];
        for(auto q=left;q;q&=q-1){
            const unsigned h=q&-q;
            const int c=countr_zero(h);
            z=max(z,edge[a][c]+f[left^h]);
        }
        f[mask]=z;
    }
    return f[(1u<<d)-1];
}
void start(Balancer& b,const Moments& m,const forest025::RankGraph& g,mt19937 rng,cert::Clock::time_point stop){
    forest025::posteriorStart(b,m,rng,stop,J25_START_ITERS);
    if(b.d>7||b.d<3)return;
    jstart25::Parent p(b,m);
    const auto base=p.g;
    vector<vector<int>> best=p.g;
    double merit=INFINITY,bestVariance=INFINITY;
    for(int s=0;s<3;++s){
        if(cert::Clock::now()>=stop)break;
        if(s==1){
            p.simultaneousGrow(m);
            p.refine(rng,J25_BLOCK_STEPS,stop,false);
        }else if(s==2){
            p.g=base;p.update();
            p.spread(rng,J25_BLOCK_STEPS/3,stop);
        }
        const double loss=p.trueModel();
        const double approx=evaluate(p,m,g);
        const double v=loss-(J25_START==8?0.:approx);
        if(v<merit-1.e-10){
            log.winner=s;log.expected=loss;log.pred=approx;merit=v;best=p.g;
        }
        bestVariance=min(bestVariance,loss);
    }
    log.parentBetter=log.expected>bestVariance+1.e-10;
    p.g=move(best);p.exportBag(b,m);
}
}
