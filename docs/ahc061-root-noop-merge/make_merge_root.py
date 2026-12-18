from pathlib import Path
src=Path('prior/ahc061-rival-gate-20261217/ahc061-multiplayer-reselection/candidate.cpp').read_text()
src=src.replace('#define CHOICE 1','#define CHOICE 0',1)
src='''#ifndef COALESCE
#define COALESCE 1
#endif
#ifndef LATE_PATHS
#define LATE_PATHS 0
#endif
'''+src
def sub(a,b):
    global src
    assert src.count(a)==1,(a,src.count(a))
    src=src.replace(a,b)
sub('    using Scores=std::array<int,8>;', '''    struct RootZero {
        Mask f=0;
        bool inert(const Compact& c,int a,int cap) const {
            return (c.owner[a]!=0&&(f&bit(a)))||
                   (a==c.piece[0]&&c.level[a]==cap);
        }
    };
    RootZero root_zero(const Compact& c,const std::array<int,8>& first) const {
        Mask seen=0,dups=0,owns=0;
        for(int p=1;p<M;++p){
            const int a=first[p]; const Mask z=bit(a);
            dups|=seen&z;seen|=z;
            if(c.owner[a]==p)owns|=z;
        }
        return {dups|owns};
    }
    using Scores=std::array<int,8>;''')
sub('    long long belief_lookups=0,belief_aliases=0,belief_turns=0;', '''    long long belief_lookups=0,belief_aliases=0,belief_turns=0;
    long long root_total=0,root_shared=0,root_saved=0;''')
sub('        const int end_work=std::min(work+EXTRA_FINAL,256);',
    '        const int end_work=std::min(work+EXTRA_FINAL+(M>2?LATE_PATHS:0),256);')
sub('            for(int i=0;i<num;++i){\n                const int j=active[i];',
    '''            RootZero zero;
            if constexpr(COALESCE)if(M>2)zero=root_zero(init,first);
            bool previously=false;
            double common=0.,common_integral=0.;
            for(int i=0;i<num;++i){
                const int j=active[i];
                const int a=ranks[j].second;
                const bool inert=COALESCE&&M>2&&!adjust&&!use_visible&&zero.inert(init,a,U);
                ++root_total;
                if(inert&&previously){
                    ++root_shared;root_saved+=horizon;
                    double r=horizon>2?.82*common+.18*common_integral:common;
                    if(do_cv){
                        const double unseen=shock[j].mean-root_sample(shock[j],first,a);
                        r+=(CONTROL_VARIATE==2?.75:1.)*unseen;
                    }
                    if constexpr(PAIR_RACING)tape[j][sample]=r;
                    sum[j]+=r;
                    ++used[j];
                    double blending=mode==4?.18:mode>=5?.65:.42;
                    if((policy_mode==6||policy_mode==9||policy_mode==10)&&M>2)blending=.15;
                    val[j]=sum[j]/used[j]+ranks[j].first*blending;
                    continue;
                }''')
sub('                double tail=ACCESS_LEAF?frontier_value(b,scale,t+horizon):compact_value(b,scale);',
    '''                double tail=ACCESS_LEAF?frontier_value(b,scale,t+horizon):compact_value(b,scale);
                if(inert){previously=true;common=tail;common_integral=integral;}''')
sub('    if(trace)std::cerr<<"Reselect "',
    '''    if(trace)std::cerr<<"Bridge "<<p.root_total<<' '<<p.root_shared<<' '<<p.root_saved<<' '<<p.visited<<'\\n';
    if(trace)std::cerr<<"Reselect "''')
Path('merge-root.cpp').write_text(src)
