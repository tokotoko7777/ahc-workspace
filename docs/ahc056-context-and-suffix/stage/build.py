import argparse, hashlib
from pathlib import Path

p=argparse.ArgumentParser()
p.add_argument('--base',type=Path,default=Path('../ahc056_capacity_formal_20261217/source/new.cpp'))
p.add_argument('--fragment',type=Path,default=Path(__file__).with_name('context.inc'))
p.add_argument('--out',type=Path,default=Path('run/engine.cpp'))
args=p.parse_args()
raw=args.base.read_bytes()
assert hashlib.sha256(raw).hexdigest()=='f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d'
text=raw.decode()
idx=text.index('static int solve056(')
text=text[:idx]+args.fragment.read_text()+'\n'+text[idx:]
text=text.replace('int main(){return solve056(Clock::now());}', '#ifndef CONTEXT56_EXTERNAL_MAIN\nint main(){return solve056(Clock::now());}\n#endif')
args.out.write_text(text)
