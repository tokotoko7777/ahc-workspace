from pathlib import Path
import sys
h=Path(__file__).resolve().parent
s=(h/'old.cpp').read_text()
def sub(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
sub('struct State {',(h/'cdf_residual.hpp').read_text().replace('#pragma once','')+'\nstruct State {')
sub('    struct Shock {',(h/'rival.inc').read_text()+'\n    struct Shock {')
sub('            while(k<profiles-1&&(u-=weights[p][k])>0)++k;', '''            if(M>2&&eps_mode){
                const auto draw=ahc::cdf_residual(weights[p],u);
                assert(draw.index<profiles);
                k=draw.index;
                u=draw.residual*weights[p][k];
            }else{
                while(k<profiles-1&&(u-=weights[p][k])>0)++k;
            }''')
sub('            else c.noise[p]=-1;','''            else c.noise[p]=-1;
            if(M>2&&eps_mode==2)c.noise[p]=-1;''')
sub('        if(EXACT_ROOT)root_for_value=compact(s);','''        if(EXACT_ROOT)root_for_value=compact(s);
        RootStats after;
        if(rival_mode&&M>2)after=root_value(root_for_value,probs,turn);''')
sub('                value=value*(1.-gross)+gross*delta.mean;','''                const double immediate=rival_mode&&M>2&&!shadow_mode?after.mean[a]:delta.mean;
                value=value*(1.-gross)+gross*immediate;''')
sub('    const auto end=start+std::chrono::milliseconds(p.mode?p.budget_ms:1600);\n    if(!p.init()) return 0;', '''    if(!p.init()) return 0;
    if(p.M>2){
        p.budget_ms=1250;
        p.paths=88;
#ifdef STUDY
        if(argc>2)p.paths=std::atoi(argv[2]);
        if(argc>5)p.budget_ms=std::atoi(argv[5]);
        if(argc>7)p.rival_mode=std::atoi(argv[7]);
        if(argc>8)p.eps_mode=std::atoi(argv[8]);
        if(argc>9)p.shadow_mode=std::atoi(argv[9]);
        if(argc>10)p.policy_mode=std::atoi(argv[10]);
#endif
    }
    const auto end=start+std::chrono::milliseconds(p.mode?p.budget_ms:1600);''')
sub('    std::cerr<<"Raw score = "', '''    if(trace)std::cerr<<"Reselect "<<p.root_samples<<' '<<p.root_tests<<' '<<p.root_switches<<' '<<p.root_flips<<' '<<p.diag_checksum<<'\\n';
    std::cerr<<"Raw score = "''')
Path(sys.argv[1]).write_text(s)
