from pathlib import Path
import argparse,hashlib,subprocess
P=Path(__file__).resolve().parent
p=argparse.ArgumentParser()
p.add_argument('output',type=Path);p.add_argument('arms',nargs='+')
a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
pin={'official_best':'ffe2054ee2131cf43c2c8517fb7f88b3615e719568bfa4bfb5e7478b2aeea9c0',
     'strong':'af116d45042d308d66175f34932712106e9709231484ccb69dc81e3e7080efc3',
     'strongProjOpen':'03c3dcc452ccdd427c03fd6f40957b48690de871a3095c8c7187a6f39158c691',
     'strongProjShadow':'d1ad49aa9adee5e62675ea1c740d1a4ef19d3e4ea482ae5f9195ed198f1bbe62'}
options={'sameShadow':(0,0,0),'sameAvailable':(1,0,0),'sameOpen':(2,0,0),'sameUpper':(3,0,0),
    'boundShadow':(0,1,0),'boundAvailable':(1,1,0),'boundUpper':(3,1,0),
    'heavyAvailable':(1,0,0), 'traceOpen':(2,0,1),'traceUpper':(3,0,1),'coolShadow':(0,1,0),'coolAvailable':(1,1,0),'coolUpper':(3,1,0)}
for x in a.arms:
 src=x if x in pin else 'strong' if x=='heavy' else 'strongProjOpen'
 code=(P/'parents'/f'{src}.cpp').read_bytes()
 assert hashlib.sha256(code).hexdigest()==pin[src]
 if x not in pin and x!='heavy':
  m,b,t=options[x];s=code.decode()
  if b:
   inc=(P/'frontier.inc').read_text()
  else:inc=''
  s=s.replace('namespace terminal {\nvoid improved(',inc+'\n'+(P/'policy.inc').read_text()+'\nnamespace terminal {\nvoid improved(')
  s=s.replace('namespace signatures30 {void print();} namespace project30{void print();}', 'namespace signatures30 {void print();} namespace project30{void print();} namespace revisit30{void report();}')
  s=s.replace('component30::report();signatures30::print();project30::print();','component30::report();signatures30::print();revisit30::report();')
  ss=s.index('        if constexpr(AHC030_ACTIVE_PROJECTION)if(q>=0&&got_join&&s.m>=4)')
  ee=s.index('        if(q<0)break;',ss)
  s=s[:ss]+'''        if(q>=0&&s.m>=4&&(got_join||(R30_BOUNDARY&&s.m>=8))){
           const auto cap=std::min(stop,Clock::now()+std::chrono::milliseconds(R30_BOUNDARY?8:6));
           q=revisit30::choose(s,zs,comps,weight,jmust,jmay,q,cap);
        }
'''+s[ee:]
  if x.startswith('cool'):s='#define R30_FRONTIER_RETRY 1\n'+s
  code=(f'#define R30_MODE {m}\n#define R30_BOUNDARY {b}\n#define R30_LOG_TRACE {t}\n'+s).encode()
 if x.startswith('heavy'):
  code=code.replace(b'#define AHC030_SIGNATURE_NODES 30000',b'#define AHC030_SIGNATURE_NODES 46000',1)
  code=code.replace(b'#define AHC030_SIGNATURE_MS 7',b'#define AHC030_SIGNATURE_MS 11',1)
  code=code.replace(b'#define AHC030_EXACT_JOIN_MS 22',b'#define AHC030_EXACT_JOIN_MS 30',1)
  assert b'#define AHC030_SIGNATURE_MS 11' in code
 f=a.output/f'{x}.cpp';f.write_bytes(code)
 subprocess.run(['g++','-std=gnu++23',f,'-o',a.output/x],check=True)
