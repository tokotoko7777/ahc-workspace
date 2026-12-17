#!/usr/bin/env python3
"""Produce the q16 contest TU or a fixed-only probe; old 106 source is immutable."""
import argparse,hashlib,sys
from pathlib import Path

BASE_SHA='c66a9be2d18df6abcae7b46edabd3321748ae28039623d8ee3caeb6ff7982919'

def once(s,a,b):
    if s.count(a)!=1:raise ValueError(f"missing or duplicate injection point: {a[:80]!r}")
    return s.replace(a,b,1)

def solver(original,inc):
    if hashlib.sha256(original).hexdigest()!=BASE_SHA:raise ValueError("baseline source mismatch")
    s=original.decode()
    a="static void print_fraction(std::ostream& out,const dose48::Plate& p){"
    s=once(s,a,inc.rstrip()+"\n\n"+a)
    a='    const std::string requested=argc==1?"render":argv[1];\n    const int k6arm=requested=="k6-shadow"?1:requested=="k6-portfolio"?2:0;\n'
    b=('    const std::string requested=argc==1?"q16-portfolio":argv[1];\n'
       '    const int q16arm=requested=="q16-shadow"?1:requested=="q16-portfolio"?2:0;\n'
       '    const int k6arm=requested=="k6-shadow"?1:(requested=="k6-portfolio"||q16arm)?2:0;\n')
    s=once(s,a,b)
    a='    const auto schedule_end=deadline-std::chrono::milliseconds(reserve);\n    if(arm) {\n'
    b=('    const auto schedule_end=deadline-std::chrono::milliseconds(reserve);\n'
       '    std::optional<q16medium48::Pick> q16candidate;\n'
       '    // All three original greedy candidates above have already produced a legal fallback.\n'
       '    if(q16arm&&q16medium48::eligible(s.n,s.k,s.h,s.t)){\n'
       '        const auto cut=work?Clock::time_point::max():q16medium48::stop_at(deadline,Clock::now());\n'
       '        q16candidate.emplace(q16medium48::bounded(s,cut,bool(work)));\n'
       '    }\n'
       '    if(arm) {\n')
    s=once(s,a,b)
    a=('    if(k6candidate&&k6pilot48::select(*k6candidate,k6arm,std::min(dose_score,best.absolute),prefix))return 0;\n'
       '    if(dose_score<best.absolute){\n')
    b=(a.splitlines(keepends=True)[0]+
       '    if(q16candidate&&q16medium48::select(*q16candidate,q16arm,std::min(dose_score,best.absolute),std::cout,std::cerr))return 0;\n'+
       a.splitlines(keepends=True)[1])
    return once(s,a,b)

def fixed(inc,probe):
    return '#pragma GCC optimize("O3")\n'+inc.rstrip()+'\n\n'+probe.lstrip()

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('kind',choices=('solver','fixed'))
    p.add_argument('--base',type=Path);p.add_argument('--inc',type=Path,required=True)
    p.add_argument('--probe',type=Path);p.add_argument('--out',type=Path)
    a=p.parse_args()
    if a.kind=='solver':
        assert a.base and not a.probe
        s=solver(a.base.read_bytes(),a.inc.read_text())
    else:
        assert a.probe and not a.base
        s=fixed(a.inc.read_text(),a.probe.read_text())
    if a.out:
        with a.out.open('x',encoding='utf-8',newline='\n') as f:f.write(s)
    else:sys.stdout.write(s)
if __name__=='__main__':main()
