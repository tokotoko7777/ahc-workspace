from pathlib import Path
p=Path(__file__).resolve().parent
s=(p/'candidate.cpp').read_text()
def edit(a,b):
    global s
    assert s.count(a)==1,(a[:90],s.count(a))
    s=s.replace(a,b)
edit('''#ifndef SAMPLE_EPS
#define SAMPLE_EPS 1
#endif''','''#ifndef SAMPLE_EPS
#define SAMPLE_EPS 1
#endif
#ifndef EPS_ALIAS
#define EPS_ALIAS 0
#endif''')
edit('''    std::array<std::array<EDist,profiles>,8> eps_post;''','''    std::array<std::array<EDist,profiles>,8> eps_post;
    long long eps_tests=0,eps_hits=0;
    bool same_evidence(const std::vector<RealObservation>& obs,
                        const std::array<double,5>& x,const std::array<double,5>& y)const{
        // If the current affine likelihood sequence did not change, its
        // conditional noise posterior and marginal weight are exactly reusable.
        for(const auto& r:obs)if(likelihood_factor(r,x)!=likelihood_factor(r,y))return false;
        return true;
    }''')
edit('''                EDist trial;
                if(use_eps()){trial=eps_refit(observations,y);z=std::log(trial.sum);}
                else for(const auto& real:observations)z+=log_likelihood(real,y);''','''                EDist trial;
                if(use_eps()){
                    ++eps_tests;
                    if(EPS_ALIAS && same_evidence(observations,x,y)){
                        trial=post;z=v;++eps_hits;
                    }else{trial=eps_refit(observations,y);z=std::log(trial.sum);}
                }
                else for(const auto& real:observations)z+=log_likelihood(real,y);''')
(p/'candidate.cpp').write_text(s)
