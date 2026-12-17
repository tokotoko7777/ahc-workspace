"""Next hypothesis, isolated from the frozen candidate. Run only on separate experiments."""
from pathlib import Path
import sys,hashlib
src=Path(__file__).with_name('candidate.cpp')
assert hashlib.sha256(src.read_bytes()).hexdigest()=='1b7c9218ab7017b3f0d826ca1380d71a425491233d57c08573f150131fcc53e2'
s=src.read_text()
def sub(x,y):
    global s
    assert s.count(x)==1,x
    s=s.replace(x,y)
sub('#define CHOICE 1','#define CHOICE 0')
s='''// Independent rollout-only experiment, NOT the earlier frozen candidate.
#ifndef GUARD
#define GUARD 1
#endif
// 0 = original; 1 = protect by attacking Lv>=2;
// 2 = all ways to stay; 3 = "any attacker" ablation (instead of exactly one).
'''+s
sub('        int move=0;\n    };\n    Greedy opponent','''        int move=0;
        double exposed=0;
    };
    Greedy opponent''')
sub('        Mask choices=legal(b,p);','''        const Mask cluster=connected(b,p);
        const Mask can=(cluster|grow(cluster))&all;
        const Mask choices=can&(~b.occupied|bit(b.piece[p]));''')
sub('        return {winners,choices,w[4]/pop(choices),(1-w[4])/pop(winners),select(q,int(r2*pop(q)))};', '''        Greedy g{winners,choices,w[4]/pop(choices),(1-w[4])/pop(winners),select(q,int(r2*pop(q)))};
        if(M>2 && guard && (can&bit(b.piece[0]))) {
            const int a=b.piece[0];
            const double val=V[a]*w[b.level[a]==1?2:3];
            const double greedy=val>best?1.:val==best?1./(pop(winners)+1):0.;
            // The sampled future action, r1 and r2 are never exposed to own().
            // Use the public particle's mean noise, not the hidden draw.
            g.exposed=w[4]/(pop(choices)+1)+(1-w[4])*greedy;
        }
        return g;''')
sub('    int own(const Compact& b,const std::array<Greedy,8>& foe,int turn,int style)const{','''    int guard=GUARD;
    double pressure(const Compact& b,const std::array<Greedy,8>& foe,int high)const{
        const int home=b.piece[0],v=V[home];
        double none=1.,cost=0.,once=0.;
        for(int p=1;p<M;p++)if(double hit=foe[p].exposed){
            const int push=b.level[home]>1?0:std::max(0,b.score[p]+v-high);
            const double harm=v+double(b.score[0])/high*push;
            cost=cost*(1-hit)+none*hit*harm;
            once=once*(1-hit)+none*hit;
            none*=1-hit;
        }
        return guard==3&&once>0?(1-none)*cost/once:cost;
    }
    int own(const Compact& b,const std::array<Greedy,8>& foe,int turn,int style)const{''')
i=s.index('    int own(const Compact&')
j=s.index('    // A frame depends',i)
old=s[i:j]
new=old.replace('        double best=-1;', '''        const double risk=(guard&&M>2&&turn+1<T)?pressure(b,foe,high):0.;
        double best=-1;''').replace('            if(val>best)best=val,choice=a;', '''            if(risk>0.){
                // Repeated strikes immobilize our pawn while reducing a rival.
                // Lower the credit: the next board may change, or we may defend.
                const double stay=guard==2?(a==b.piece[0]|| (o!=0&&lv>1)?1.:o==0?0.:1-safe):
                                  (o!=0&&lv>1?safe:0.);
                const double bonus=.65*stay*risk;
                if(shadow_mode)diag_checksum+=bonus;
                else val+=bonus;
            }
            if(val>best)best=val,choice=a;''')
assert 'pressure(b,foe' in new and 'diag_checksum+=bonus' in new
sub(old,new)
sub('        if(argc>10)p.policy_mode=std::atoi(argv[10]);','''        if(argc>10)p.policy_mode=std::atoi(argv[10]);
        if(argc>11)p.guard=std::atoi(argv[11]);''')
Path(sys.argv[1]).write_text(s)
