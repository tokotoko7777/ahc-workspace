#!/usr/bin/env python3
"""Replay one documented cohort from supplied solver binary paths and official tools."""
import argparse,json,subprocess,sys
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('record',help='CSV stem, e.g. phase7-prefix-stash-fixed')
p.add_argument('official',type=Path,help='directory holding bin/{gen,vis} and seeds.txt')
p.add_argument('binaries',type=Path)
p.add_argument('scratch',type=Path)
p.add_argument('--core',type=int,required=True)
p.add_argument('--scorers',required=True)
a=p.parse_args()
root=Path(__file__).resolve().parent
entry=json.loads((root/'RESULT_INDEX.json').read_text())[a.record]
original=a.official/'seeds.txt'
gen=a.official/'bin'/'gen';vis=a.official/'bin'/'vis'
for q in (original,gen,vis):assert q.is_file(),q
built=a.binaries.resolve();built.mkdir(parents=True,exist_ok=True)
independent=built/'independent'
if not independent.is_file():
 subprocess.run(['g++','-std=gnu++23',root/'score_fast.cpp','-o',independent],check=True)
arms=[]
for arm,alts in entry['binaries'].items():
 exe=next((built/name for name in alts['research_names'] if (built/name).is_file()),None)
 if exe is None:raise FileNotFoundError(f'{arm}: compile one of {alts["research_names"]} first (see REPRODUCE.md)')
 arms.append(f'{arm}={exe}')
folder=a.scratch.resolve()/entry['cohort']
csvout=a.scratch.resolve()/(a.record+'.csv')
subprocess.run([sys.executable,root/'bench_resume.py',gen,vis,independent,original,root/'excluded-prior.txt',
                folder,csvout,entry['cohort'],str(entry['cases']),*arms,'--core',str(a.core),'--scorers',a.scorers],check=True)
current=json.loads((folder/'manifest.json').read_text())
assert current==json.loads((root/'manifests'/(entry['cohort']+'.json')).read_text())
print(csvout)
