from pathlib import Path
import argparse,hashlib
p=argparse.ArgumentParser();p.add_argument('candidate',type=Path);p.add_argument('shadow',type=Path);a=p.parse_args()
raw=a.candidate.read_bytes()
assert hashlib.sha256(raw).hexdigest()=='f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d'
s=raw.decode()
q='        joint56::adapt(p,best,dist,qmax,min(begin+chrono::milliseconds(1740),Clock::now()+chrono::milliseconds(80)),9,w,road);'
assert s.count(q)==1
s=s.replace(q,'''        const auto shadow_start=Clock::now();
        Program shadow_incumbent=best;
        joint56::adapt(p,best,dist,qmax,min(begin+chrono::milliseconds(1740),shadow_start+chrono::milliseconds(80)),9,w,road);
        if(AHC056_TRACE)cerr<<"CAP_SHADOW "<<shadow_incumbent.cost()<<' '<<best.cost()<<char(10);
        best=move(shadow_incumbent);''',1)
a.shadow.write_text(s)
