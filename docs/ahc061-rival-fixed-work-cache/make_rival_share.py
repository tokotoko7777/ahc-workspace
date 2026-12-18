from pathlib import Path
s=Path('prior/ahc061-rival-gate-20261217/ahc061-multiplayer-reselection/candidate.cpp').read_text()
s=s.replace('#define CHOICE 1','#define CHOICE 0',1)
s='''#ifndef RIVAL_SHARE
#define RIVAL_SHARE 1
#endif
#ifndef APPEND_WINDOW
#define APPEND_WINDOW 0
#endif
'''+s
def sub(a,b):
    global s
    assert s.count(a)==1,(a,s.count(a))
    s=s.replace(a,b)
sub('''    Greedy opponent(const Compact& b,int p,int model,double r1,double r2,double noise=-1)const{
        Mask choices=legal(b,p);
        const auto& w=profile(p,model);
        double best=-1;Mask winners=0;
        Mask us=choices&b.mine[p],empty=choices&b.unclaimed;
        Mask other=choices&~(us|empty);
        std::array<Mask,5> cats{empty,us&~b.full,other&b.one,other&~b.one,us&b.full};''','''    Greedy opponent_for(int p,int model,double r1,double r2,double noise,Mask choices,
                         const std::array<Mask,5>& cats)const{
        const auto& w=profile(p,model);
        double best=-1;Mask winners=0;''')
sub('    struct Frame{\n',Path('rival-share.inc').read_text()+'''
    Greedy opponent(const Compact& b,int p,int model,double r1,double r2,double noise=-1)const{
        const Mask choices=legal(b,p);
        const auto key=see_rival(b,p,choices);
        return opponent_for(p,model,r1,r2,noise,choices,key.categories());
    }
    struct Frame{
''')
sub('        const int end_work=std::min(work+EXTRA_FINAL,256);',
    '        const int end_work=std::min(work+EXTRA_FINAL+(M>2?APPEND_WINDOW:0),256);')
sub('        for(int sample=0;sample<end_work;++sample){',
    '''        std::conditional_t<RIVAL_SHARE!=0,std::array<std::array<RivalFrame,8>,12>,std::monostate> frames;
        for(int sample=0;sample<end_work;++sample){''')
sub('''                            foe[p]=opponent(b,p,c.type[p],c.frame[d].r1[p],c.frame[d].r2[p],c.noise[p]);
                            actions[p]=foe[p].move;''',
    '''                            if constexpr(RIVAL_SHARE) {
                                if(M>2)foe[p]=share_rival(b,p,c.type[p],c.frame[d].r1[p],c.frame[d].r2[p],c.noise[p],frames[d][p],sample+1);
                                else foe[p]=opponent(b,p,c.type[p],c.frame[d].r1[p],c.frame[d].r2[p],c.noise[p]);
                            }else{
                                ++rival_asks;
                                foe[p]=opponent(b,p,c.type[p],c.frame[d].r1[p],c.frame[d].r2[p],c.noise[p]);
                            }
                            actions[p]=foe[p].move;''')
sub('    if(trace)std::cerr<<"Reselect "',
    '''    if(trace)std::cerr<<"Bridge "<<p.rival_asks<<' '<<p.rival_avoided_trace<<' '<<p.rival_avoided_bfs<<' '<<p.rival_populated<<'\\n';
    if(trace)std::cerr<<"Reselect "''')
# g++ rejects non-dependent access to monostate in a discarded branch.
s=s.replace('std::conditional_t<RIVAL_SHARE!=0,std::array<std::array<RivalFrame,8>,12>,std::monostate> frames;',
            '[[maybe_unused]] std::array<std::array<RivalFrame,8>,12> frames;',1)
Path('rival-share.cpp').write_text(s)
