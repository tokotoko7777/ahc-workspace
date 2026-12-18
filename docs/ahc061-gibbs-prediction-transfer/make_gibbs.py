from pathlib import Path
src=Path('prior/ahc061-rival-gate-20261217/ahc061-multiplayer-reselection/candidate.cpp').read_text()
src=src.replace('#define CHOICE 1','#define CHOICE 0',1)
src='''#ifndef GIBBS
#define GIBBS 1
#endif
'''+src
def sub(a,b):
    global src
    assert src.count(a)==1,(a,src.count(a))
    src=src.replace(a,b)
sub('    void mature(int p){',Path('gibbs.inc').read_text()+'    void mature(int p){')
sub('            const bool fresh=(i%9==0);\n            for(int k=0;k<5;++k){',
    '''            const bool fresh=(i%9==0);
            if constexpr(GIBBS!=0)if(M>2&&!fresh){
                const int axis=int(uniform()*4);
                const double eps=use_eps()&&GIBBS!=3?eps_pick(p,at,uniform()):x[4];
                const auto cuts=evidence_axis(observations,x,axis,eps);
                y[axis]=evidence_draw(cuts,uniform());
                ++gibbs_moves;gibbs_cut_count+=cuts.n;
                if(EPS_ALIAS&&same_evidence(observations,x,y)){
                    ++gibbs_aliases;
                    if(use_eps())relocated_eps[i]=eps_post[p][at];
                    logs[i]=history_log[p][at];
                }else if(use_eps()){
                    auto q=eps_refit(observations,y);
                    relocated_eps[i]=q;
                    logs[i]=std::log(q.sum);y[4]=q.mean;
                }else{
                    logs[i]=0.;
                    for(const auto& a:observations)logs[i]+=log_likelihood(a,y);
                }
                relocated[i]=y;
                continue;
            }
            for(int k=0;k<5;++k){''')
sub('    if(trace)std::cerr<<"Reselect "',
    '''    if(trace)std::cerr<<"Bridge "<<p.gibbs_moves<<' '<<p.gibbs_cut_count<<' '<<p.gibbs_aliases<<' '<<p.adapt_rounds<<'\\n';
    if(trace)std::cerr<<"Reselect "''')
Path('gibbs.cpp').write_text(src)
