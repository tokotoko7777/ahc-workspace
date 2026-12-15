#ifndef AHC030_COMPONENT_EARLY
#define AHC030_COMPONENT_EARLY 0
#endif
#ifndef AHC030_EARLY_MIN_M
#define AHC030_EARLY_MIN_M 4
#endif
#ifndef AHC030_EARLY_SURVEYS
#define AHC030_EARLY_SURVEYS 34
#endif
#ifndef AHC030_EARLY_BUDGET
#define AHC030_EARLY_BUDGET 660
#endif
#ifndef AHC030_EARLY_DIAG
#define AHC030_EARLY_DIAG 0
#endif
#ifndef AHC030_EXACT_JOIN_MS
#define AHC030_EXACT_JOIN_MS 15
#endif
#ifndef AHC030_EXACT_FAST
#define AHC030_EXACT_FAST 0
#endif
namespace component30{
using Vector=vector<double>;
struct Dist{int first=0;Vector mass;};
struct Stat{int surveys=0,drills=0,prop=0,messages=0,off=0,dirs=0,complete=0,rebuilds=0,informed=0;};
Stat stats;
Dist step(const Dist&a,const Dist&b){
    Dist out{a.first+b.first,Vector(a.mass.size()+b.mass.size()-1)};
    for(int j=0;j<int(b.mass.size());++j)if(b.mass[j]>0.){
        const double x=b.mass[j];auto* d=out.mass.data()+j;
        for(int i=0;i<int(a.mass.size());++i)d[i]+=x*a.mass[i];
    }
    return out;
}
Vector apply(const Dist& a,const Vector& likelihood,int off,int n){
    Vector out(n);
    for(int j=0;j<n;++j){
        const int start=a.first+off+j;
        for(int i=0;i<int(a.mass.size());++i)
            if(start+i>=0&&start+i<int(likelihood.size()))out[j]+=a.mass[i]*likelihood[start+i];
    }
    return out;
}
// A forward product of independent count-generating polynomials and a
// backwards adjoint of the scalar likelihood inner product. No joint
// assignment expansion or separate all-but-one polynomial products.
vector<Vector> messages(const vector<Dist>& h,const Vector& likelihood,bool slow=false) {
    const int m=h.size();
    vector<Vector> ans(m);
    vector<Dist> a(m+1);a[0]={0,{1.}};
    for(int i=0;i<m;++i)a[i+1]=step(a[i],h[i]);
    if(slow){
        vector<Dist> tail(m+1);tail[m]={0,{1.}};
        for(int i=m-1;i>=0;--i)tail[i]=step(h[i],tail[i+1]);
        for(int i=0;i<m;++i)ans[i]=apply(step(a[i],tail[i+1]),likelihood,h[i].first,h[i].mass.size());
        return ans;
    }
    const int lo=a[m].first;
    Vector back(a[m].mass.size());
    for(int x=0;x<int(back.size());++x)if(x+lo<int(likelihood.size()))back[x]=likelihood[x+lo];
    for(int i=m-1;i>=0;--i){
        const auto &z=a[i].mass,&v=h[i].mass;
        ans[i].assign(v.size(),0.);Vector next(z.size());
        for(int j=0;j<int(v.size());++j){
            const double* src=back.data()+j;double sum=0.;
            for(int x=0;x<int(z.size());++x){sum+=z[x]*src[x];next[x]+=v[j]*src[x];}
            ans[i][j]=sum;
        }
        back.swap(next);
    }
    return ans;
}
struct Observation{vector<int> cells;int y;};
struct Factor {
    Observation o;
    vector<vector<uint16_t>> statistic;
    vector<Vector> logarithm;
    Vector likelihood;
    bool dig=false;
};
struct Model {
    Solver& s;
    vector<Factor> factors;
    vector<Vector> logits,prob;
    vector<Observation> surveys;
    int step_count=0,idx=0,num_survey=0,last_model=0;
    bool solved=false;
    Clock::time_point end;
    struct Group{const terminal::Component* c;Vector prob;};
    vector<Group> local_groups;
    array<char,20> grouped{};
    unordered_set<Mask> rejected;int last_anneal=-25,wrong_guesses=0;
    void use(const vector<terminal::Component>& comps){
        local_groups.clear();grouped.fill(0);
        if(AHC030_COMPONENT_EARLY!=3&&AHC030_COMPONENT_EARLY!=4)return;
        for(const auto& g:comps)if(g.var.size()>1&&g.complete&&g.count<=terminal::K&&int(g.small.size())==g.count){
            Vector w(g.count);
            double mx=-1e100;
            for(int j=0;j<g.count;++j){
                for(int k=0;k<int(g.var.size());++k)w[j]+=log(max(1e-18,prob[g.var[k]][g.small[j][k]]));
                mx=max(mx,w[j]);
            }
            double tot=0.;for(double& x:w){x=exp(x-mx);tot+=x;}
            for(double& x:w)x/=tot;
            local_groups.push_back({&g,move(w)});
            for(int a:g.var)grouped[a]=1;
            ++stats.complete;
        }
    }
    posterior30::Xor rng;
    explicit Model(Solver& s,Clock::time_point e):s(s),end(e){
        logits.resize(s.m);prob.resize(s.m);
        for(int i=0;i<s.m;++i)logits[i].resize(s.shapes[i].pos.size()),prob[i].resize(logits[i].size());
    }
    void distribution(int i,Vector& out,const Factor* f)const{
        const auto& v=s.shapes[i].pos;const auto& z=logits[i];
        double best=-1e100,sum=0.;
        for(int j=0;j<int(v.size());++j)if(v[j].active){
            const double x=z[j]-(f?f->logarithm[i][f->statistic[i][j]]:0.);
            out[j]=x;best=max(best,x);
        }else out[j]=-1e110;
        for(int j=0;j<int(v.size());++j){
            out[j]=v[j].active?exp(max(-50.,out[j]-best)):0.;sum+=out[j];
        }
        assert(sum>0.);
        for(double&x:out)x/=sum;
    }
    void apply_factor(int k){
        Factor &f=factors[k];
        vector<Dist> h(s.m);
        for(int i=0;i<s.m;++i){
            distribution(i,prob[i],&f);
            const auto& count=f.statistic[i];
            int lo=INT_MAX,hi=0;
            for(int j=0;j<int(count.size());++j)if(prob[i][j]>0){lo=min(lo,int(count[j]));hi=max(hi,int(count[j]));}
            auto &w=h[i];w.first=lo;w.mass.assign(hi-lo+1,0.);
            for(int j=0;j<int(count.size());++j)if(prob[i][j]>0)w.mass[count[j]-lo]+=prob[i][j];
        }
        auto z=messages(h,f.likelihood,AHC030_COMPONENT_EARLY==9);
        for(int i=0;i<s.m;++i){
            auto &m=f.logarithm[i];
            const double cap=*max_element(z[i].begin(),z[i].end());
            if(cap<1e-280)continue;
            const auto& v=s.shapes[i].pos;
            Vector delta(m.size());
            for(int k=0;k<int(m.size());++k){
                const int j=k-h[i].first;
                const double p=0<=j&&j<int(z[i].size())?z[i][j]/cap:1.;
                const double y=log(max(1e-15,p));
                const double val=(f.dig?.84:.68)*y+(f.dig?.16:.32)*m[k];
                delta[k]=val-m[k];m[k]=val;
            }
            for(int j=0;j<int(v.size());++j)if(v[j].active)logits[i][j]+=delta[f.statistic[i][j]];
        }
        ++stats.messages;
    }
    void add(vector<int> cells,int y){
        Factor f;const int k=cells.size();
        f.dig=k==1;f.o={cells,y};
        if(!f.dig)surveys.push_back(f.o);
        Mask mask;
        for(int c:cells)mask.set(c);
        f.statistic.resize(s.m);f.logarithm.resize(s.m);
        for(int i=0;i<s.m;++i){
            const auto& v=s.shapes[i].pos;int mx=0;
            for(const auto&p:v) {
                const int z=(p.mask&mask).count();
                f.statistic[i].push_back(z);mx=max(mx,z);
            }
            f.logarithm[i].resize(mx+1);
        }
        f.likelihood.resize(s.total+1);
        if(f.dig)f.likelihood[y]=1.;
        else{
            const double noise=sqrt(k*s.eps*(1.-s.eps));
            for(int g=0;g<=s.total;++g)
                f.likelihood[g]=max(1e-280,terminal::response(y,k*s.eps+(1.-2.*s.eps)*g,noise));
        }
        factors.push_back(move(f));++step_count;
        if(Clock::now()<end)apply_factor(factors.size()-1);
        if(factors.size()>1)
            for(int j=0;j<(s.m<=7?4:3)&&Clock::now()<end;++j)
                apply_factor(idx++%(factors.size()-1));
    }
    bool available()const{return s.m>=AHC030_EARLY_MIN_M&&Clock::now()<end&&s.operations<s.L-5;}
    Dist maskstat(const Mask& mask,double& mean,double& var,bool exact)const{
        Dist out{0,{1.}};
        mean=0;var=0;
        for(int i=0;i<s.m;++i)if(!grouped[i]){
            const auto& v=s.shapes[i].pos;
            double mu=0,sq=0;
            Vector h;
            if(exact)h.resize(s.total+1);
            int l=INT_MAX,r=-1;
            for(int j=0;j<int(v.size());++j)if(v[j].active){
                int c=(mask&v[j].mask).count();
                double p=prob[i][j];mu+=c*p;sq+=c*c*p;
                if(exact){h[c]+=p;l=min(l,c);r=max(r,c);}
            }
            mean+=mu;var+=max(0.,sq-mu*mu);
            if(exact)out=step(out,{l,Vector(h.begin()+l,h.begin()+r+1)});
        }
        for(const auto& g:local_groups){
            const auto& x=*g.c;double mu=0,sq=0;int l=INT_MAX,r=-1;
            Vector h;if(exact)h.resize(s.total+1);
            for(int i=0;i<x.count;++i){
                int c=0;for(int j=0;j<int(x.var.size());++j)c+=(mask&s.shapes[x.var[j]].pos[x.small[i][j]].mask).count();
                double w=g.prob[i];mu+=c*w;sq+=c*c*w;
                if(exact){h[c]+=w;l=min(l,c);r=max(r,c);}
            }
            mean+=mu;var+=max(0.,sq-mu*mu);
            if(exact)out=step(out,{l,Vector(h.begin()+l,h.begin()+r+1)});
        }
        return out;
    }
    double exact_info(const Dist& h,int k)const{
        double mi=0;
        const int hi=h.first+h.mass.size()-1;
        const double sg=sqrt(k*s.eps*(1.-s.eps)),a=k*s.eps,b=1.-2*s.eps;
        const int l=max(0,int(floor(a+b*h.first-7.*sg)));
        const int r=max(l,int(ceil(a+b*hi+7.*sg)));
        Vector obs(r-l+1);
        for(int u=0;u<int(h.mass.size());++u)if(h.mass[u]>1e-14){
            double z=a+b*(u+h.first),w=h.mass[u];
            for(int j=l;j<=r;++j){
                double v=terminal::response(j,z,sg);
                if(v<=1e-18)continue;
                mi+=w*v*log(v);obs[j-l]+=w*v;
            }
        }
        for(double x:obs)if(x>0.)mi-=x*log(x);
        return mi;
    }
    int fallback_dig()const{
        int c=-1;double best=-1;
        for(int j=0;j<s.L;++j)if(s.observed[j]<0&&s.lower[j]<s.upper[j]){
            double mt=0,p0=1.;
            for(int i=0;i<s.m;++i){
                double q=0;
                const auto& v=s.shapes[i].pos;
                if(s.shapes[i].cover[j]==s.shapes[i].active_count)q=1.;
                else if(s.shapes[i].cover[j]>0)
                    for(int k=0;k<int(v.size());++k)if(v[k].active&&v[k].mask[j])q+=prob[i][k];
                q=clamp(q,0.,1.);mt+=q*(1.-q);p0*=1-q;
            }
            const double val=mt*(s.lower[j]==0?1.25:.82)+.15*p0*(1.-p0);
            if(val>best)best=val,c=j;
        }
        return c;
    }
    int choose_dig(const Vector& vv,const Vector& p0){
        int cand=-1;double best=-1;
        for(int c=0;c<s.L;++c)if(s.observed[c]<0&&s.lower[c]<s.upper[c]){
            const double q=vv[c]*(s.lower[c]==0?1.25:.80)+.24*p0[c]*(1.-p0[c]);
            if(q>best)best=q,cand=c;
        }
        return cand;
    }
    bool one(int iteration,const vector<terminal::Component>& comps){
        if(!available())return false;
        for(int i=0;i<s.m;++i)distribution(i,prob[i],nullptr);
        use(comps);
        if constexpr(AHC030_ANNEAL>0){
            if(num_survey>=14&&s.operations-last_anneal>=10&&Clock::now()+chrono::milliseconds(22)<end&&wrong_guesses<2){
                last_anneal=s.operations;
                auto deadline=min(end,Clock::now()+chrono::milliseconds(AHC030_ANNEAL==1?45:85));
                auto q=assignment30::refine(s,*this,deadline,&rejected);
                if(q.support.any()){
                    ++assignment30::stats.guesses;
                    if(s.answer(terminal::cells(q.support,s.L))){solved=true;return true;}
                    rejected.insert(q.support);++wrong_guesses;++assignment30::stats.wrong;
                }
            }
        }
        Vector vv(s.L),p0(s.L,1.);
        vector<Vector> local(s.m,Vector(s.L));
        for(int i=0;i<s.m;++i){
            const auto& z=s.shapes[i].pos;auto &v=local[i];
            for(int j=0;j<int(z.size());++j)if(z[j].active){
                double w=prob[i][j];for(int c:z[j].cells)v[c]+=w;
            }
            for(int c=0;c<s.L;++c){double w=clamp(v[c],0.,1.);vv[c]+=w*(1.-w);p0[c]*=1.-w;}
        }
        const int d=choose_dig(vv,p0);
        if(d<0)return false;
        if(num_survey>=AHC030_EARLY_SURVEYS||iteration>=s.L/2||s.observed[d]>=0||step_count>=AHC030_EARLY_SURVEYS+21
            ||(factors.size()>18&&factors.size()%5==4)){
            if(step_count>=AHC030_EARLY_SURVEYS+34)return false;
            auto& z=s;
            const int x=z.dig(d);++stats.drills;add({d},x);return true;
        }
        struct Option{Mask q;double rank;int k;};
        vector<Option> options;
        unordered_set<Mask> done;
        bool dig_first=(s.operations==0&&AHC030_COMPONENT_EARLY==2)||(step_count%6==5&&AHC030_COMPONENT_EARLY==2);
        double dig=0;
        {
            Mask q;q.set(d);
            double u,v;auto h=maskstat(q,u,v,true);
            for(double x:h.mass)if(x>0.)dig-=x*log(x);
            dig+=.11*p0[d]*(1.-p0[d]);
        }
        auto addq=[&](const Mask& q,double boost){
            int k=q.count();
            if(k<2||k>=s.L||!done.insert(q).second)return;
            int repeats=0;
            for(const auto& z:surveys)if(int(z.cells.size())==k){
                bool same=true;for(int c:z.cells)same&=q[c];repeats+=same;
            }
            if(repeats>=2)return;
            double u,var;maskstat(q,u,var,false);
            double noise=k*s.eps*(1.-s.eps)/((1.-2*s.eps)*(1.-2*s.eps));
            const double x=.5*log1p(var/noise)*sqrt(k)*(1.0+boost)/(1.+.15*repeats);
            options.push_back({q,x,k});
        };
        if(!dig_first){
            for(int t=0;t<16;++t){
                Mask z;
                const double cutoff=(t%4==0?.12:t%4==1?.24:t%4==2?.44:.63);
                for(int c=0;c<s.L;++c){
                    if(s.observed[c]>=0)continue;
                    double bias=t%3==0?1.:(.60+min(.65,1.4*vv[c]));
                    if(rng.uniform()<cutoff*bias)z.set(c);
                }
                addq(z,0.);
            }
            for(int a=0;a<2;++a)for(int t=1;t<=3;++t){
                Mask z,u;
                for(int c=0;c<s.L;++c)if(s.observed[c]<0){
                    if((a?c/s.n:c%s.n)*4<t*s.n)z.set(c);else u.set(c);
                }
                addq(z,0.);addq(u,0.);
            }
            for(int r=0;r<10;++r){
                const int i=rng()%s.m;
                const auto& v=s.shapes[i].pos;
                auto draw=[&](){
                    double x=rng.uniform();
                    for(int j=0;j<int(v.size());++j)if((x-=prob[i][j])<=0.&&v[j].active)return j;
                    for(int j=0;j<int(v.size());++j)if(v[j].active)return j;
                    return -1;
                };
                int a=draw(),b=draw();
                if(a==b||a<0||b<0)continue;
                Mask q=v[a].mask&~v[b].mask;
                for(int c=0;c<s.L;++c)if(s.observed[c]>=0)q.reset(c);
                addq(q,.06);
            }
        }
        sort(options.begin(),options.end(),[](const auto&a,const auto&b){return a.rank>b.rank;});
        auto& z=s;
        double best=dig*(AHC030_COMPONENT_EARLY==2?1.05:.72);
        Mask win;
        for(int i=0;i<min(5,int(options.size()))&&Clock::now()<end;++i){
            auto &a=options[i];double mu,v;
            auto h=maskstat(a.q,mu,v,true);
            const double x=exact_info(h,a.k)*sqrt(a.k);
            if(x>best)best=x,win=a.q;
        }
        if(win.any()&&Clock::now()<end){
            vector<int> c;
            for(int i=0;i<s.L;++i)if(win[i])c.push_back(i);
            int y=z.survey(c);++num_survey;++stats.surveys;add(move(c),y);
        }else{
            int y=z.dig(d);++stats.drills;add({d},y);
        }
        return true;
    }
};
void report(){
    if constexpr(AHC030_EARLY_DIAG)cout<<"#EARLY "<<stats.surveys<<' '<<stats.drills<<' '<<stats.messages<<' '<<stats.off<<' '<<stats.complete<<' '<<assignment30::stats.tries<<' '<<assignment30::stats.guesses<<' '<<assignment30::stats.wrong<<' '<<assignment30::stats.proposals<<'\n';
}
}
