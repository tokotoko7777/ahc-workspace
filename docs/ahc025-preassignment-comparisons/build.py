#!/usr/bin/env python3
import argparse,hashlib,re,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('output',type=Path)
p.add_argument('arms',nargs='+')
p.add_argument('--window-audit',action='store_true')
a=p.parse_args()
root=Path(__file__).parent
b=(root/'parents/incumbent.cpp').read_bytes()
assert hashlib.sha256(b).hexdigest()=='04700d76a901b392fb29d2d5f01a58d388975c67614b3fbceb315ca1adfaf412'
s=b.decode()
a.output.mkdir(parents=True,exist_ok=True)
arms={'old':(0,75000,1),'more':(0,145000,1),'most':(0,250000,1),'thresh':(1,75000,1),
 'post':(2,75000,1),'greed':(3,75000,1),'lock':(4,75000,1),'direct':(5,75000,1),
 'quota':(6,75000,1),'trace2':(7,75000,1),'min4':(8,75000,1),
 'thresh4':(1,75000,2),'post4':(2,75000,2),'threshW':(1,145000,1),'greedW':(3,145000,1),
 'merge':(10,75000,1),'merge-postproj':(11,75000,1),'merge-passive':(12,75000,1),
 'unified':(13,75000,1),'localmore':(14,75000,1),'merge2':(10,75000,2),'mergeProj2':(11,75000,2),
 'window':(20,75000,1),'modelwindow':(21,75000,1),'window4':(23,75000,1),'window2Q':(20,75000,2),
 'ranktrade':(15,75000,1),'ranktrade-post':(16,75000,1),'ranktrade2':(15,75000,2),'mergeW':(10,145000,1),'unifiedW':(13,145000,1),'threshFix':(1,75000,1),'postFix':(2,75000,1),'oldHighWork':(0,610000,1)}
for x in a.arms:
 mode,work,cap=arms[x]
 code=s
 flags=f'#define AHC025_CERT_DIAGNOSTICS 1\n'
 if x in ('threshFix','postFix'):flags+='#define P25_PHASE_FIX 1\n'
 if a.window_audit:flags+='#define P25_WINDOW_AUDIT 1\n'
 if x!='old':
  flags+=f'#define P25_EARLY {mode}\n#define P25_WORK {work}\n#define P25_CAP {cap}\n'
  code=code.replace('#ifndef AHC025_CERT_TEST\nint main()', (root/'early.inc').read_text()+(root/'merge.inc').read_text()+(root/'windows.inc').read_text()+'\n#ifndef AHC025_CERT_TEST\nint main()')
  code=code.replace('forest025::posteriorStart(b,*calibrated,rng,stop,75000);','pre25::preassign(b,*calibrated,scale,book,rng,stop,q);')
  if mode>=20:
   code=code.replace('pre25::preassign(b,*calibrated,scale,book,rng,stop,q);','pre25::count.rank=q-scale.queries;\n        const int bank=std::min(scale.queries/3,std::clamp(q/16,3,2*d+3)*P25_CAP);\n        pre25::count.cap=bank;\n        std::vector<int> lock(b.n,-1);\n        scale.model=calibrated.get();\n        pre25::windows(b,*calibrated,scale,book,bank,stop,lock,P25_EARLY);\n        scale.model=nullptr;\n        pre25::restart(b,*calibrated,rng,stop,P25_WORK,lock);\n')
  if mode==13:code=code.replace('const int parts=2,rankBudget=q-reserve;','const int parts=1,rankBudget=q-reserve;')
  if mode==14:code=code.replace('const int parts=2,rankBudget=q-reserve;','const int parts=2,rankBudget=q-reserve+std::min(reserve/3,std::clamp(q/16,3,2*d+3));')
  if mode in (15,16):
   code=code.replace('std::vector<forest025::TournamentData> forest;', 'std::vector<forest025::TournamentData> forest; int trade=0;')
   code=code.replace('const int parts=2,rankBudget=q-reserve;', 'trade=std::min(q-reserve-(n-2),std::clamp(q/16,3,2*d+3)*P25_CAP); const int parts=2,rankBudget=q-reserve-trade;')
  if mode in (10,11,12,15,16):
   if mode in (10,15):
    code=code.replace('forest025::tournamentMoments(forest,*calibrated,d,440);','pre25::count.rank=q-scale.queries;\n        const int bank=std::min(scale.queries/3,std::clamp(q/16,3,2*d+3)*P25_CAP);\n        pre25::count.cap=bank;\n        const auto merged=pre25::merge_peaks(forest,*graph,scale,bank);\n        pre25::conditional(forest,merged,*calibrated,d,440);\n')
   else:
    code=code.replace('forest025::treeShrink(*calibrated);','forest025::treeShrink(*calibrated);\n        pre25::count.rank=q-scale.queries;\n        const int bank=std::min(scale.queries/3,std::clamp(q/16,3,2*d+3)*P25_CAP);\n        pre25::count.cap=bank;\n        const auto merged=pre25::merge_peaks(forest,*graph,scale,bank);\n        if constexpr(P25_EARLY==11||P25_EARLY==16)for(const auto& e:merged.info)calibrated->observe(e.l,e.r,e.sign);\n')
   if mode in (15,16):
    code=code.replace('const int bank=std::min(scale.queries/3,std::clamp(q/16,3,2*d+3)*P25_CAP);','const int bank=trade;')
   code=code.replace('pre25::preassign(b,*calibrated,scale,book,rng,stop,q);','forest025::posteriorStart(b,*calibrated,rng,stop,P25_WORK);')
  elif mode in (13,14):
   code=code.replace('pre25::preassign(b,*calibrated,scale,book,rng,stop,q);','pre25::count.rank=q-scale.queries;forest025::posteriorStart(b,*calibrated,rng,stop,P25_WORK);')

  code=code.replace('    cert::stats.ranks=q-scale.queries;', '''    if(low) {
       const auto t=pre25::count;
       std::cerr<<"EARLY "<<t.rank<<' '<<t.cap<<' '<<t.physical<<' '<<t.proof<<' '<<t.placed<<' '<<t.changes<<' '<<t.ms<<'\\n';
    }
    cert::stats.ranks=q-scale.queries;''')
 if x not in ('old',):assert len(re.findall(r'pre25::count',code))>=1
 (a.output/f'{x}.cpp').write_text(flags+code)
 subprocess.run(['g++','-std=gnu++23',a.output/f'{x}.cpp','-o',a.output/x],check=True)
