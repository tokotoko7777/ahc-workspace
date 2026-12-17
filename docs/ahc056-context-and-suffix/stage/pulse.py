import argparse
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('--base',type=Path,default=Path('run/alias_engine.cpp'))
p.add_argument('--out',type=Path,default=Path('run/pulse_engine.cpp'))
a=p.parse_args();s=a.base.read_text()
idx=s.index('struct AliasReverse {')
prefix,s=s[:idx],s[idx:]
def change(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b)
change('struct AliasReverse {','struct AliasTrigger {int i,q,gain,peak;};\nstruct AliasReverse {')
change('int aliasMode=0,int aliasDepth=6){','''int aliasMode=0,int aliasDepth=6,vector<AliasTrigger>* triggers=nullptr,
                    int forceI=-1,int forceQ=-1){''')
change('if(i>=3&&previous!=v){','''if(aliasMode==2&&i==forceI){
                        assert(forceQ>=0&&forceQ<Q&&load[forceQ]<cap);
                        aliasQ=forceQ;id=-1;++aliasAdded;
                    } else if(aliasMode!=2&&i>=3&&previous!=v){''')
change('if(aliasQ>=0){++aliasWitness;aliasPredicted+=base.rows-chosenProjection.rows;}',
       '''if(aliasQ>=0){
                                    ++aliasWitness;aliasPredicted+=base.rows-chosenProjection.rows;
                                    if(triggers)triggers->push_back({i,aliasQ,base.rows-chosenProjection.rows,chosenProjection.peak});
                                }''')
a.out.write_text(prefix+s)
