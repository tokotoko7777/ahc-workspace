from pathlib import Path
p=Path(__file__).resolve().parent
root=p.parent.parent
s=(root/'local/incumbent.cpp').read_text().split('int main(){return online54::act(Clock::now());}')[0]
b=(root/'basis/study.inc').read_text().split('static int study()')[0]
b=b.replace('FastFictional sim;','RouteFictional sim;').replace('auto [u,v,_,__]=b;','const int u=b[0],v=b[1];')
a=s+(root/'lattice/replay.inc').read_text()+(root/'basis/route.inc').read_text()+b+'}\n'+(p/'branch.inc').read_text()
(p/'solver.cpp').write_text(a)
