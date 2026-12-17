"""Instrument a copy of the base for operation counts on the fixed eight only."""
from pathlib import Path
import csv,json,hashlib,subprocess,tempfile,re
from run import check,sha
base=Path('../ford-gate/solver.cpp').read_text()
assert sha(base.encode())=='9fe9db66d9043306314132781a10b39d702de7d168d9baa2625c7a5e7e8b091f'
s='long long countAll=0,countAuction=0,countPairs=0,countRisk=0,countVar=0,allRiskWork=0,pairWork=0;\n'+base
def edit(old,new):
 global s
 assert s.count(old)==1,old
 s=s.replace(old,new)
edit('static double bivariate(double a,double b,double r){','static double bivariate(double a,double b,double r){++countAll;')
edit('double contrastVar(Set a,Set b,const Moments& m) {','double contrastVar(Set a,Set b,const Moments& m) { ++countVar;allRiskWork+=a.size()*a.size()+a.size()*b.size()+b.size()*b.size();')
edit('const double vg=forest025::contrastVar(p.H,p.L,model);','const double vg=forest025::contrastVar(p.H,p.L,model);++countRisk;pairWork+=p.H.size()*p.H.size()+p.H.size()*p.L.size()+p.L.size()*p.L.size();')
edit('                for(int dir:{-1,1}){','                countPairs+=(u==unknown&&v==unknown);\n                for(int dir:{-1,1}){')
edit('                    expected+=st*sf*Gain::quadrant(','                    ++countAuction;expected+=st*sf*Gain::quadrant(')
edit('    cert::stats.used=cert::stats.remaining-scale.queries;',r'''    std::cerr<<"CALLS "<<countAll<<' '<<countAuction<<' '<<countPairs<<' '<<countVar<<' '<<countRisk<<' '<<allRiskWork<<' '<<pairWork<<"\n";
    cert::stats.used=cert::stats.remaining-scale.queries;''')
rows=[x for x in csv.DictReader(Path('checks/fixed.csv').open())if x['arm']=='base'];assert len(rows)==8
totals={k:0 for k in ('all_integrals','tail_integrals','saved_integrals','all_variances','saved_variances','all_cov_terms','saved_cov_terms')}
observed=[]
with tempfile.TemporaryDirectory()as t:
 d=Path(t)
 (d/'probe.cpp').write_text(s)
 subprocess.run(['g++','-std=gnu++23',d/'probe.cpp','-o',d/'probe'],check=True)
 for x in rows:
  b=Path('dev/unit-control',x['file']+'.txt').read_bytes();assert sha(b)==x['input_sha256']
  a=subprocess.run(['tools/target/release/tester',d/'probe'],input=b,stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=True,timeout=3)
  o=check(b,a.stdout,a.stderr);assert o['output_sha']==x['output_sha']
  c=re.search(rb'CALLS ((?:\d+ ){6}\d+)',a.stderr)
  assert c,a.stderr
  row=dict(zip(totals,map(int,c[1].split()),strict=True));observed.append(dict(file=x['file'],**row))
  for k,v in row.items():totals[k]+=v
report=dict(diagnostic_source_sha256=sha(s.encode()),totals=totals,observed=observed)
Path('checks/operations.json').write_text(json.dumps(report,indent=2)+'\n')
print(totals)
