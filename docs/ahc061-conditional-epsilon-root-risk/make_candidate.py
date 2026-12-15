from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'adaptive_prior.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:90],s.count(a))
    s=s.replace(a,b)
edit('struct State {','''#ifndef INTEGRATE_EPS
#define INTEGRATE_EPS 0
#endif
#ifndef SAMPLE_EPS
#define SAMPLE_EPS 1
#endif
#ifndef CONTROL_VARIATE
#define CONTROL_VARIATE 0
#endif
#ifndef PAIR_RACING
#define PAIR_RACING 0
#endif
#ifndef RISK_GATE
#define RISK_GATE 0
#endif
struct State {''')
edit('''    int adaptive_trials=0''',(p/'conditional_epsilon.inc').read_text()+'''    int adaptive_trials=0''')
edit('''        prepare_groups();''','''        if constexpr(INTEGRATE_EPS) {
            eps_setup();
            for(int p=1;p<M;++p)for(int k=0;k<profiles;++k)
                eps_post[p][k]=eps_start(),mutable_param[p][k][4]=.3;
        }
        prepare_groups();''')
edit('''    static double log_likelihood(const RealObservation& r,const std::array<double,5>& model){''','''    static double likelihood_factor(const RealObservation& r,const std::array<double,5>& model){''')
edit('''        const double eps=model[4];
        const double L=eps+(at==best ? r.legal*(1-eps)/ties:0.);
        return std::log(L);''','''        return at==best ? double(r.legal)/ties : 0.;
    }
    static double log_likelihood(const RealObservation& r,const std::array<double,5>& model){
        const double eps=model[4],a=likelihood_factor(r,model);
        return std::log(eps+(1-eps)*a);''')
edit('''        std::array<double,profiles> logs;''','''        std::array<double,profiles> logs;
        std::array<EDist,profiles> relocated_eps;''')
edit('''            for(int k=0;k<5;++k)valid&=y[k]>=(k==4?.1:.3)&&y[k]<=(k==4?.5:1.);
            double v=history_log[p][at];''','''            for(int k=0;k<(INTEGRATE_EPS?4:5);++k)valid&=y[k]>=(k==4?.1:.3)&&y[k]<=(k==4?.5:1.);
            double v=history_log[p][at];
            EDist post;
            if constexpr(INTEGRATE_EPS)post=eps_post[p][at];''')
edit('''                for(const auto& real:observations)z+=log_likelihood(real,y);
                if(std::log(uniform())<z-v){x=y;v=z;++adaptive_accept;}''','''                EDist trial;
                if constexpr(INTEGRATE_EPS){trial=eps_refit(observations,y);z=std::log(trial.sum);}
                else for(const auto& real:observations)z+=log_likelihood(real,y);
                if(std::log(uniform())<z-v){
                    x=y;v=z;++adaptive_accept;
                    if constexpr(INTEGRATE_EPS)post=trial;
                }''')
edit('''            relocated[i]=x;logs[i]=v;
        }
        mutable_param[p]=relocated;history_log[p]=logs;''','''            if constexpr(INTEGRATE_EPS){x[4]=post.mean;relocated_eps[i]=post;}
            relocated[i]=x;logs[i]=v;
        }
        mutable_param[p]=relocated;history_log[p]=logs;
        if constexpr(INTEGRATE_EPS)eps_post[p]=relocated_eps;''')
edit('''                double ell=log_likelihood(obs,profile(p,k));
                history_log[p][k]+=ell;sum+=weights[p][k]*=std::exp(ell);''','''                if constexpr(INTEGRATE_EPS){
                    EDist& q=eps_post[p][k];
                    const double prior=q.sum;
                    eps_step(q,likelihood_factor(obs,profile(p,k)));
                    mutable_param[p][k][4]=q.mean;
                    history_log[p][k]=std::log(q.sum);
                    sum+=weights[p][k]*=q.sum/prior;
                }else{
                    double ell=log_likelihood(obs,profile(p,k));
                    history_log[p][k]+=ell;sum+=weights[p][k]*=std::exp(ell);
                }''')
