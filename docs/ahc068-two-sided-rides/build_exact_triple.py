from pathlib import Path
import sys
h=Path(__file__).resolve().parent;src,out=map(Path,sys.argv[1:3]);s=src.read_text()
assert s.count('struct Metrics{')==1
s=s.replace('struct Metrics{',(h/'exact_triple68.inc').read_text()+'\nstruct Metrics{')
old='''       Triple68 tr(sr,stop);tr.compress(ops,stop);
       cerr<<" checked3="<<tr.tested<<" eligible3="<<tr.eligible<<" saved3="<<tr.replacements
           <<" probes3="<<tr.probes<<" confirms3="<<tr.checks<<" indexed="<<tr.seen_rects;'''
new='''       ExactTriple68 tr(sr);tr.compact_indexed(ops,stop);
       cerr<<" checked3="<<tr.tested<<" eligible3="<<tr.eligible<<" saved3="<<tr.replacements
           <<" probes3="<<tr.pivot_trials<<" rejected3="<<tr.pivot_reject<<" confirms3="<<tr.checks
           <<" outside3="<<tr.outside<<" indexed="<<tr.seen_rects;'''
assert s.count(old)==1;s=s.replace(old,new)
out.write_text(s)
