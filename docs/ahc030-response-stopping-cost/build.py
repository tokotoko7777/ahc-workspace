from pathlib import Path
import argparse,hashlib,subprocess,concurrent.futures
p=argparse.ArgumentParser()
p.add_argument('out',type=Path)
p.add_argument('arms',nargs='+')
a=p.parse_args()
d=Path(__file__).resolve().parent
a.out.mkdir(exist_ok=True)
pin={'strong':'af116d45042d308d66175f34932712106e9709231484ccb69dc81e3e7080efc3',
     'heavy':'b4bf6af48b99758fe5862c608ac1b4e24ce30a9f644ba6e1d8e745a5c8f551d3',
     'official_best':'ffe2054ee2131cf43c2c8517fb7f88b3615e719568bfa4bfb5e7478b2aeea9c0'}
modes={'shadow':0,'one':1,'two':2}
join={'joinShadow':0,'joinRisk':1,'joinReady':2,'joinTape':0}
def build(n):
    s=n if n in pin else 'strong'
    raw=(d/'parents'/f'{s}.cpp').read_bytes()
    assert hashlib.sha256(raw).hexdigest()==pin[s]
    text=raw.decode()
    if n in modes:
        text=text.replace('    double eps;\n  vector<Shape>', '    double eps;\n  vector<Shape>') # checked explicit insert below
        text=text.replace('  double eps;\n  vector<Shape>','  double eps,stop_paid=0.;\n  vector<Shape>',1)
        text=text.replace('    ++spent;\n','    ++spent;stop_paid+=1.;\n',1)
        text=text.replace('    cout<<"q "<<cells.size();','    stop_paid+=1./sqrt(cells.size());\n    cout<<"q "<<cells.size();',1)
        text=text.replace('    return val==1;','    if(val!=1)stop_paid+=1.;\n    return val==1;',1)
        text=text.replace('struct Guard {', (d/'stop.inc').read_text()+'\nstruct Guard {',1)
        text=text.replace('    auto z=st;\n','    stop30::report();\n    auto z=st;\n',1)
        text=text.replace('        if(guess){\n            ++st.guess;','        stop30::apply(s,b,pool,k,guess,guess_group,guard.guess_bound-st.wrong,s.stop_paid,stop);\n        if(guess){\n            ++st.guess;',1)
        assert text.count('stop_paid')==5 and text.count('stop30::apply')==1
        text=f'#define STOP30_MODE {modes[n]}\n'+text
    if n in join:
        text=text.replace('namespace signatures30 {void print();}', 'namespace signatures30 {void print();} namespace joinstop30 {void report();}',1)
        text=text.replace('component30::report();signatures30::print();','component30::report();signatures30::print();joinstop30::report();',1)
        text=text.replace('namespace terminal {\nvoid improved(', (d/('join_tape.inc' if n=='joinTape' else 'join_stop.inc')).read_text()+'\nnamespace terminal {\nvoid improved(',1)
        text=text.replace('        if(q<0)break;\n        s.dig(q);','        if(q<0)break;\n        if(got_join&&s.m>=4)q=joinstop30::choose(s,zs,weight,jmust,jmay,q,stop);\n        s.dig(q);',1)
        assert text.count('joinstop30::choose')==1
        text=f'#define STOP30_JOIN_MODE {join[n]}\n'+text
    f=a.out/f'{n}.cpp'
    f.write_text(text)
    subprocess.run(['g++','-std=gnu++23',f,'-o',a.out/n],check=True)
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as e:
    for x in e.map(build,a.arms): pass