edit('''    Greedy opponent(const Compact& b,int p,int model,double r1,double r2)const{''','''    Greedy opponent(const Compact& b,int p,int model,double r1,double r2,double noise=-1)const{''')
edit('''        Mask q=r1<w[4]?choices:winners;''','''        Mask q=r1<(noise<0?w[4]:noise)?choices:winners;''')
edit('''        std::array<int,8> type{};
        std::array<Frame,12> frame;''','''        std::array<int,8> type{};
        std::array<double,8> noise{};
        std::array<Frame,12> frame;''')
edit('''            c.type[p]=k;
        }
        for(int d=0;d<depth;''','''            c.type[p]=k;
            if constexpr(INTEGRATE_EPS&&SAMPLE_EPS)c.noise[p]=eps_pick(p,k,u/std::max(1e-300,weights[p][k]));
            else c.noise[p]=-1;
        }
        for(int d=0;d<depth;''')
edit('''    double compact_value(const Compact&''',(p/'variance.inc').read_text()+'''    double compact_value(const Compact&''')
edit('''        for(int j=0;j<limit;++j)active[j]=j;
        int best=0''','''        const bool do_cv=CONTROL_VARIATE&&(RISK_GATE==0||(RISK_GATE==1?M==2:M>=3));
        std::array<Shock,24> shock{};
        std::array<std::array<double,256>,24> tape;
        for(int j=0;j<limit;++j){
            active[j]=j;
            if(do_cv)shock[j]=counterfactual(init,ranks[j].second,forecast_probs);
        }
        int best=0''')
edit('''        const int end_work=work+EXTRA_FINAL;''','''        const int end_work=std::min(work+EXTRA_FINAL,256);''')
edit('''                        opponent(init,p,c.type[p],c.frame[0].r1[p],c.frame[0].r2[p]).move;''','''                        opponent(init,p,c.type[p],c.frame[0].r1[p],c.frame[0].r2[p],c.noise[p]).move;''')
edit('''                            foe[p]=opponent(b,p,c.type[p],c.frame[d].r1[p],c.frame[d].r2[p]);''','''                            foe[p]=opponent(b,p,c.type[p],c.frame[d].r1[p],c.frame[d].r2[p],c.noise[p]);''')
edit('''                sum[j]+=horizon>2?.82*tail+.18*integral:tail;
                ++used[j];''','''                double r=horizon>2?.82*tail+.18*integral:tail;
                if(do_cv){
                    const double unseen=shock[j].mean-root_sample(shock[j],first,ranks[j].second);
                    r+=(CONTROL_VARIATE==2?.75:1.)*unseen;
                }
                if constexpr(PAIR_RACING)tape[j][sample]=r;
                sum[j]+=r;
                ++used[j];''')
edit('''                num=4;
            }
            if(sample+1==work*3/4&&num>2){''','''                int keep=4;
                if constexpr(PAIR_RACING)keep=keep_width(active,num,keep,sample+1,val,tape);
                num=keep;
            }
            if(sample+1==work*3/4&&num>2){''')
edit('''                num=2;
            }
        }
        if(use_visible''','''                int keep=2;
                if constexpr(PAIR_RACING)keep=keep_width(active,num,keep,sample+1,val,tape);
                num=keep;
            }
        }
        if(use_visible''')
edit('''    int mode=0,budget_ms=LIMIT_MS''','''    static int keep_width(const std::array<int,24>& active,int n,int base,int samples,
           const std::array<double,24>& val,const std::array<std::array<double,256>,24>& tape){
        const int leader=active[0];
        int keep=base;
        for(int i=base;i<std::min(n,base+2);++i){
            const int j=active[i];
            double sum=0,sq=0;
            for(int z=0;z<samples;++z){const double x=tape[leader][z]-tape[j][z];sum+=x;sq+=x*x;}
            const double se=std::sqrt(std::max(0.,sq-sum*sum/samples)/(samples*(samples-1.)));
            if(val[leader]-val[j]<1.1*se)keep=i+1;
        }
        return keep;
    }
    int mode=0,budget_ms=LIMIT_MS''')
(p/'candidate.cpp').write_text(s)
