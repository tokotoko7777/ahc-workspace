from pathlib import Path
p=Path(__file__).resolve().parent
base=p.parent
orig=(base/'local/incumbent.cpp').read_text()
entry='int main(){return online54::act(Clock::now());}\n'
assert orig.endswith(entry)
x=orig[:-len(entry)]+(base/'lattice/replay.inc').read_text()+(base/'basis/route.inc').read_text()
(p/'solver.cpp').write_text(x+(p/'selector.inc').read_text())
