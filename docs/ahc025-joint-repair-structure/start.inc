namespace jstart25 {
using namespace std;
using cert::Clock;
using ahc_small_assignment::K;
struct Run {int attempts=0,improve=0,multi=0,starts=0;double before=0.,after=0.;};
Run info;
struct Parent {
    int n,d;
    vector<array<double,100>> H,F;
    vector<vector<int>> g;
    Parent(const Balancer& b,const Moments& m):n(b.n),d(b.d),H(n),F(d),g(b.group){
        for(int i=0;i<n;++i)for(int j=0;j<n;++j)H[i][j]=m.mean[i]*m.mean[j]+m.C[i][j];
        update();
    }
    void update(){
        for(int a=0;a<d;++a){
            F[a].fill(0.);
            for(int i:g[a])for(int j=0;j<n;++j)F[a][j]+=H[i][j];
        }
    }
    double trueModel() const{
        double s=0.; for(auto& a:g)for(int i:a)for(int j:a)s+=H[i][j]; return s;
    }
    double block(int k,const int* bags,const int* outgoing,const int* indices,bool commit){
        double cost[K][K];
        int unique=0;
        for(int i=0;i<k;++i){
            const int a=bags[i],old=outgoing[i];
            assert(!(unique>>a&1));unique|=1<<a;
            for(int j=0;j<k;++j){
                const int x=outgoing[j];
                if(x<0){
                    cost[i][j]=(g[a].size()==1&&old>=0)?INFINITY:0.;
                    continue;
                }
                cost[i][j]=H[x][x]+2*(F[a][x]-(old>=0?H[old][x]:0.));
            }
        }
        auto z=ahc_small_assignment::solve(k,[&](int i,int j){return cost[i][j];});
        double old=0.;
        for(int i=0;i<k;++i)old+=cost[i][i];
        const double gain=old-z.value;
        assert(isfinite(gain)&&gain>=-1.e-7); // identity always admissible
        if(!commit||gain<=1.e-10)return gain;
#ifdef J25_START_CHECK
        const double was=trueModel();
#endif
        int changed=0;
        for(int g0=0;g0<k;++g0){
            const int a=bags[g0],x=outgoing[g0],y=outgoing[z.match[g0]];
            if(x==y)continue;
            ++changed;
            if(x>=0&&y>=0)g[a][indices[g0]]=y;
            else if(x>=0){
                g[a][indices[g0]]=g[a].back();g[a].pop_back();
            }else g[a].push_back(y);
            assert(!g[a].empty());
            for(int j=0;j<n;++j)F[a][j]+=(y>=0?H[y][j]:0.)-(x>=0?H[x][j]:0.);
        }
        ++info.improve;info.multi+=changed>=3;
#ifdef J25_START_CHECK
        assert(abs((was-trueModel())-gain)<1.e-7*(1.+abs(gain)));
        const auto p=F;
        update();
        for(int a=0;a<d;++a)for(int i=0;i<n;++i)assert(abs(p[a][i]-F[a][i])<1.e-8);
#endif
        return gain;
    }
    void simultaneousGrow(const Moments& m){
        // Build a genuinely separate parent by assigning a batch of new items
        // jointly to distinct bags. All costs include cross-covariance against
        // items already placed. This never makes a weighing query.
        for(auto& a:g)a.clear();
        update();
        vector<int> o(n);iota(o.begin(),o.end(),0);
        stable_sort(o.begin(),o.end(),[&](int a,int b){return m.mean[a]>m.mean[b];});
        array<double,26> load{};
        for(int l=0;l<n;){
            int k=min({d,K,n-l});
            array<int,26> a{};iota(a.begin(),a.end(),0);
            partial_sort(a.begin(),a.begin()+k,a.begin()+d,[&](int x,int y){
                return tuple{!g[x].empty(),load[x],x}<tuple{!g[y].empty(),load[y],y};
            });
            auto z=ahc_small_assignment::solve(k,[&](int i,int j){
                return 2.*F[a[i]][o[l+j]];
            });
            for(int i=0;i<k;++i){
                const int b=a[i],x=o[l+z.match[i]];
                g[b].push_back(x);load[b]+=m.mean[x];
                for(int j=0;j<n;++j)F[b][j]+=H[x][j];
            }
            l+=k;
        }
        for(auto& a:g)assert(!a.empty());
    }
    void refine(mt19937 rng,int work,Clock::time_point stop,bool wide){
        int bags[K],outgoing[K],indices[K];
        for(int it=0;it<work;++it){
            if((it&127)==0&&Clock::now()>=stop)break;
            const int k=min(d, (wide?4:2)+int(rng()%(wide?4:5)));
            unsigned unused=(1u<<d)-1;
            for(int i=0;i<k;++i){
                int rank=rng()%(d-i);
                auto u=unused;while(rank--)u&=u-1;
                const int a=countr_zero(u);unused^=1u<<a;bags[i]=a;
                if((it%5==0&&i==0)||(it%11==0&&i==1)){
                    indices[i]=-1;outgoing[i]=-1;
                }else{
                    const int j=rng()%g[a].size();indices[i]=j;outgoing[i]=g[a][j];
                }
            }
            ++info.attempts;
            block(k,bags,outgoing,indices,true);
        }
    }
    void exportBag(Balancer& b,const Moments& m){
        b.group=move(g);
        for(int i=0;i<n;++i)b.w[i]=max(.0001,m.mean[i]);
        for(int a=0;a<d;++a){
            sort(b.group[a].begin(),b.group[a].end());
            b.load[a]=0.;for(int i:b.group[a])b.load[a]+=b.w[i],b.where[i]=a;
        }
    }
};
void start(Balancer& b,const Moments& m,mt19937 rng,cert::Clock::time_point stop){
    if constexpr(J25_START==0){
        forest025::posteriorStart(b,m,rng,stop,J25_START_ITERS);
    }else{
        if constexpr(J25_START!=2)forest025::posteriorStart(b,m,rng,stop,J25_START_ITERS);
        Parent p(b,m);info.before=p.trueModel();
        if constexpr(J25_START==2||J25_START==3||J25_START==5){
            vector<vector<int>> old=p.g;
            p.simultaneousGrow(m);
            p.refine(rng,J25_BLOCK_STEPS/2,stop,true);
            const auto c=p.trueModel();++info.starts;
            if(c>info.before&&(J25_START==3||J25_START==5))p.g=move(old),p.update();
        }
        if constexpr(J25_START==1||J25_START==3)p.refine(rng,J25_BLOCK_STEPS,stop,false);
        if constexpr(J25_START==2)p.refine(rng,J25_BLOCK_STEPS/2,stop,false);
        if constexpr(J25_START==4||J25_START==5||J25_START==6)p.spread(rng,J25_BLOCK_STEPS,stop);
        info.after=p.trueModel();
        p.exportBag(b,m);
    }
}
}
