#ifndef H25_START_REPLAN
#define H25_START_REPLAN 0
#endif
namespace init25 {
using namespace std;
using cert::Clock;
// The expected sum of squared bag weights is a quadratic form in each bag.
// The full block consumes no comparisons. Precompute H and each row-by-bag,
// then evaluate a three-cycle from the three untouched group states.
void replan(Balancer& b,const Moments& m,mt19937 rng,Clock::time_point stop,int work,int mode){
    const int n=b.n,d=b.d;
    if(mode==1){forest025::posteriorStart(b,m,rng,stop,work);return;}
    vector<array<double,100>> H(n),F(d);
    vector<vector<int>> g=b.group,best=g;
    for(int i=0;i<n;++i)for(int j=0;j<n;++j){
        H[i][j]=m.mean[i]*m.mean[j]+m.C[i][j];
    }
    auto val=[&](const auto& p){
        double z=0.; for(auto& group:p)for(int i:group)for(int j:group)z+=H[i][j];return z;
    };
    auto update=[&]{
        for(int k=0;k<d;++k){
            F[k].fill(0.);
            for(int i:g[k])for(int j=0;j<n;++j)F[k][j]+=H[i][j];
        }
    };
    update();
    double cur=val(g),kept=cur;
    int cycle=0,save=0;
    for(int it=0;it<work&&((it&1023)||Clock::now()<stop);++it){
        const int a=rng()%d;
        int c=rng()%(d-1);c+=c>=a;
        const bool tri=d>=3&&(it%4==1||it%4==3);
        int t=-1;
        if(tri){
            t=rng()%(d-2);
            t+=t>=min(a,c);t+=t>=max(a,c);
        }
        const int ai=rng()%g[a].size(),ci=rng()%g[c].size(),ti=tri?rng()%g[t].size():-1;
        const int x=g[a][ai],y=g[c][ci],v=tri?g[t][ti]:-1;
        const bool shift=!tri&&it%6==0&&g[a].size()>1;
        auto replace=[&](int a,int old,int neu){
            double r=0.;
            if(old>=0)r+=H[old][old]-2.*F[a][old];
            if(neu>=0)r+=H[neu][neu]+2.*F[a][neu];
            if(old>=0&&neu>=0)r-=2.*H[old][neu];
            return r;
        };
        const double f=tri?replace(a,x,y)+replace(c,y,v)+replace(t,v,x):
                             replace(a,x,shift?-1:y)+replace(c,shift?-1:y,x);
        const double left=1.-double(it)/work;
        const double T=.035*left*left*left+1.e-5;
        if(f>0. && (f>.5 || generate_canonical<double,32>(rng)>=exp(-f/T)))continue;
        auto upd=[&](int g,int old,int neu){
            for(int j=0;j<n;++j)F[g][j]+=(neu>=0?H[neu][j]:0.)-(old>=0?H[old][j]:0.);
        };
        if(tri){
            upd(a,x,y);upd(c,y,v);upd(t,v,x);
            g[a][ai]=y;g[c][ci]=v;g[t][ti]=x;++cycle;
        }else if(shift) {
            upd(a,x,-1);upd(c,-1,x);
            g[a][ai]=g[a].back();g[a].pop_back();g[c].push_back(x);
        }else{
            upd(a,x,y);upd(c,y,x);
            swap(g[a][ai],g[c][ci]);
        }
        cur+=f;
        if(cur<kept-1.e-10){kept=cur;best=g;++save;}
#ifdef H25_INIT_CROSSCHECK
        assert(abs(cur-val(g))<1.e-7*(1.+abs(cur)));
#endif
    }
    b.group=move(best);
    fill(b.load.begin(),b.load.end(),0.);
    for(int i=0;i<n;++i)b.w[i]=max(.0001,m.mean[i]);
    for(int i=0;i<d;++i){
        auto& p=b.group[i];sort(p.begin(),p.end());
        for(int j:p)b.where[j]=i,b.load[i]+=b.w[j];
    }
    if(H25_LOG)cerr<<"H25 init_cycle="<<cycle<<" init_saves="<<save<<'\n';
}
} // namespace init25
