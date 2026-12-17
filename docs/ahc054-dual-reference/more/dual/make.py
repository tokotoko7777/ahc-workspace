from pathlib import Path
p=Path(__file__).resolve().parent
root=p.parent.parent
a=(root/'local/incumbent.cpp').read_text().split('int main(){return online54::act(Clock::now());}')[0]
(p/'study.cpp').write_text(a+(root/'lattice/replay.inc').read_text()+(root/'basis/route.inc').read_text()+(p/'dual.inc').read_text())
