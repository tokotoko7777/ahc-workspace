"""Remove the broad action arm and isolate static exposure from attack value."""
from pathlib import Path
import hashlib,sys
s=Path(sys.argv[1]).read_text()
assert hashlib.sha256(s.encode()).hexdigest()=='bcc084e0297b725b0ac9ecb5a88791a7081674f608548af38e8b1a6283ad53a5'
def replace(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
replace('// 2 = all ways to stay; 3 = "any attacker" ablation (instead of exactly one).',
'''// 2 = generic attack boost; 3 = "any attacker" ablation;
// 4 = fixed exposure probability applied to home tile;
// 5 = all failed and successful attacks hold the old position.
// Only strikes on opposing cells of level >= 2 receive a bonus.''')
replace('if(M>2 && guard && (can&bit(b.piece[0]))) {','if(M>2 && U>1 && guard && (can&bit(b.piece[0]))) {')
replace('    double pressure(const Compact& b,const std::array<Greedy,8>& foe,int high)const{','''    struct Odds {
        double zero=1.,one=0.,many=0.,cost=0.;
    };
    Odds distribution(const Compact& b,const std::array<Greedy,8>& foe,int high)const{''')
replace('        return guard==3&&once>0?(1-none)*cost/once:cost;', '''        return {none,once,std::max(0.,1-none-once),cost};
    }
    double pressure(const Compact& b,const std::array<Greedy,8>& foe,int high)const{
        auto z=distribution(b,foe,high);
        return guard==3&&z.one>0?(z.one+z.many)*z.cost/z.one:z.cost;
    }
    double bonus(const Compact& b,int a,double harm,double safe,double risk,int turn)const{
        if(!guard || M<=2 || U<=1 || turn+1>=T || b.owner[a]==0 || b.owner[a]>=M || b.level[a]<2)return 0.;
        const int home=b.piece[0];
        const double base=guard==2?.20*V[a]*harm:guard==4?.20*V[home]:risk;
        return .65*(guard==5?1.:safe)*base;''')
replace('const double risk=(guard&&M>2&&turn+1<T)?pressure(b,foe,high):0.;','''const double risk=(guard&&M>2&&U>1&&turn+1<T)?pressure(b,foe,high):0.;
        // Keep common exposure work live for ALL control arms.
        if(guard)diag_checksum+=risk;''')
i=s.index('            if(risk>0.){',s.index('    int own(const Compact&'))
j=s.index('            if(val>best)best=val,choice=a;',i)
s=s[:i]+'''            if(guard&&o!=0&&lv>1){
                const double reward=bonus(b,a,harm,safe,risk,turn);
                if(shadow_mode)diag_checksum+=reward;
                else val+=reward;
            }
'''+s[j:]
Path(sys.argv[2]).write_text(s)
