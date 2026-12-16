#!/usr/bin/env python3
from pathlib import Path
import argparse
p=argparse.ArgumentParser()
p.add_argument('base',type=Path);p.add_argument('out',type=Path)
p.add_argument('--verify',action='store_true')
p.add_argument('--bits',action='store_true')
a=p.parse_args();root=Path(__file__).resolve().parent;s=a.base.read_text()
pos=s.index('    void repairBatchCert(')
s=s[:pos]+(root/'candidate_certs.part').read_text()+'\n'+s[pos:]
look={
'                repairBatchCert(a,b,rng,&oldTrees);':'                repairAdded(best.jobs,a,b,rng,&oldTrees);',
'                repairBatchCert(a,b,rng);':'                repairAdded(best.jobs,a,b,rng);',
'            repairBatchCert(first,last,draw,&backup);':'            repairAdded(p.jobs,first,last,draw,&backup);',
'            repairBatchCert(first,last,draw);':'            repairAdded(p.jobs,first,last,draw);'}
count=0
for f,t in look.items():
    if f in s:
        assert s.count(f)==1;s=s.replace(f,t);count+=1
assert count>=2
x='<<" q_kept="<<real.realKept<<" q_gain="<<real.realValue<<" q_cert="<<real.realCerts'
assert s.count(x)==1
s=s.replace(x,x+'''
                <<" cert_mask_trial="<<real.certMaskTrials<<" cert_mask_full_phases="<<real.certMaskCover
                <<" cert_mask_checks="<<real.certMaskTarget<<" cert_mask_direct="<<real.certMaskExact
                <<" cert_mask_paths="<<real.certMaskPaths<<" cert_mask_us="<<real.certMaskSignalUs''')
a.out.write_text('#define AF_CERT_ASSERT '+str(int(a.verify))+'\n#define AF_CERT_BITS '+str(int(a.bits))+'\n'+s)
