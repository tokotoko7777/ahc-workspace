#!/usr/bin/env python3
from pathlib import Path
import hashlib,subprocess,sys
p=Path(__file__).parent
s=(p/'parents/strongProjOpen.cpp').read_bytes()
assert hashlib.sha256(s).hexdigest()=='03c3dcc452ccdd427c03fd6f40957b48690de871a3095c8c7187a6f39158c691'
s=s.decode()
anchor='namespace project30{void print();}'
assert s.count(anchor)==1
s=s.replace(anchor,anchor+' namespace observe30{void print();}')
s=s.replace('component30::report();signatures30::print();project30::print();','component30::report();signatures30::print();project30::print();observe30::print();')
start=r'''
namespace observe30{
int attempts=0,avail=0,miss=0,coAvail=0,coMiss=0,changedAvail=0,changedMiss=0;
void print(){cout<<"#OC "<<attempts<<' '<<avail<<' '<<miss<<' '<<coAvail<<' '<<coMiss<<' '<<changedAvail<<' '<<changedMiss<<'\n';}
}
'''
assert 'namespace project30 {' in s
s=s.replace('namespace project30 {',start+'\nnamespace project30 {',1)
j=s.index('int compressed_query(')
prefix,s=s[:j],s[j:]
anchor='    const bool old_modeled=!missing[old];'
assert s.count(anchor)==1
s=s.replace(anchor,anchor+'\n    ++observe30::attempts;observe30::avail+=old_modeled;observe30::miss+=!old_modeled;')
anchor='    return ret(answer);'
assert s.count(anchor)==1
s=s.replace(anchor,'''    observe30::coAvail+=old_modeled;observe30::coMiss+=!old_modeled;
    observe30::changedAvail+=old_modeled&&answer!=old;
    observe30::changedMiss+=!old_modeled&&answer!=old;
'''+anchor)
out=Path(sys.argv[1])
out.with_suffix('.cpp').write_text(prefix+s)
subprocess.run(['g++','-std=gnu++23',out.with_suffix('.cpp'),'-o',out],check=True)
