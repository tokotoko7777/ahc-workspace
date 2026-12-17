import argparse
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--base',type=Path,default=Path('run/engine.cpp'))
p.add_argument('--out',type=Path,default=Path('run/alias_engine.cpp'))
a=p.parse_args()
p0=Path(__file__).parent
s=a.base.read_text();begin=s.index('struct WildCompile {');end=s.index('\nstruct Stats056',begin)
w=s[begin:end]
w=w.replace('WildCompile','AliasReverse')
def swap(a,b):
 global w
 assert w.count(a)==1,(a,w.count(a))
 w=w.replace(a,b)
swap('int64_t guard_redirect=0,guard_visits=0;', '''int64_t guard_redirect=0,guard_visits=0;
    int64_t aliasMissing=0,aliasEligible=0,aliasCompared=0,aliasWitness=0,aliasPredicted=0,aliasAdded=0,aliasUse=0;''')
swap('int guard=0){','''int guard=0,int aliasMode=0,int aliasDepth=6){
        assert(!aliasMode||!road);''')
swap('bound_next,all_next;', 'bound_next,all_next,aliasLink;')
swap('a.rules.reserve(len);','a.rules.reserve(len);aliasLink.reserve(len);')
swap('assert(map.stamp[i]!=map.epoch);','aliasLink[id]=map.stamp[i]==map.epoch?map.symbol[i]:-1;')
swap('int previous=i?p.positions[i-1]:-1,id=-1;', '''int previous=i?p.positions[i-1]:-1,id=-1,aliasQ=-1;
            AliasProjection chosenProjection;''')
swap('else if(open[f]>=0&&style!=1){id=open[f];set(id,color);++bound;}',
     'else if(open[f]>=0&&style!=1){id=open[f];set(id,color);++bound;}\n'+(p0/'alias_action.inc').read_text())
swap('if(guard){','if(aliasQ>=0)opt=aliasQ;\n            if(guard){')
swap('bound_next.push_back(-1);','bound_next.push_back(-1);aliasLink.push_back(-1);')
s=s[:end]+'\n'+(p0/'alias_project.inc').read_text()+'\n'+w+s[end:]
a.out.write_text(s)
